#include "PluginProcessor.h"
#include "PluginEditor.h"

PumpItAudioProcessorEditor::PumpItAudioProcessorEditor (PumpItAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&customLookAndFeel);

    // Mix Slider
    mixSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    mixSlider.setMouseDragSensitivity (320);
    addAndMakeVisible (mixSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "MIX", mixSlider);
    
    mixLabel.setText ("Mix", juce::dontSendNotification);
    mixLabel.setJustificationType (juce::Justification::centred);
    mixLabel.setColour(juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (mixLabel);

    // Shift Slider
    shiftSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    shiftSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    shiftSlider.setMouseDragSensitivity (420);
    addAndMakeVisible (shiftSlider);
    shiftAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "SHIFT", shiftSlider);
    
    shiftLabel.setText ("Shift", juce::dontSendNotification);
    shiftLabel.setJustificationType (juce::Justification::centred);
    shiftLabel.setColour(juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (shiftLabel);

    // Division Segmented Pill Buttons
    const char* divNames[6] = { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" };
    for (int i = 0; i < 6; ++i)
    {
        divButtons[i].setButtonText (divNames[i]);
        divButtons[i].setClickingTogglesState (false);
        divButtons[i].setColour (juce::TextButton::buttonColourId, juce::Colour(0xff161a24));
        divButtons[i].setColour (juce::TextButton::buttonOnColourId, juce::Colour(0xff00f0ff).withAlpha (0.20f));
        divButtons[i].setColour (juce::TextButton::textColourOffId, juce::Colour(0xff8b95a5));
        divButtons[i].setColour (juce::TextButton::textColourOnId, juce::Colour(0xff00f0ff));
        divButtons[i].onClick = [this, i]() {
            if (auto* param = audioProcessor.apvts.getParameter ("DIVISION"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
                param->endChangeGesture();
            }
        };
        addAndMakeVisible (divButtons[i]);
    }

    divisionLabel.setText ("DIVISION", juce::dontSendNotification);
    divisionLabel.setJustificationType (juce::Justification::centred);
    divisionLabel.setFont (juce::Font (10.5f, juce::Font::bold));
    divisionLabel.setColour (juce::Label::textColourId, juce::Colour(0xff8b95a5));
    addAndMakeVisible (divisionLabel);

    // Preset Browser (< Shape >)
    prevShapeBtn.setColour (juce::TextButton::buttonColourId, juce::Colour(0xff161a24));
    prevShapeBtn.setColour (juce::TextButton::textColourOffId, juce::Colour(0xff8b95a5));
    prevShapeBtn.onClick = [this]() {
        int cur = shapeBox.getSelectedId();
        int next = (cur <= 1) ? 16 : cur - 1;
        shapeBox.setSelectedId (next, juce::sendNotificationSync);
    };
    addAndMakeVisible (prevShapeBtn);

    nextShapeBtn.setColour (juce::TextButton::buttonColourId, juce::Colour(0xff161a24));
    nextShapeBtn.setColour (juce::TextButton::textColourOffId, juce::Colour(0xff8b95a5));
    nextShapeBtn.onClick = [this]() {
        int cur = shapeBox.getSelectedId();
        int next = (cur >= 16) ? 1 : cur + 1;
        shapeBox.setSelectedId (next, juce::sendNotificationSync);
    };
    addAndMakeVisible (nextShapeBtn);

    resetCurveBtn.setColour (juce::TextButton::buttonColourId, juce::Colour(0xff161a24));
    resetCurveBtn.setColour (juce::TextButton::textColourOffId, juce::Colour(0xff8b95a5));
    resetCurveBtn.onClick = [this]() {
        curveEditor.points = { {0.0f, 0.0f, -2.5f}, {0.97f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f} };
        if (curveEditor.onCurveChanged) curveEditor.onCurveChanged();
        curveEditor.repaint();
    };
    addAndMakeVisible (resetCurveBtn);

    // Theme Selector
    const auto& themes = getPumpItThemes();
    for (int i = 0; i < (int) themes.size(); ++i)
        themeBox.addItem (themes[i].name, i + 1);
    themeBox.setSelectedId (juce::jlimit (1, 5, audioProcessor.themeIndex.load() + 1), juce::dontSendNotification);
    themeBox.onChange = [this]() {
        int idx = themeBox.getSelectedId() - 1;
        applyTheme (idx);
    };
    addAndMakeVisible (themeBox);
    applyTheme (audioProcessor.themeIndex.load());

    // Configure Shape ComboBox
    shapeBox.addItemList (juce::StringArray { "Standard", "Tight", "Heavy", "Extreme", "Linear", "Classic SC", "Sine", "Triangle", "Soft Gate 25", "Soft Gate 50", "Hard Gate 25", "Hard Gate 50", "Reverse", "Staircase", "Double Pump", "Custom (Draw)" }, 1);
    addAndMakeVisible (shapeBox);
    shapeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "SHAPE", shapeBox);

    // Curve Editor Component
    addAndMakeVisible (curveEditor);
    
    // Load existing custom points from DSP!
    {
        std::lock_guard<std::mutex> lock(audioProcessor.customCurveMutex);
        curveEditor.points = audioProcessor.customCurvePoints;
    }

    // Sync points when custom curve changes
    curveEditor.onCurveChanged = [this]() {
        std::lock_guard<std::mutex> lock(audioProcessor.customCurveMutex);
        audioProcessor.customCurvePoints = curveEditor.points;
        
        juce::String curveString;
        for (const auto& pt : curveEditor.points) {
            curveString << pt.x << "," << pt.y << "," << pt.tension << ";";
        }
        audioProcessor.apvts.state.setProperty("CUSTOM_CURVE_STRING", curveString, nullptr);
        
        // Force the host to realize the project is dirty
        if (auto* dirtyParam = audioProcessor.apvts.getParameter("DIRTY")) {
            dirtyParam->beginChangeGesture();
            dirtyParam->setValueNotifyingHost(dirtyParam->getValue() == 0.0f ? 1.0f : 0.0f);
            dirtyParam->endChangeGesture();
        }
    };

    curveEditor.onSwitchToCustom = [this]() {
        shapeBox.setSelectedId (16, juce::sendNotificationSync);
    };

    setSize (600, 440); // Increased height slightly for header/footer
    startTimerHz(30); 
}

PumpItAudioProcessorEditor::~PumpItAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
    stopTimer();
}

void PumpItAudioProcessorEditor::timerCallback()
{
    if (audioProcessor.curveStateJustLoaded) {
        std::lock_guard<std::mutex> lock(audioProcessor.customCurveMutex);
        curveEditor.points = audioProcessor.customCurvePoints;
        audioProcessor.curveStateJustLoaded = false;
    }

    int shapeIndex = (int) audioProcessor.apvts.getRawParameterValue("SHAPE")->load();
    curveEditor.shapeIndex = shapeIndex;

    int divIndex = (int) audioProcessor.apvts.getRawParameterValue("DIVISION")->load();
    for (int i = 0; i < 6; ++i)
        divButtons[i].setToggleState (i == divIndex, juce::dontSendNotification);

    float targetGR = audioProcessor.getCurrentGainReduction();
    smoothedGR = smoothedGR * 0.65f + targetGR * 0.35f;
    repaint (getWidth() - 42, 54, 24, 224);
    repaint (20, 288, getWidth() - 40, 128);

    // Copy scope data for oscilloscope
    std::copy(std::begin(audioProcessor.inputScope), std::end(audioProcessor.inputScope), std::begin(curveEditor.inputScope));
    std::copy(std::begin(audioProcessor.outputScope), std::end(audioProcessor.outputScope), std::begin(curveEditor.outputScope));

    if (audioProcessor.getIsPlaying())
    {
        curveEditor.setPlayheadPhase (audioProcessor.getCurrentPhase());
    }
    else
    {
        curveEditor.setPlayheadPhase (-1.0f); // Hide playhead
    }

    curveEditor.repaint();
}

void PumpItAudioProcessorEditor::applyTheme (int index)
{
    const auto& themes = getPumpItThemes();
    int idx = juce::jlimit (0, (int) themes.size() - 1, index);
    audioProcessor.themeIndex.store (idx);
    const auto& t = themes[idx];

    auto accent = juce::Colour (t.accent);
    customLookAndFeel.setColour (juce::Slider::thumbColourId, accent);
    customLookAndFeel.setColour (juce::Slider::rotarySliderFillColourId, accent);
    customLookAndFeel.setColour (juce::ComboBox::arrowColourId, accent);
    customLookAndFeel.setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.18f));
    customLookAndFeel.setColour (juce::PopupMenu::highlightedTextColourId, accent);

    for (int i = 0; i < 6; ++i)
    {
        divButtons[i].setColour (juce::TextButton::buttonOnColourId, accent.withAlpha (0.20f));
        divButtons[i].setColour (juce::TextButton::textColourOnId, accent);
    }

    curveEditor.accentColour = accent;
    curveEditor.canvasBgColour = juce::Colour (t.canvasBg);
    curveEditor.repaint();
    repaint();
}

void PumpItAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const auto& t = getPumpItThemes()[juce::jlimit (0, 4, audioProcessor.themeIndex.load())];
    auto accent = juce::Colour (t.accent);
    auto accentDark = juce::Colour (t.accentDark);

    // Rich dark background with subtle vertical depth
    juce::ColourGradient bgGrad (juce::Colour(t.bgTop), 0.0f, 0.0f,
                                 juce::Colour(t.bgBottom), 0.0f, bounds.getHeight(), false);
    g.setGradientFill (bgGrad);
    g.fillRect (bounds);

    // Stylized Header: PUMP // IT
    juce::Font titleFont (24.0f, juce::Font::bold);
    juce::Font slashFont (18.0f, juce::Font::plain);
    int pumpW = titleFont.getStringWidth ("PUMP") + 2;
    int slashW = slashFont.getStringWidth ("//") + 6;

    g.setColour (juce::Colour(0xffeef2f6));
    g.setFont (titleFont);
    g.drawText ("PUMP", 20, 14, pumpW, 30, juce::Justification::centredLeft, false);

    g.setColour (juce::Colour(0xff4a5568));
    g.setFont (slashFont);
    g.drawText ("//", 20 + pumpW, 14, slashW, 30, juce::Justification::centred, false);

    g.setColour (accent);
    g.setFont (titleFont);
    g.drawText ("IT", 20 + pumpW + slashW, 14, 40, 30, juce::Justification::centredLeft, false);

    // Live Gain Reduction (GR) Meter on the right of the curve display
    auto meterBounds = juce::Rectangle<float> (bounds.getWidth() - 36.0f, 56.0f, 16.0f, 222.0f);
    g.setColour (juce::Colour(t.canvasBg));
    g.fillRoundedRectangle (meterBounds, 5.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (meterBounds, 5.0f, 1.0f);

    float grAmount = 1.0f - std::clamp (smoothedGR, 0.0f, 1.0f);
    float barMaxH = meterBounds.getHeight() - 8.0f;
    float barH = grAmount * barMaxH;
    if (barH > 1.0f)
    {
        juce::Rectangle<float> grBar (meterBounds.getX() + 4.0f, meterBounds.getY() + 4.0f,
                                      meterBounds.getWidth() - 8.0f, barH);
        juce::ColourGradient grGrad (accent, grBar.getX(), grBar.getY(),
                                     accentDark, grBar.getX(), grBar.getBottom(), false);
        g.setGradientFill (grGrad);
        g.fillRoundedRectangle (grBar, 2.5f);
    }

    // 3 Hardware Module Cards (MIX | DIVISION | SHIFT)
    auto stripBounds = juce::Rectangle<float> (20.0f, 290.0f, bounds.getWidth() - 40.0f, 124.0f);
    float gap = 10.0f;
    float cardW = (stripBounds.getWidth() - gap * 2.0f) / 3.0f;

    auto drawModuleCard = [&](juce::Rectangle<float> card, bool hasLed)
    {
        g.setColour (juce::Colour(t.cardBg));
        g.fillRoundedRectangle (card, 10.0f);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawRoundedRectangle (card, 10.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawLine (card.getX() + 10.0f, card.getY() + 0.5f,
                    card.getRight() - 10.0f, card.getY() + 0.5f, 1.0f);

        // Tiny corner screws
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.fillEllipse (card.getX() + 6.0f, card.getY() + 6.0f, 3.0f, 3.0f);
        g.fillEllipse (card.getRight() - 9.0f, card.getY() + 6.0f, 3.0f, 3.0f);
        g.fillEllipse (card.getX() + 6.0f, card.getBottom() - 9.0f, 3.0f, 3.0f);
        g.fillEllipse (card.getRight() - 9.0f, card.getBottom() - 9.0f, 3.0f, 3.0f);

        if (hasLed)
        {
            g.setColour (accent.withAlpha (0.35f));
            g.fillEllipse (card.getX() + 14.0f, card.getY() + 11.0f, 8.0f, 8.0f);
            g.setColour (accent);
            g.fillEllipse (card.getX() + 16.0f, card.getY() + 13.0f, 4.0f, 4.0f);
        }
    };

    auto mixCard   = juce::Rectangle<float> (stripBounds.getX(), stripBounds.getY(), cardW, stripBounds.getHeight());
    auto divCard   = juce::Rectangle<float> (stripBounds.getX() + cardW + gap, stripBounds.getY(), cardW, stripBounds.getHeight());
    auto shiftCard = juce::Rectangle<float> (stripBounds.getX() + (cardW + gap) * 2.0f, stripBounds.getY(), cardW, stripBounds.getHeight());

    drawModuleCard (mixCard, true);
    drawModuleCard (divCard, false);
    drawModuleCard (shiftCard, true);

    // Value pills below Mix & Shift knobs
    auto drawValuePill = [&](juce::Rectangle<float> card, float val)
    {
        auto pill = juce::Rectangle<float> (card.getCentreX() - 24.0f, card.getBottom() - 23.0f, 48.0f, 16.0f);
        g.setColour (juce::Colour(0xff0b0d13));
        g.fillRoundedRectangle (pill, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (pill, 4.0f, 1.0f);
        g.setColour (juce::Colour(0xffeef2f6));
        g.setFont (juce::Font (10.5f, juce::Font::bold));
        g.drawText (juce::String (val, 0) + "%", pill.toNearestInt(), juce::Justification::centred, false);
    };

    drawValuePill (mixCard, (float) mixSlider.getValue());
    drawValuePill (shiftCard, (float) shiftSlider.getValue());

    // Subtle Brand Name (Bottom Right)
    g.setColour (juce::Colour(0xff4a5568));
    g.setFont (10.5f);
    g.drawText ("by Atharva Chauhan", getWidth() - 150, getHeight() - 22, 130, 16, juce::Justification::centredRight, true);
}

void PumpItAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    
    // Header space with Theme Selector + < [ Shape ] > Preset Browser + Reset
    auto headerArea = area.removeFromTop (56);
    themeBox.setBounds (145, 15, 132, 26);
    resetCurveBtn.setBounds (getWidth() - 70, 15, 50, 26);
    auto presetArea = juce::Rectangle<int> (getWidth() - 286, 15, 206, 26);
    prevShapeBtn.setBounds (presetArea.removeFromLeft (26));
    presetArea.removeFromLeft (4);
    nextShapeBtn.setBounds (presetArea.removeFromRight (26));
    presetArea.removeFromRight (4);
    shapeBox.setBounds (presetArea);
    
    // Footer space
    area.removeFromBottom (26);

    // Position Visualizer (leave 26px on right for GR meter)
    auto vizArea = area.removeFromTop (222).reduced (20, 0);
    vizArea.removeFromRight (22);
    curveEditor.setBounds (vizArea);
    
    // Bottom 3 Module Cards
    area.removeFromTop (12);
    auto controlsArea = area.reduced (20, 0);
    int gap = 10;
    int cardW = (controlsArea.getWidth() - gap * 2) / 3;

    // Mix (Left)
    auto mixArea = controlsArea.removeFromLeft (cardW).reduced (8, 6);
    mixLabel.setBounds (mixArea.removeFromTop (16));
    mixArea.removeFromBottom (18); // Space for value pill
    mixSlider.setBounds (mixArea.withSizeKeepingCentre (76, 76));

    controlsArea.removeFromLeft (gap);

    // Division 6-Pill Grid (Middle)
    auto divArea = controlsArea.removeFromLeft (cardW).reduced (10, 6);
    divisionLabel.setBounds (divArea.removeFromTop (16));
    divArea.removeFromTop (10);
    int pillW = (divArea.getWidth() - 8) / 3;
    int pillH = 28;
    for (int i = 0; i < 6; ++i)
    {
        int row = i / 3;
        int col = i % 3;
        divButtons[i].setBounds (divArea.getX() + col * (pillW + 4),
                                 divArea.getY() + row * (pillH + 6),
                                 pillW, pillH);
    }

    controlsArea.removeFromLeft (gap);

    // Shift (Right)
    auto shiftArea = controlsArea.reduced (8, 6);
    shiftLabel.setBounds (shiftArea.removeFromTop (16));
    shiftArea.removeFromBottom (18); // Space for value pill
    shiftSlider.setBounds (shiftArea.withSizeKeepingCentre (76, 76));
}
