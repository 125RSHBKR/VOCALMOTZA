#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class VocalMotzaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VocalMotzaLookAndFeel()
    {
        setColour (juce::Slider::rotarySliderFillColourId,   juce::Colour (0xFFe94560));
        setColour (juce::Slider::rotarySliderOutlineColourId,juce::Colour (0xFF0f3460));
        setColour (juce::Slider::thumbColourId,              juce::Colour (0xFFe94560));
        setColour (juce::Slider::textBoxTextColourId,        juce::Colour (0xFFe0e0e0));
        setColour (juce::Slider::textBoxBackgroundColourId,  juce::Colour (0x00000000));
        setColour (juce::Slider::textBoxOutlineColourId,     juce::Colour (0x00000000));
        setColour (juce::Label::textColourId,                juce::Colour (0xFFe0e0e0));
        setColour (juce::ComboBox::backgroundColourId,       juce::Colour (0xFF0f3460));
        setColour (juce::ComboBox::textColourId,             juce::Colour (0xFFe0e0e0));
        setColour (juce::ComboBox::outlineColourId,          juce::Colour (0xFFe94560));
        setColour (juce::ComboBox::arrowColourId,            juce::Colour (0xFFe94560));
        setColour (juce::PopupMenu::backgroundColourId,      juce::Colour (0xFF16213e));
        setColour (juce::PopupMenu::textColourId,            juce::Colour (0xFFe0e0e0));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xFFe94560));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xFFFFFFFF));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override
    {
        const float radius  = (float)juce::jmin (width / 2, height / 2) - 6.0f;
        const float centreX = (float)x + (float)width  * 0.5f;
        const float centreY = (float)y + (float)height * 0.5f;
        const float rx      = centreX - radius;
        const float ry      = centreY - radius;
        const float rw      = radius * 2.0f;
        const float angle   = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Track background arc
        {
            juce::Path trackArc;
            trackArc.addArc (rx, ry, rw, rw, rotaryStartAngle, rotaryEndAngle, true);
            g.setColour (juce::Colour (0xFF0f3460));
            g.strokePath (trackArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Value arc
        {
            juce::Path valueArc;
            valueArc.addArc (rx, ry, rw, rw, rotaryStartAngle, angle, true);
            g.setColour (juce::Colour (0xFFe94560));
            g.strokePath (valueArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Centre knob body
        const float innerRadius = radius * 0.60f;
        g.setColour (juce::Colour (0xFF1e2a4a));
        g.fillEllipse (centreX - innerRadius, centreY - innerRadius,
                       innerRadius * 2.0f, innerRadius * 2.0f);

        // Pointer line
        juce::Path pointer;
        const float pointerLength = innerRadius * 0.65f;
        const float pointerThick  = 2.5f;
        pointer.addRectangle (-pointerThick * 0.5f, -innerRadius, pointerThick, pointerLength);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));
        g.setColour (juce::Colour (0xFFe94560));
        g.fillPath (pointer);

        // Thin outer ring
        g.setColour (juce::Colour (0xFF2a3a5a));
        g.drawEllipse (centreX - innerRadius, centreY - innerRadius,
                       innerRadius * 2.0f, innerRadius * 2.0f, 1.0f);

        juce::ignoreUnused (slider);
    }

    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        g.fillAll (label.findColour (juce::Label::backgroundColourId));

        if (!label.isBeingEdited())
        {
            auto alpha = label.isEnabled() ? 1.0f : 0.5f;
            const juce::Font font (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain);
            g.setColour (label.findColour (juce::Label::textColourId).withMultipliedAlpha (alpha));
            g.setFont (font);

            auto textArea = getLabelBorderSize (label).subtractedFrom (label.getLocalBounds());
            g.drawFittedText (label.getText(), textArea, label.getJustificationType(), 1, 1.0f);
        }
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                       int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                       juce::ComboBox& box) override
    {
        const juce::Rectangle<float> boxBounds (0, 0, (float)width, (float)height);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (boxBounds, 4.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (boxBounds.reduced (0.5f, 0.5f), 4.0f, 1.5f);

        // Arrow
        const juce::Rectangle<int> arrowZone (width - 20, 0, 15, height);
        juce::Path path;
        path.startNewSubPath ((float)arrowZone.getX() + 3.0f,        (float)arrowZone.getCentreY() - 2.0f);
        path.lineTo           ((float)arrowZone.getCentreX(),         (float)arrowZone.getCentreY() + 3.0f);
        path.lineTo           ((float)arrowZone.getRight() - 3.0f,   (float)arrowZone.getCentreY() - 2.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.strokePath (path, juce::PathStrokeType (1.5f));
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalMotzaLookAndFeel)
};

//==============================================================================
// A simple animated level meter component
class LevelMeter : public juce::Component, public juce::Timer
{
public:
    LevelMeter() { startTimerHz (30); }
    ~LevelMeter() override { stopTimer(); }

    void setLevelDb (float db)
    {
        // Smooth decay
        const float targetNorm = juce::jmap (db, -60.0f, 0.0f, 0.0f, 1.0f);
        if (targetNorm > smoothed)
            smoothed = targetNorm;
        else
            smoothed = smoothed * 0.92f + targetNorm * 0.08f;
    }

    void timerCallback() override { repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced (2.0f);

        // Background
        g.setColour (juce::Colour (0xFF0a0f1e));
        g.fillRoundedRectangle (bounds, 3.0f);

        // Fill bar (bottom to top)
        const float fillH = bounds.getHeight() * juce::jlimit (0.0f, 1.0f, smoothed);
        juce::Rectangle<float> fill (bounds.getX(),
                                     bounds.getBottom() - fillH,
                                     bounds.getWidth(),
                                     fillH);

        // Gradient: green → yellow → red
        juce::ColourGradient grad (juce::Colour (0xFF00c864), fill.getBottomLeft(),
                                   juce::Colour (0xFFe94560), fill.getTopLeft(), false);
        grad.addColour (0.7, juce::Colour (0xFFf0c040));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fill, 3.0f);

        // Outline
        g.setColour (juce::Colour (0xFF2a3a5a));
        g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
    }

private:
    float smoothed = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeter)
};

//==============================================================================
// Helper: a knob + label pair that lives in a fixed area
class LabelledKnob : public juce::Component
{
public:
    juce::Slider knob;
    juce::Label  label;

    LabelledKnob (const juce::String& labelText,
                  VocalMotzaLookAndFeel& laf)
    {
        knob.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        knob.setLookAndFeel (&laf);
        addAndMakeVisible (knob);

        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 10.5f, juce::Font::plain));
        label.setColour (juce::Label::textColourId, juce::Colour (0xFF8888a0));
        label.setLookAndFeel (&laf);
        addAndMakeVisible (label);
    }

    ~LabelledKnob() override
    {
        knob.setLookAndFeel (nullptr);
        label.setLookAndFeel (nullptr);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        const int labelH = 16;
        label.setBounds (b.removeFromBottom (labelH));
        knob.setBounds (b);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LabelledKnob)
};

//==============================================================================
class VocalMotzaEditor : public juce::AudioProcessorEditor,
                         public juce::Timer
{
public:
    explicit VocalMotzaEditor (VocalMotzaProcessor&);
    ~VocalMotzaEditor() override;

    //==========================================================================
    void paint   (juce::Graphics&) override;
    void resized () override;
    void timerCallback () override;

private:
    //==========================================================================
    VocalMotzaProcessor& processorRef;
    VocalMotzaLookAndFeel laf;

    // Active LED state
    bool ledIsOn = false;

    // Level meter
    LevelMeter levelMeter;

    // ── CHORUS section ───────────────────────────────────────────────────────
    LabelledKnob rateKnob      { "RATE",  laf };
    LabelledKnob depthKnob     { "DEPTH", laf };
    LabelledKnob mixKnob       { "MIX",   laf };

    // ── DETECT section ───────────────────────────────────────────────────────
    LabelledKnob threshKnob    { "THRESH",  laf };
    LabelledKnob durationKnob  { "SILENCE", laf };
    LabelledKnob sensitKnob    { "SENS",    laf };
    juce::ComboBox lookbackBox;
    juce::Label    lookbackLabel;

    // ── SHAPE section ────────────────────────────────────────────────────────
    LabelledKnob fadeInKnob    { "FADE IN", laf };
    LabelledKnob tailKnob      { "TAIL",    laf };

    // ── APVTS attachments ────────────────────────────────────────────────────
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> rateAtt, depthAtt, mixAtt;
    std::unique_ptr<SliderAttachment> threshAtt, durationAtt, sensitAtt;
    std::unique_ptr<SliderAttachment> fadeInAtt, tailAtt;
    std::unique_ptr<ComboAttachment>  lookbackAtt;

    //==========================================================================
    // Drawing helpers
    void drawSectionPanel (juce::Graphics& g, juce::Rectangle<int> bounds,
                           const juce::String& title);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalMotzaEditor)
};