# VelvetLimiter by Vidal (Velvet Suite)

Limitador de mastering brickwall / True Peak. VST3 para Windows (REAPER).

## Compilar
Sube el contenido de esta carpeta a tu repositorio de GitHub (rama main). El workflow
`.github/workflows/build.yml` compila con Visual Studio 2022 y publica el artefacto
`VelvetLimiter-VST3-Windows.zip` con `VelvetLimiter by Vidal.vst3`.

Copia el `.vst3` a `C:\Program Files\Common Files\VST3` y reescanea en REAPER.

## Notas DSP
- Latencia fija (lookahead maximo 5 ms + sobremuestreador de deteccion), reportada al host.
- TRUE PEAK: sobremuestreo x4 solo en la ruta de deteccion; el audio no se sobremuestrea.
- Lookahead 0-5 ms: ventana de anticipacion y rodilla suave (0 = Punch, 5 = Transparent).
