#include "PluginEditor.h"
#include "Presets.h"

using namespace alpha;

namespace
{
    juce::String compactHz (float f)
    {
        if (f >= 1000.0f)
        {
            const float k = f / 1000.0f;
            return (k >= 10.0f ? juce::String (juce::roundToInt (k)) : juce::String (k, 1).trimCharactersAtEnd ("0").trimCharactersAtEnd (".")) + "k";
        }
        return juce::String (juce::roundToInt (f));
    }
}

//==============================================================================
AlphaFaceplate::AlphaFaceplate (AlphaDVerxProcessor& p)
    : proc (p),
      inMeter (p.inputLevelDb, ""),
      outMeter (p.outputLevelDb, ""),
      vu (p),
      decayScope (p),
      scope (p, p.apvts),
      terminal (p)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;

    // ---- top bar --------------------------------------------------------------
    for (int i = 0; i < numFactoryPresets; ++i)
        presetBox.addItem (factoryPresets[i].name, i + 1);
    presetBox.setTooltip ("Factory presets");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx != proc.getCurrentProgram())
            proc.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox);

    prevPreset.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + numFactoryPresets - 1) % numFactoryPresets); };
    nextPreset.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % numFactoryPresets); };
    for (auto* b : { &prevPreset, &nextPreset })
    {
        b->getProperties().set ("ledColour", (juce::int64) colours::phosphor.getARGB());
        addAndMakeVisible (b);
    }

    setupKnob (inGain,  ids::inputGain,  "IN",  false, true);
    setupKnob (outGain, ids::outputGain, "OUT", false, true);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    // ---- DE-REVERB --------------------------------------------------------------
    setupKnob (amount, ids::amount, "", true);
    amount.slider.setTooltip ("Main de-reverb amount. 0 = untouched, 100 = maximum room removal.");
    modeButtons = std::make_unique<ChoiceButtons> (*s.getParameter (ids::mode), juce::StringArray { "DIALOG", "VOCAL" }, true);
    addAndMakeVisible (*modeButtons);

    // ---- ROOM METER -------------------------------------------------------------
    addAndMakeVisible (vu);
    setupKnob (early,    ids::early,    "EARLY");
    setupKnob (tail,     ids::tail,     "TAIL");
    setupKnob (presence, ids::presence, "PRESENCE");
    early.slider.setTooltip ("Early reflections: how close to the direct sound the suppression reaches.");
    tail.slider.setTooltip ("Tail smoothing: higher values leave a smoother, more natural room tail.");
    presence.slider.setTooltip ("Presence: restores the 2-8 kHz 'air' of the voice after de-reverberation.");

    // ---- DECAY ------------------------------------------------------------------
    addAndMakeVisible (decayScope);
    addAndMakeVisible (t60Display);
    decayButtons = std::make_unique<ChoiceButtons> (*s.getParameter (ids::decayAuto), juce::StringArray { "MANUAL", "AUTO" }, false);
    addAndMakeVisible (*decayButtons);
    setupKnob (decayTime, ids::decayTime, "DECAY TIME");
    decayTime.slider.setTooltip ("Manual room decay (T60). Active only in MANUAL mode.");

    // ---- BAND MATRIX ------------------------------------------------------------
    addAndMakeVisible (scope);
    scope.setTooltip ("Drag the crossover markers to move the band edges. Double-click to reset.");

    for (int b = 0; b < kNumBands; ++b)
    {
        setupKnob (bandKnobs[(size_t) b], ids::bandStrength (b), "STRENGTH");
        bandKnobs[(size_t) b].slider.setTooltip ("Band " + juce::String (b + 1) + " de-reverb strength (0-200 %)");
        setupToggle (soloButtons[(size_t) b],   soloAtt[(size_t) b],   ids::bandSolo (b),   "SOLO",  colours::reverbTrace);
        setupToggle (deltaButtons[(size_t) b],  deltaAtt[(size_t) b],  ids::bandDelta (b),  "DELTA", colours::phosphor);
        setupToggle (bypassButtons[(size_t) b], bypassAtt[(size_t) b], ids::bandBypass (b), "BYP",   colours::warn);
        soloButtons[(size_t) b].setTooltip ("Solo this band");
        deltaButtons[(size_t) b].setTooltip ("Delta: hear only the reverb removed in this band");
        bypassButtons[(size_t) b].setTooltip ("Bypass processing in this band");

        auto& l = bandRange[(size_t) b];
        l.setFont (fonts::mono (12.0f));
        l.setColour (juce::Label::textColourId, colours::phosphor);
        l.setJustificationType (juce::Justification::centred);
        l.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (l);
    }

    // ---- OUTPUT -----------------------------------------------------------------
    monitorButtons = std::make_unique<ChoiceButtons> (*s.getParameter (ids::monitor), juce::StringArray { "VOICE", "REVERB" }, false);
    addAndMakeVisible (*monitorButtons);
    setupToggle (linkButton,   linkAtt,   ids::link,   "LINK",   colours::phosphor);
    setupToggle (bypassButton, engineBypassAtt, ids::bypass, "BYPASS", colours::warn);
    linkButton.setTooltip ("Stereo link: identical processing on L/R keeps the stereo image stable");
    addAndMakeVisible (terminal);

    setSize (baseWidth, baseHeight);
    refreshPresetBox();
    setOpaque (true);
    startTimerHz (30);   // single shared animation clock for every meter / display
}

AlphaFaceplate::~AlphaFaceplate()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AlphaFaceplate::setupKnob (Knob& k, const juce::String& paramId, const juce::String& caption, bool big, bool bipolar)
{
    auto& sl = k.slider;
    sl.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    sl.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    sl.setRotaryParameters (juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
    sl.setPopupDisplayEnabled (true, true, this);
    sl.setVelocityBasedMode (false);
    sl.setMouseDragSensitivity (big ? 320 : 220);
    if (big)     sl.getProperties().set ("alphaStyle", "big");
    if (bipolar) sl.getProperties().set ("bipolar", true);
    addAndMakeVisible (sl);
    k.attachment = std::make_unique<SliderAttachment> (proc.apvts, paramId, sl);
    k.caption = caption;
}

void AlphaFaceplate::setupToggle (juce::TextButton& b, std::unique_ptr<ButtonAttachment>& att, const juce::String& paramId,
                                  const juce::String& text, juce::Colour led)
{
    b.setButtonText (text);
    b.setClickingTogglesState (true);
    b.getProperties().set ("ledColour", (juce::int64) led.getARGB());
    addAndMakeVisible (b);
    att = std::make_unique<ButtonAttachment> (proc.apvts, paramId, b);
}

//==============================================================================
void AlphaFaceplate::resized()
{
    rTop      = { 0, 0, baseWidth, 72 };
    rDereverb = { 10, 80, 300, 236 };
    rRoom     = { 320, 80, 360, 236 };
    rDecay    = { 690, 80, 300, 236 };
    rBands    = { 10, 324, 980, 260 };
    rOutput   = { 10, 592, 980, 80 };

    // top bar
    presetBox.setBounds (382, 22, 250, 28);
    prevPreset.setBounds (638, 22, 30, 28);
    nextPreset.setBounds (672, 22, 30, 28);
    inMeter.setBounds (716, 8, 16, 58);
    inGain.slider.setBounds (736, 6, 50, 50);
    outGain.slider.setBounds (792, 6, 50, 50);
    outMeter.setBounds (846, 8, 16, 58);

    // DE-REVERB
    amount.slider.setBounds (22, 106, 198, 198);
    modeButtons->setBounds (226, 150, 74, 66);

    // ROOM
    vu.setBounds (334, 106, 332, 124);
    early.slider.setBounds    (372, 236, 56, 56);
    tail.slider.setBounds     (472, 236, 56, 56);
    presence.slider.setBounds (572, 236, 56, 56);

    // DECAY
    decayScope.setBounds (704, 106, 272, 92);
    t60Display.setBounds (704, 208, 104, 38);
    decayButtons->setBounds (816, 208, 160, 26);
    decayTime.slider.setBounds (866, 238, 58, 58);

    // BANDS
    scope.setBounds (24, 350, 952, 100);
    const float mw = 952.0f / (float) kNumBands;
    for (int b = 0; b < kNumBands; ++b)
    {
        const int x0 = 24 + juce::roundToInt (mw * (float) b);
        bandRange[(size_t) b].setBounds (x0 + 10, 461, (int) mw - 20, 18);
        bandKnobs[(size_t) b].slider.setBounds (x0 + 12, 482, 70, 70);
        soloButtons[(size_t) b].setBounds   (x0 + 90, 484, 58, 22);
        deltaButtons[(size_t) b].setBounds  (x0 + 90, 509, 58, 22);
        bypassButtons[(size_t) b].setBounds (x0 + 90, 534, 58, 22);
    }

    // OUTPUT
    monitorButtons->setBounds (24, 620, 214, 30);
    linkButton.setBounds (250, 620, 84, 30);
    bypassButton.setBounds (344, 620, 100, 30);
    terminal.setBounds (590, 598, 392, 68);

    chassisImage = {};   // rebuilt lazily at the right resolution on the next paint
}

void AlphaFaceplate::buildChassis()
{
    using namespace juce;
    // rendered once at the exact physical resolution (window scale x Retina) so that
    // painting it is a plain 1:1 copy instead of an expensive resampling every frame
    const float scale = chassisScale;
    chassisImage = Image (Image::RGB, jmax (1, roundToInt (baseWidth * scale)), jmax (1, roundToInt (baseHeight * scale)), true);
    Graphics g (chassisImage);
    g.addTransform (AffineTransform::scale (scale));

    // base chassis
    ColourGradient bg (colours::chassis.brighter (0.15f), 0.0f, 0.0f, colours::background, 0.0f, (float) baseHeight, false);
    g.setGradientFill (bg);
    g.fillAll();
    chassis::drawNoise (g, { 0, 0, baseWidth, baseHeight }, 1.0f);

    // top bar
    {
        auto top = rTop.toFloat().reduced (6.0f, 4.0f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (top.translated (0.0f, 2.0f), 6.0f);
        ColourGradient tg (Colour (0xff1a2620), top.getX(), top.getY(), Colour (0xff0a100c), top.getX(), top.getBottom(), false);
        g.setGradientFill (tg);
        g.fillRoundedRectangle (top, 6.0f);
        g.setColour (colours::panelEdge);
        g.drawRoundedRectangle (top, 6.0f, 1.2f);

        chassis::drawLogo (g, { 22.0f, 10.0f, 340.0f, 46.0f });
        chassis::drawSubPanel (g, { 708.0f, 4.0f, 162.0f, 64.0f });
        chassis::drawGrill (g, { 882.0f, 12.0f, 104.0f, 48.0f });
        chassis::drawLabel (g, "PRESET", { 382.0f, 8.0f, 250.0f, 12.0f }, 10.0f, Justification::centredLeft);
    }

    chassis::drawPanel (g, rDereverb.toFloat(), "DE-REVERB");
    chassis::drawPanel (g, rRoom.toFloat(),     "ROOM METER");
    chassis::drawPanel (g, rDecay.toFloat(),    "DECAY CIRCUITRY");
    chassis::drawPanel (g, rBands.toFloat(),    "BAND MATRIX");
    chassis::drawPanel (g, rOutput.toFloat(),   "");

    // recessed areas
    chassis::drawSubPanel (g, { 224.0f, 128.0f, 78.0f, 94.0f });
    chassis::drawSubPanel (g, { 356.0f, 234.0f, 288.0f, 76.0f });
    chassis::drawSubPanel (g, { 812.0f, 204.0f, 168.0f, 106.0f });

    const float mw = 952.0f / (float) kNumBands;
    for (int b = 0; b < kNumBands; ++b)
    {
        const float x0 = 24.0f + mw * (float) b;
        chassis::drawSubPanel (g, { x0 + 4.0f, 456.0f, mw - 8.0f, 120.0f });
        auto lab = bandRange[(size_t) b].getBounds().toFloat().expanded (2.0f, 1.0f);
        g.setColour (Colours::black);
        g.fillRoundedRectangle (lab, 2.0f);
        g.setColour (colours::panelEdge.withAlpha (0.7f));
        g.drawRoundedRectangle (lab, 2.0f, 1.0f);
    }

    // knob captions
    for (auto* k : { &inGain, &outGain, &early, &tail, &presence, &decayTime })
    {
        auto kb = k->slider.getBounds().toFloat();
        chassis::drawLabel (g, k->caption, { kb.getX() - 20.0f, kb.getBottom() - 1.0f, kb.getWidth() + 40.0f, 12.0f }, 10.0f);
    }
    for (auto& k : bandKnobs)
    {
        auto kb = k.slider.getBounds().toFloat();
        chassis::drawLabel (g, k.caption, { kb.getX() - 10.0f, kb.getBottom() + 1.0f, kb.getWidth() + 20.0f, 12.0f }, 9.5f);
    }

    chassis::drawLabel (g, "MODE",        { 224.0f, 132.0f, 78.0f, 14.0f }, 10.0f);
    chassis::drawLabel (g, "T60  (sec)",  { 704.0f, 248.0f, 104.0f, 12.0f }, 10.0f);
    chassis::drawLabel (g, "ROOM DECAY",  { 704.0f, 266.0f, 104.0f, 12.0f }, 9.0f);
    chassis::drawLabel (g, "TRACKER",     { 704.0f, 278.0f, 104.0f, 12.0f }, 9.0f);
    chassis::drawLabel (g, "MONITOR",     { 24.0f, 602.0f, 214.0f, 14.0f }, 10.0f);
    chassis::drawLabel (g, "STEREO",      { 250.0f, 602.0f, 84.0f, 14.0f }, 10.0f);
    chassis::drawLabel (g, "ENGINE",      { 344.0f, 602.0f, 100.0f, 14.0f }, 10.0f);

    g.setFont (fonts::stencil (15.0f));
    g.setColour (colours::phosphorDim);
    g.drawText ("OUTPUT", Rectangle<float> (456.0f, 612.0f, 120.0f, 20.0f), Justification::centred);
    g.setFont (fonts::mono (9.0f, false));
    g.setColour (colours::textDim);
    g.drawText ("alpha audio", Rectangle<float> (456.0f, 634.0f, 120.0f, 14.0f), Justification::centred);
}

void AlphaFaceplate::paint (juce::Graphics& g)
{
    const float phys = juce::jlimit (0.25f, 8.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (chassisImage.isNull() || std::abs (phys - chassisScale) > 0.001f)
    {
        chassisScale = phys;
        buildChassis();
    }
    g.drawImageTransformed (chassisImage, juce::AffineTransform::scale (1.0f / chassisScale));
}

//==============================================================================
void AlphaFaceplate::refreshPresetBox()
{
    presetBox.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
}

void AlphaFaceplate::timerCallback()
{
   #if ! ALPHA_HEADLESS_RENDER   // (offline screenshot tool renders without a real window)
    if (! isShowing())
        return;   // window closed / minimised / hidden by the host: no work at all
   #endif

    ++tickCount;

    // 30 Hz: meters (each one repaints only if what it shows has changed)
    vu.tick();
    inMeter.tick();
    outMeter.tick();
    scope.tick();
    decayScope.tick();

    // 2 Hz: terminal text + cursor blink
    if (tickCount % 15 == 0)
        terminal.tick();

    // 10 Hz: text read-outs
    if (tickCount % 3 != 0)
        return;

    t60Display.setText (juce::String (proc.engine.getEstimatedT60(), 2));

    const bool manual = proc.apvts.getRawParameterValue (ids::decayAuto)->load() < 0.5f;
    if (decayTime.slider.isEnabled() != manual)
        decayTime.slider.setEnabled (manual);

    std::array<float, kNumCrossovers> xo {};
    for (int i = 0; i < kNumCrossovers; ++i)
        xo[(size_t) i] = proc.apvts.getRawParameterValue (ids::crossover (i))->load();

    for (int b = 0; b < kNumBands; ++b)
    {
        juce::String t;
        if (b == 0)                   t = "< " + compactHz (xo[0]) + " Hz";
        else if (b == kNumBands - 1)  t = "> " + compactHz (xo[(size_t) kNumCrossovers - 1]) + " Hz";
        else                          t = compactHz (xo[(size_t) b - 1]) + "-" + compactHz (xo[(size_t) b]);
        if (bandRange[(size_t) b].getText() != t)
            bandRange[(size_t) b].setText (t, juce::dontSendNotification);
    }

    const int counter = proc.presetChangeCounter.load();
    if (counter != lastPresetCounter)
    {
        lastPresetCounter = counter;
        refreshPresetBox();
    }
}

//==============================================================================
AlphaDVerxEditor::AlphaDVerxEditor (AlphaDVerxProcessor& p)
    : AudioProcessorEditor (&p), faceplate (p)
{
    addAndMakeVisible (faceplate);

    setResizable (true, true);
    setResizeLimits (AlphaFaceplate::baseWidth * 6 / 10, AlphaFaceplate::baseHeight * 6 / 10,
                     AlphaFaceplate::baseWidth * 2,      AlphaFaceplate::baseHeight * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) AlphaFaceplate::baseWidth / (double) AlphaFaceplate::baseHeight);

    setSize (AlphaFaceplate::baseWidth, AlphaFaceplate::baseHeight);
}

void AlphaDVerxEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
}

void AlphaDVerxEditor::resized()
{
    const float s = (float) getWidth() / (float) AlphaFaceplate::baseWidth;
    faceplate.setBounds (0, 0, AlphaFaceplate::baseWidth, AlphaFaceplate::baseHeight);
    faceplate.setTransform (juce::AffineTransform::scale (s));
}
