#include "PluginEditor.h"

//==============================================================================
VocalMotzaEditor::VocalMotzaEditor (VocalMotzaProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&laf);

    // ── Chorus attachments ───────────────────────────────────────────────────
    addAndMakeVisible (rateKnob);
    addAndMakeVisible (depthKnob);
    addAndMakeVisible (mixKnob);

    rateAtt  = std::make_unique<SliderAttachment> (processorRef.apvts, "chorusRate",  rateKnob.knob);
    depthAtt = std::make_unique<SliderAttachment> (processorRef.apvts, "chorusDepth", depthKnob.knob);
    mixAtt   = std::make_unique<SliderAttachment> (processorRef.apvts, "chorusMix",   mixKnob.knob);

    // ── Detect attachments ───────────────────────────────────────────────────
    addAndMakeVisible (threshKnob);
    addAndMakeVisible (durationKnob);
    addAndMakeVisible (sensitKnob);

    threshAtt   = std::make_unique<SliderAttachment> (processorRef.apvts, "silenceThreshold",    threshKnob.knob);
    durationAtt = std::make_unique<SliderAttachment> (processorRef.apvts, "silenceDuration",     durationKnob.knob);
    sensitAtt   = std::make_unique<SliderAttachment> (processorRef.apvts, "transientSensitivity",sensitKnob.knob);

    // Lookback combo box
    lookbackBox.addItem ("1st Transient", 1);
    lookbackBox.addItem ("2nd Transient", 2);
    lookbackBox.setLookAndFeel (&laf);
    addAndMakeVisible (lookbackBox);

    lookbackLabel.setText ("LOOKBACK", juce::dontSendNotification);
    lookbackLabel.setJustificationType (juce::Justification::centred);
    lookbackLabel.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 10.5f, juce::Font::plain));
    lookbackLabel.setColour (juce::Label::textColourId, juce::Colour (0xFF8888a0));
    lookbackLabel.setLookAndFeel (&laf);
    addAndMakeVisible (lookbackLabel);

    lookbackAtt = std::make_unique<ComboAttachment> (processorRef.apvts, "transientLookback", lookbackBox);

    // ── Shape attachments ────────────────────────────────────────────────────
    addAndMakeVisible (fadeInKnob);
    addAndMakeVisible (tailKnob);

    fadeInAtt = std::make_unique<SliderAttachment> (processorRef.apvts, "chorusFadeIn", fadeInKnob.knob);
    tailAtt   = std::make_unique<SliderAttachment> (processorRef.apvts, "chorusTail",   tailKnob.knob);

    // ── Level meter ──────────────────────────────────────────────────────────
    addAndMakeVisible (levelMeter);

    // ── Window size ──────────────────────────────────────────────────────────
    setSize (560, 420);
    setResizable (false, false);

    startTimerHz (30);
}

VocalMotzaEditor::~VocalMotzaEditor()
{
    stopTimer();

    // Detach look-and-feel before destruction
    lookbackBox.setLookAndFeel (nullptr);
    lookbackLabel.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

//==============================================================================
void VocalMotzaEditor::timerCallback()
{
    // Update LED
    ledIsOn = processorRef.chorusIsActive.load();

    // Update level meter
    levelMeter.setLevelDb (processorRef.inputRmsDb.load());

    repaint();
}

//==============================================================================
void VocalMotzaEditor::paint (juce::Graphics& g)
{
    // ── Background ───────────────────────────────────────────────────────────
    g.fillAll (juce::Colour (0xFF1a1a2e));

    // ── Title bar ────────────────────────────────────────────────────────────
    {
        juce::Rectangle<int> titleBar (0, 0, getWidth(), 44);
        g.setColour (juce::Colour (0xFF111128));
        g.fillRect (titleBar);

        // Accent line at bottom of title bar
        g.setColour (juce::Colour (0xFFe94560));
        g.fillRect (juce::Rectangle<int> (0, 43, getWidth(), 1));

        // Plugin name
        g.setColour (juce::Colour (0xFFe0e0e0));
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 16.0f, juce::Font::bold));
        g.drawText ("VOCAL MOTZA  CHORUS", titleBar.reduced (14, 0), juce::Justification::centredLeft);

        // Subtitle
        g.setColour (juce::Colour (0xFF8888a0));
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::plain));
        g.drawText ("phrase-end effect", titleBar.reduced (14, 0), juce::Justification::centredRight);

        // Active LED circle
        const int ledX = getWidth() - 100;
        const int ledY = titleBar.getCentreY() - 6;
        const juce::Colour ledColour = ledIsOn ? juce::Colour (0xFF00ff88)
                                                : juce::Colour (0xFF1a3a1a);
        g.setColour (ledColour);
        g.fillEllipse ((float)ledX, (float)ledY, 12.0f, 12.0f);

        // LED glow
        if (ledIsOn)
        {
            g.setColour (juce::Colour (0xFF00ff88).withAlpha (0.25f));
            g.fillEllipse ((float)(ledX - 4), (float)(ledY - 4), 20.0f, 20.0f);
        }

        g.setColour (juce::Colour (0xFF2a4a2a));
        g.drawEllipse ((float)ledX, (float)ledY, 12.0f, 12.0f, 1.0f);

        // LED label
        g.setColour (ledIsOn ? juce::Colour (0xFF00ff88) : juce::Colour (0xFF4a6a4a));
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::plain));
        g.drawText ("ACTIVE", ledX - 6, ledY + 16, 24, 12, juce::Justification::centred);
    }

    // ── Section panels ───────────────────────────────────────────────────────
    drawSectionPanel (g, juce::Rectangle<int> (10, 52, 260, 190), "CHORUS");
    drawSectionPanel (g, juce::Rectangle<int> (280, 52, 270, 190), "DETECT");
    drawSectionPanel (g, juce::Rectangle<int> (10, 252, 540, 155), "SHAPE");
}

//==============================================================================
void VocalMotzaEditor::drawSectionPanel (juce::Graphics& g,
                                          juce::Rectangle<int> bounds,
                                          const juce::String& title)
{
    // Panel background
    g.setColour (juce::Colour (0xFF16213e));
    g.fillRoundedRectangle (bounds.toFloat(), 6.0f);

    // Panel border
    g.setColour (juce::Colour (0xFF2a3a5a));
    g.drawRoundedRectangle (bounds.toFloat().reduced (0.5f), 6.0f, 1.0f);

    // Title badge
    const int badgeW = title.length() * 8 + 16;
    const int badgeH = 16;
    const int badgeX = bounds.getX() + 12;
    const int badgeY = bounds.getY() - 8;

    juce::Rectangle<float> badge ((float)badgeX, (float)badgeY, (float)badgeW, (float)badgeH);
    g.setColour (juce::Colour (0xFF0f3460));
    g.fillRoundedRectangle (badge, 3.0f);
    g.setColour (juce::Colour (0xFFe94560));
    g.drawRoundedRectangle (badge.reduced (0.5f), 3.0f, 1.0f);

    g.setColour (juce::Colour (0xFFe94560));
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::bold));
    g.drawText (title, (int)badge.getX(), (int)badge.getY(),
                (int)badge.getWidth(), (int)badge.getHeight(),
                juce::Justification::centred);
}

//==============================================================================
void VocalMotzaEditor::resized()
{
    // ── CHORUS panel (x=10, y=52, w=260, h=190) ─────────────────────────────
    {
        const int panelX = 10, panelY = 52;
        const int knobW = 80, knobH = 90;
        const int row1Y = panelY + 20;

        rateKnob .setBounds (panelX + 10,  row1Y, knobW, knobH);
        depthKnob.setBounds (panelX + 95,  row1Y, knobW, knobH);
        mixKnob  .setBounds (panelX + 180, row1Y, knobW, knobH);
    }

    // ── DETECT panel (x=280, y=52, w=270, h=190) ─────────────────────────────
    {
        const int panelX = 280, panelY = 52;
        const int knobW = 78, knobH = 90;
        const int row1Y = panelY + 20;

        threshKnob  .setBounds (panelX + 6,   row1Y,      knobW, knobH);
        durationKnob.setBounds (panelX + 90,  row1Y,      knobW, knobH);
        sensitKnob  .setBounds (panelX + 174, row1Y,      knobW, knobH);

        // Lookback combo (second row)
        const int comboY = panelY + 120;
        lookbackLabel.setBounds (panelX + 6,  comboY,      80, 16);
        lookbackBox  .setBounds (panelX + 90, comboY - 2, 160, 22);
    }

    // ── SHAPE panel (x=10, y=252, w=540, h=155) ──────────────────────────────
    {
        const int panelX = 10, panelY = 252;
        const int knobW = 90, knobH = 100;
        const int rowY  = panelY + 22;

        fadeInKnob.setBounds (panelX + 20,  rowY, knobW, knobH);
        tailKnob  .setBounds (panelX + 120, rowY, knobW, knobH);

        // Level meter on the right of the shape panel
        levelMeter.setBounds (panelX + 460, panelY + 15, 28, 125);
    }
}