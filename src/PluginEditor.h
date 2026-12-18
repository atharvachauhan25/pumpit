#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "CurveEditorComponent.h"
#include "Themes.h"

class PumpItLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PumpItLookAndFeel()
    {
        setColour (juce::Slider::thumbColourId, juce::Colour(0xff00f0ff));
        setColour (juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00f0ff));
        setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff1a1e29));
        
        setColour (juce::ComboBox::backgroundColourId, juce::Colour(0xff161a24));
        setColour (juce::ComboBox::outlineColourId, juce::Colours::white.withAlpha(0.10f));
        setColour (juce::ComboBox::textColourId, juce::Colour(0xffeef2f6));
        setColour (juce::ComboBox::arrowColourId, juce::Colour(0xff00f0ff));
        
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour(0xff141822));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff00f0ff).withAlpha(0.18f));
        setColour (juce::PopupMenu::textColourId, juce::Colour(0xffeef2f6));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour(0xff00f0ff));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider& slider) override
    {
        auto radius = (float) juce::jmin (width / 2, height / 2) - 10.0f;
        auto centreX = (float) x + (float) width  * 0.5f;
        auto centreY = (float) y + (float) height * 0.5f;
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto cyan = slider.findColour (juce::Slider::rotarySliderFillColourId);

        // Subtle outer tick marks (glow cyan when snapped onto a tick)
        const int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            float t = (float) i / (float) (numTicks - 1);
            bool isSnapped = std::abs (sliderPos - t) < 0.008f;
            float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            float innerR = radius + 4.0f;
            float outerR = radius + (isSnapped ? 9.0f : 7.5f);
            float x1 = centreX + innerR * std::sin (tickAngle);
            float y1 = centreY - innerR * std::cos (tickAngle);
            float x2 = centreX + outerR * std::sin (tickAngle);
            float y2 = centreY - outerR * std::cos (tickAngle);

            if (isSnapped)
            {
                g.setColour (cyan.withAlpha (0.45f));
                g.drawLine (x1, y1, x2, y2, 4.0f);
                g.setColour (cyan);
                g.drawLine (x1, y1, x2, y2, 1.8f);
            }
            else
            {
                g.setColour (juce::Colours::white.withAlpha (i % 5 == 0 ? 0.28f : 0.12f));
                g.drawLine (x1, y1, x2, y2, 1.2f);
            }
        }

        // Recessed track arc
        juce::Path trackPath;
        trackPath.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
        g.strokePath (trackPath, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Value arc
        juce::Path valuePath;
        if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
        {
            float midAngle = (rotaryStartAngle + rotaryEndAngle) * 0.5f;
            valuePath.addCentredArc (centreX, centreY, radius, radius, 0.0f, midAngle, angle, true);
        }
        else
        {
            valuePath.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        }

        // 2-layer glow on value arc
        g.setColour (cyan.withAlpha (0.22f));
        g.strokePath (valuePath, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (cyan);
        g.strokePath (valuePath, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Sculpted 3D anodized-metal inner cap
        float capRadius = radius - 6.5f;
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (centreX - capRadius, centreY - capRadius + 2.0f, capRadius * 2.0f, capRadius * 2.0f);

        juce::ColourGradient capGrad (juce::Colour(0xff272c3a), centreX, centreY - capRadius,
                                      juce::Colour(0xff10131b), centreX, centreY + capRadius, false);
        g.setGradientFill (capGrad);
        g.fillEllipse (centreX - capRadius, centreY - capRadius, capRadius * 2.0f, capRadius * 2.0f);

        // Subtle inner bevel ring
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawEllipse (centreX - capRadius, centreY - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.0f);

        // Crisp radial indicator line (REFIRE style)
        float lineInner = capRadius * 0.35f;
        float lineOuter = capRadius * 0.85f;
        float lx1 = centreX + lineInner * std::sin (angle);
        float ly1 = centreY - lineInner * std::cos (angle);
        float lx2 = centreX + lineOuter * std::sin (angle);
        float ly2 = centreY - lineOuter * std::cos (angle);
        g.setColour (juce::Colour(0xffeef2f6));
        g.drawLine (lx1, ly1, lx2, ly2, 2.2f);
    }
};

class SnappingSlider : public juce::Slider
{
public:
    double snapValue (double attemptedValue, DragMode dragMode) override
    {
        if (dragMode == notDragging)
            return attemptedValue;

        double minVal = getMinimum();
        double maxVal = getMaximum();
        double range = maxVal - minVal;
        if (range <= 0.0)
            return attemptedValue;

        // 11 tick marks = 10 equal intervals
        double step = range / 10.0;
        double nearest = minVal + std::round ((attemptedValue - minVal) / step) * step;
        double threshold = step * 0.14;

        if (std::abs (attemptedValue - nearest) < threshold)
            return juce::jlimit (minVal, maxVal, nearest);

        return attemptedValue;
    }
};

class PumpItAudioProcessorEditor  : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    PumpItAudioProcessorEditor (PumpItAudioProcessor&);
    ~PumpItAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    void applyTheme (int index);

private:
    PumpItAudioProcessor& audioProcessor;

    PumpItLookAndFeel customLookAndFeel;

    SnappingSlider mixSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;

    SnappingSlider shiftSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> shiftAttachment;

    juce::ComboBox divisionBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divisionAttachment;

    juce::ComboBox shapeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> shapeAttachment;
    juce::TextButton prevShapeBtn { "<" };
    juce::TextButton nextShapeBtn { ">" };
    juce::TextButton resetCurveBtn { "Reset" };

    juce::ComboBox themeBox;
    juce::TextButton divButtons[6];
    float smoothedGR { 1.0f };

    juce::Label mixLabel;
    juce::Label shiftLabel;
    juce::Label divisionLabel;
    juce::Label shapeLabel;

    CurveEditorComponent curveEditor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PumpItAudioProcessorEditor)
};
