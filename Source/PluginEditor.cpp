#include "PluginEditor.h"

using namespace VelvetColours;

//==============================================================================
VelvetLookAndFeel::VelvetLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, card);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::arrowColourId, orange);
    setColour (juce::PopupMenu::backgroundColourId, card);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, orange);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void VelvetLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = startAngle + pos * (endAngle - startAngle);

    juce::Path trackP;
    trackP.addCentredArc (c.x, c.y, r - 3.0f, r - 3.0f, 0.0f, startAngle, endAngle, true);
    g.setColour (track);
    g.strokePath (trackP, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.003f)
    {
        juce::Path valP;
        valP.addCentredArc (c.x, c.y, r - 3.0f, r - 3.0f, 0.0f, startAngle, ang, true);
        g.setColour (orange);
        g.strokePath (valP, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float br = r * 0.68f;
    g.setColour (card);
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (line);
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

    juce::Path p;
    p.startNewSubPath (c);
    p.lineTo (c.x + br * 0.8f * std::sin (ang), c.y - br * 0.8f * std::cos (ang));
    g.setColour (ink);
    g.strokePath (p, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void VelvetLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                                          float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = (float) x + (float) w * 0.5f;
    g.setColour (track);
    g.fillRoundedRectangle (cx - 2.0f, (float) y, 4.0f, (float) h, 2.0f);

    auto t = juce::Rectangle<float> (28.0f, 16.0f).withCentre ({ cx, sliderPos });
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (t.translated (0.0f, 2.0f), 8.0f);
    g.setGradientFill (juce::ColourGradient (orange2, t.getX(), t.getY(), orange, t.getX(), t.getBottom(), false));
    g.fillRoundedRectangle (t, 8.0f);
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.fillRoundedRectangle (t.reduced (8.0f, 6.5f), 1.5f);
}

void VelvetLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const float rad = r.getHeight() * 0.5f;
    if (b.getToggleState())
    {
        g.setColour (orange.withAlpha (0.28f));
        g.drawRoundedRectangle (r.expanded (1.5f), rad + 1.5f, 3.0f);
        g.setGradientFill (juce::ColourGradient (orange2, r.getX(), r.getY(), orange, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
    }
    else
    {
        g.setColour (pill);
        g.fillRoundedRectangle (r, rad);
        g.setColour (line);
        g.drawRoundedRectangle (r, rad, 1.0f);
    }
    if (over)
    {
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.fillRoundedRectangle (r, rad);
    }
}

void VelvetLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (juce::Font (12.0f, juce::Font::bold));
    g.setColour (b.getToggleState() ? juce::Colours::white : mute);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

//==============================================================================
static float dbToPct (float db) { return juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f); }

void StereoMeter::paint (juce::Graphics& g)
{
    for (int c = 0; c < 2; ++c)
    {
        auto bar = juce::Rectangle<float> ((float) c * 18.0f, 0.0f, 14.0f, (float) getHeight());
        juce::Path clip;
        clip.addRoundedRectangle (bar, 7.0f);
        g.saveState();
        g.reduceClipRegion (clip);

        juce::ColourGradient grad (juce::Colour (0xfff08a24), 0.0f, bar.getY(), juce::Colour (0xff6fb37a), 0.0f, bar.getBottom(), false);
        grad.addColour (0.18, juce::Colour (0xffe3c14f));
        grad.addColour (0.40, juce::Colour (0xff6fb37a));
        g.setGradientFill (grad);
        g.fillRect (bar);

        g.setColour (track);
        g.fillRect (bar.withHeight (bar.getHeight() * (1.0f - dbToPct (v[c]))));

        g.setColour (ink.withAlpha (0.7f));
        g.fillRect (bar.getX(), bar.getHeight() * (1.0f - dbToPct (pk[c])), bar.getWidth(), 2.0f);
        g.restoreState();
    }
}

void GRMeter::paint (juce::Graphics& g)
{
    auto bar = getLocalBounds().toFloat();
    juce::Path clip;
    clip.addRoundedRectangle (bar, 8.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    g.setColour (track);
    g.fillRect (bar);
    g.setGradientFill (juce::ColourGradient (orange2, 0.0f, bar.getY(), orange, 0.0f, bar.getBottom(), false));
    g.fillRect (bar.withHeight (bar.getHeight() * juce::jlimit (0.0f, 1.0f, gr / 12.0f)));
    g.restoreState();
}

void GRHistory::push (float db)
{
    std::rotate (h.begin(), h.begin() + 1, h.end());
    h.back() = db;
    repaint();
}

void GRHistory::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (track);
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (line);
    g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);

    juce::Path p;
    const float step = r.getWidth() / (float) (h.size() - 1);
    p.startNewSubPath (0.0f, 0.0f);
    for (size_t i = 0; i < h.size(); ++i)
        p.lineTo ((float) i * step, juce::jmin (r.getHeight(), h[i] / 12.0f * r.getHeight()));
    p.lineTo ((float) (h.size() - 1) * step, 0.0f);
    p.closeSubPath();

    g.saveState();
    juce::Path clip;
    clip.addRoundedRectangle (r, 12.0f);
    g.reduceClipRegion (clip);
    g.setColour (orange.withAlpha (0.85f));
    g.fillPath (p);
    g.restoreState();

    g.setColour (mute);
    g.setFont (10.0f);
    g.drawText ("HISTORIAL GR", getLocalBounds().reduced (10, 6), juce::Justification::bottomLeft);
}

//==============================================================================
VelvetLimiterAudioProcessorEditor::VelvetLimiterAudioProcessorEditor (VelvetLimiterAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);
    setSize (940, 490);

    for (int i = 0; i < VelvetLimiterPresets::numPresets; ++i)
        presetBox.addItem (VelvetLimiterPresets::presets[i].name, i + 1);
    
    // Texto limpio corregido para evitar problemas de codificación en Windows
    presetBox.addItem ("- Modificado -", 100);
    presetBox.setItemEnabled (100, false);
    
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1 && id <= VelvetLimiterPresets::numPresets)
            proc.applyPreset (id - 1);
    };
    addAndMakeVisible (presetBox);

    setupKnob (gainK, "gain",      "GAIN",      true);
    setupKnob (relK,  "release",   "RELEASE",   true);
    setupKnob (lookK, "lookahead", "LOOKAHEAD", true);
    setupKnob (ceilK, "ceiling",   "",          false);
    gainK.sub.setText ("Input Boost", juce::dontSendNotification);

    auto& apvts = proc.apvts;
    tpAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "truepeak", tpBtn);
    autoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "autorelease", autoBtn);
    linkAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "link", linkBtn);
    bypAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "bypass", bypBtn);
    for (auto* b : { &tpBtn, &autoBtn, &linkBtn, &bypBtn })
    {
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }

    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (grMeter);
    addAndMakeVisible (history);
    for (auto* l : { &inNum, &grNum, &outNum })
    {
        l->setJustificationType (juce::Justification::centred);
        l->setFont (juce::Font (12.0f));
        l->setColour (juce::Label::textColourId, ink);
        l->setInterceptsMouseClicks (false, false);
        addAndMakeVisible (*l);
    }

    const int idx = proc.getPresetIndex();
    presetBox.setSelectedId (VelvetLimiterPresets::matches (apvts, idx) ? idx + 1 : 100, juce::dontSendNotification);
    refreshLabels();
    startTimerHz (30);
}

VelvetLimiterAudioProcessorEditor::~VelvetLimiterAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VelvetLimiterAudioProcessorEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& titleText, bool rotary)
{
    k.id = id;
    if (rotary)
    {
        k.slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        k.slider.setMouseDragSensitivity (180);
    }
    else
    {
        k.slider.setSliderStyle (juce::Slider::LinearVertical);
    }
    k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
    addAndMakeVisible (k.slider);

    k.title.setText (titleText, juce::dontSendNotification);
    k.title.setFont (juce::Font (10.0f));
    k.title.setColour (juce::Label::textColourId, mute);
    k.title.setJustificationType (juce::Justification::centred);
    k.title.setInterceptsMouseClicks (false, false);

    k.sub.setFont (juce::Font (10.0f));
    k.sub.setColour (juce::Label::textColourId, mute);
    k.sub.setJustificationType (juce::Justification::centred);
    k.sub.setInterceptsMouseClicks (false, false);

    // Valor editable con doble clic
    k.value.setFont (juce::Font (14.0f));
    k.value.setJustificationType (juce::Justification::centred);
    k.value.setColour (juce::Label::textColourId, ink);
    k.value.setColour (juce::Label::backgroundWhenEditingColourId, track);
    k.value.setColour (juce::Label::textWhenEditingColourId, ink);
    k.value.setColour (juce::Label::outlineWhenEditingColourId, orange);
    k.value.setEditable (false, true, false);
    k.value.onTextChange = [this, &k]
    {
        auto txt = k.value.getText().retainCharacters ("0123456789.,-").replaceCharacter (',', '.');
        if (txt.containsAnyOf ("0123456789"))
        {
            if (k.id == "release" && autoBtn.getToggleState())
                autoBtn.setToggleState (false, juce::sendNotificationSync);
            k.slider.setValue (txt.getDoubleValue(), juce::sendNotificationSync);
        }
        refreshLabels();
    };

    addAndMakeVisible (k.title);
    addAndMakeVisible (k.value);
    addAndMakeVisible (k.sub);
}

juce::String VelvetLimiterAudioProcessorEditor::format (const juce::String& id, double v) const
{
    if (id == "gain")      return (v > 0.0 ? "+" : "") + juce::String (v, 1) + " dB";
    if (id == "ceiling")   return juce::String (v, 1) + " dBFS";
    if (id == "release")   return autoBtn.getToggleState() ? juce::String ("AUTO") : juce::String (juce::roundToInt (v)) + " ms";
    return juce::String (v, 1) + " ms";
}

void VelvetLimiterAudioProcessorEditor::refreshLabels()
{
    for (auto* k : { &gainK, &relK, &lookK, &ceilK })
        if (! k->value.isBeingEdited())
            k->value.setText (format (k->id, k->slider.getValue()), juce::dontSendNotification);

    const double look = lookK.slider.getValue();
    lookK.sub.setText (look < 1.5 ? "PUNCH" : look > 3.2 ? "TRANSPARENT" : "BALANCED", juce::dontSendNotification);
    relK.slider.setAlpha (autoBtn.getToggleState() ? 0.35f : 1.0f);
}

//==============================================================================
void VelvetLimiterAudioProcessorEditor::timerCallback()
{
    const float dt = 1.0f / 30.0f;
    for (int c = 0; c < 2; ++c)
    {
        const float i = juce::Decibels::gainToDecibels (proc.meterIn[c].exchange (0.0f), -80.0f);
        const float o = juce::Decibels::gainToDecibels (proc.meterOut[c].exchange (0.0f), -80.0f);
        inLv[c]  = juce::jmax (i, inLv[c]  - 60.0f * dt);
        outLv[c] = juce::jmax (o, outLv[c] - 60.0f * dt);
        inPk[c]  = juce::jmax (i, inPk[c]  - 14.0f * dt);
        outPk[c] = juce::jmax (o, outPk[c] - 14.0f * dt);
    }
    const float gr = proc.meterGR.exchange (0.0f);
    grShown = juce::jmax (gr, grShown - 24.0f * dt);

    inMeter.setValues  (inLv[0],  inLv[1],  inPk[0],  inPk[1]);
    outMeter.setValues (outLv[0], outLv[1], outPk[0], outPk[1]);
    grMeter.setValue (grShown);
    history.push (grShown);

    auto txt = [] (float db) { return db < -60.0f ? juce::String ("-inf") : juce::String (db, 1); };
    inNum.setText  (txt (juce::jmax (inPk[0],  inPk[1])),  juce::dontSendNotification);
    outNum.setText (txt (juce::jmax (outPk[0], outPk[1])), juce::dontSendNotification);
    grNum.setText  ("-" + juce::String (grShown, 1) + " dB", juce::dontSendNotification);

    refreshLabels();

    const bool byp = bypBtn.getToggleState();
    if (byp != lastBypass)
    {
        lastBypass = byp;
        for (auto* s : { &gainK.slider, &lookK.slider, &ceilK.slider })
            s->setAlpha (byp ? 0.45f : 1.0f);
    }

    if (! presetBox.isPopupActive())
    {
        const int idx = proc.getPresetIndex();
        const int want = VelvetLimiterPresets::matches (proc.apvts, idx) ? idx + 1 : 100;
        if (presetBox.getSelectedId() != want)
            presetBox.setSelectedId (want, juce::dontSendNotification);
    }
}

//==============================================================================
void VelvetLimiterAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto w = (float) getWidth(), h = (float) getHeight();
    g.setGradientFill (juce::ColourGradient (bg1, 0.0f, 0.0f, bg2, w, h, false));
    g.fillAll();

    g.setColour (ink);
    g.setFont (juce::Font (32.0f));
    g.drawText ("VelvetLimiter", 28, 14, 420, 40, juce::Justification::centredLeft);

    juce::AttributedString sig;
    const auto f = juce::Font (11.0f, juce::Font::bold).withExtraKerningFactor (0.18f);
    sig.append ("VELVET SUITE", f, mute);
    sig.append ("  |  ", f, orange);
    sig.append ("by Vidal", f, mute);
    sig.draw (g, juce::Rectangle<float> (30.0f, 56.0f, 400.0f, 18.0f));

    const auto cardR = juce::Rectangle<float> (20.0f, 90.0f, 900.0f, 380.0f);
    juce::Path cp;
    cp.addRoundedRectangle (cardR, 22.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.2f), 22, { 0, 8 }).drawForPath (g, cp);
    g.setColour (card);
    g.fillPath (cp);
    g.setColour (line);
    g.strokePath (cp, juce::PathStrokeType (1.0f));

    g.setColour (mute);
    g.setFont (juce::Font (10.0f).withExtraKerningFactor (0.2f));
    g.drawText ("IN",      44, 108, 80, 14, juce::Justification::centred);
    g.drawText ("GR",      719, 108, 60, 14, juce::Justification::centred);
    g.drawText ("CEILING", 785, 108, 80, 14, juce::Justification::centred);
    g.drawText ("OUT",     850, 108, 80, 14, juce::Justification::centred);
}

void VelvetLimiterAudioProcessorEditor::resized()
{
    presetBox.setBounds (getWidth() - 20 - 240, 24, 240, 32);

    // Izquierda: IN
    inMeter.setBounds (66, 128, 32, 230);
    inNum.setBounds (44, 364, 76, 18);

    // Centro
    history.setBounds (120, 108, 580, 76);
    auto placeKnob = [] (Knob& k, int cx)
    {
        k.title.setBounds (cx - 60, 196, 120, 14);
        k.slider.setBounds (cx - 46, 212, 92, 92);
        k.value.setBounds (cx - 50, 306, 100, 24);
        k.sub.setBounds (cx - 60, 332, 120, 14);
    };
    placeKnob (gainK, 120 + 97);
    placeKnob (relK,  120 + 290);
    placeKnob (lookK, 120 + 483);

    const int pw = 128, gap = 12, startX = 120 + (580 - (4 * pw + 3 * gap)) / 2;
    int i = 0;
    for (auto* b : { &tpBtn, &autoBtn, &linkBtn, &bypBtn })
        b->setBounds (startX + i++ * (pw + gap), 384, pw, 34);

    // Derecha: GR | CEILING | OUT
    grMeter.setBounds (736, 128, 26, 230);
    grNum.setBounds (719, 364, 60, 18);
    ceilK.slider.setBounds (808, 128, 34, 230);
    ceilK.value.setBounds (775, 364, 100, 24);
    outMeter.setBounds (874, 128, 32, 230);
    outNum.setBounds (852, 364, 76, 18);
}