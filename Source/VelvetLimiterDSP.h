#pragma once
// VelvetLimiter by Vidal - nucleo DSP (solo C++ estandar, sin JUCE)
//
// Esquema: deteccion (con pico verdadero opcional) -> curva con rodilla suave ->
// envolvente con release (manual o AUTO) -> minimo deslizante + media movil
// (lookahead) -> ganancia aplicada al audio retardado. Latencia fija = Dfix.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vl
{
inline float dbToLin (float db) { return std::pow (10.0f, db * 0.05f); }
inline float linToDb (float x)  { return 20.0f * std::log10 (std::max (x, 1.0e-9f)); }

// Linea de retardo circular: push() y luego read(d) devuelve la muestra de hace d muestras
struct Delay
{
    std::vector<float> buf;
    int mask = 0, w = 0;

    void prepare (int minSize)
    {
        int n = 1;
        while (n < minSize) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    float read (int d) const { return buf[(size_t) ((w - 1 - d) & mask)]; }
};

// Minimo deslizante (cola monotona) sobre una ventana de W muestras
struct SlidingMin
{
    std::vector<float> val;
    std::vector<int64_t> idx;
    int cap = 1, head = 0, count = 0;
    int64_t n = 0;

    void prepare (int c)
    {
        cap = c;
        val.assign ((size_t) c, 1.0f);
        idx.assign ((size_t) c, 0);
        head = 0; count = 0; n = 0;
    }
    float process (float x, int W)
    {
        while (count > 0)
        {
            const int b = (head + count - 1) % cap;
            if (val[(size_t) b] >= x) --count; else break;
        }
        const int pos = (head + count) % cap;
        val[(size_t) pos] = x;
        idx[(size_t) pos] = n;
        ++count;
        while (count > 0 && idx[(size_t) head] <= n - W)
        {
            head = (head + 1) % cap;
            --count;
        }
        ++n;
        return val[(size_t) head];
    }
};

// Media movil de W muestras con suma acumulada (se recalcula al cambiar W y cada cierto tiempo)
struct MovAvg
{
    std::vector<float> buf;
    int cap = 1, pos = 0, curW = -1, cnt = 0;
    double sum = 0.0;

    void prepare (int c)
    {
        cap = c;
        buf.assign ((size_t) c, 1.0f);
        pos = 0; curW = -1; cnt = 0; sum = 0.0;
    }
    float process (float x, int W)
    {
        buf[(size_t) pos] = x;
        pos = (pos + 1) % cap;
        if (W != curW || ++cnt >= 32768)
        {
            curW = W; cnt = 0; sum = 0.0;
            for (int k = 0; k < W; ++k)
                sum += buf[(size_t) (((pos - 1 - k) % cap + cap) % cap)];
        }
        else
        {
            sum += (double) x - (double) buf[(size_t) (((pos - 1 - W) % cap + cap) % cap)];
        }
        return (float) (sum / (double) W);
    }
};

class LimiterCore
{
public:
    static constexpr float maxLookMs = 5.0f;
    int clampHits = 0; // diagnostico: veces que hizo falta el recorte de seguridad

    // osLatencySamples = latencia (en muestras base) del sobremuestreador usado para el pico verdadero
    void prepare (double sampleRate, int osLatencySamples)
    {
        fs = sampleRate;
        osLat = std::max (0, osLatencySamples);
        Wmax = std::max (1, (int) std::ceil ((double) maxLookMs * 0.001 * fs));
        Dfix = osLat + Wmax - 1;
        for (auto& c : ch)
        {
            c.wet.prepare (Dfix + 8);
            c.dry.prepare (Dfix + 8);
            c.det.prepare (Wmax + 8);
            c.smin.prepare (Wmax + 4);
            c.avg.prepare (Wmax + 2);
            c.env = 1.0f;
        }
        grAvgDb = 0.0f;
        avgCoef = (float) (1.5 / fs);
        clampHits = 0;
        setParams (-1.0f, 2.0f, 120.0f, false, true);
    }

    int latency() const { return Dfix; }

    void setParams (float ceilingDb, float lookMs, float releaseMs, bool autoRelease, bool link)
    {
        ceilDb  = ceilingDb;
        ceilLin = dbToLin (ceilingDb);
        W       = std::min (Wmax, std::max (1, (int) std::lround ((double) lookMs * 0.001 * fs)));
        off     = Wmax - W;
        kneeDb  = lookMs * 0.4f;                       // 0 .. 2 dB: Punch -> Transparent
        kneeLow = ceilLin * dbToLin (-0.5f * kneeDb);
        relMs   = releaseMs;
        autoR   = autoRelease;
        linked  = link;
    }

    // xg: muestras ya con Gain aplicado; dryIn: muestras originales; tp: pico sobremuestreado (0 si TP desactivado)
    // Devuelve la reduccion de ganancia maxima en dB (>= 0)
    float process (const float* xg, const float* dryIn, const float* tp, float* wetOut, float* dryOut)
    {
        float d[2];
        for (int c = 0; c < 2; ++c)
        {
            auto& C = ch[c];
            C.wet.push (xg[c]);
            C.dry.push (dryIn[c]);
            const float s = std::max (std::fabs (C.wet.read (osLat)), tp[c]);
            C.det.push (s);
            d[c] = C.det.read (off);
        }
        if (linked) d[0] = d[1] = std::max (d[0], d[1]);

        const float tau  = autoR ? std::min (320.0f, std::max (40.0f, 60.0f + 45.0f * grAvgDb)) : relMs;
        const float coef = 1.0f - std::exp (-1.0f / (std::max (tau, 1.0f) * 0.001f * (float) fs));

        float grMax = 0.0f;
        for (int c = 0; c < 2; ++c)
        {
            auto& C = ch[c];
            const float tg = target (d[c]);
            C.env = (tg < C.env) ? tg : C.env + (tg - C.env) * coef;
            const float gmin = C.smin.process (C.env, W);
            const float gs   = C.avg.process (gmin, W);
            float wet = C.wet.read (Dfix) * gs;
            if (std::fabs (wet) > ceilLin * 1.0001f) ++clampHits;
            wet = std::min (ceilLin, std::max (-ceilLin, wet));
            wetOut[c] = wet;
            dryOut[c] = C.dry.read (Dfix);
            grMax = std::max (grMax, -linToDb (gs));
        }
        grAvgDb += (grMax - grAvgDb) * avgCoef;
        return grMax;
    }

private:
    // ganancia lineal necesaria para que el nivel d quede bajo el techo (con rodilla suave)
    float target (float d) const
    {
        if (d <= kneeLow) return 1.0f;
        const float over = linToDb (d) - ceilDb;
        float red;
        if (kneeDb > 0.01f && over < kneeDb * 0.5f)
        {
            const float t = over + kneeDb * 0.5f;
            red = t * t / (2.0f * kneeDb);
        }
        else
        {
            red = over;
        }
        return dbToLin (-std::max (0.0f, red));
    }

    struct Chan { Delay wet, dry, det; SlidingMin smin; MovAvg avg; float env = 1.0f; };
    Chan ch[2];
    double fs = 44100.0;
    int osLat = 0, Wmax = 1, Dfix = 0, W = 1, off = 0;
    float ceilDb = -1.0f, ceilLin = 0.891f, kneeDb = 0.0f, kneeLow = 0.891f, relMs = 120.0f;
    float grAvgDb = 0.0f, avgCoef = 0.0f;
    bool autoR = false, linked = true;
};
} // namespace vl
