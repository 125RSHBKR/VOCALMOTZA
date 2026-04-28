#pragma once

#include <JuceHeader.h>
#include <deque>
#include "ChorusEngine.h"
#include "TransientDetector.h"
#include "PhraseDetector.h"

class VocalMotzaEditor;

//==============================================================================
class VocalMotzaProcessor : public juce::AudioProcessor
{
public:
    //==========================================================================
    VocalMotzaProcessor();
    ~VocalMotzaProcessor() override;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==========================================================================
    const juce::String getName() const override { return "VocalMotza Chorus"; }

    bool   acceptsMidi()  const override { return false; }
    bool   producesMidi() const override { return false; }
    bool   isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    //==========================================================================
    int  getNumPrograms()    override { return 1; }
    int  getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    //==========================================================================
    // Public state exposed to the editor
    juce::AudioProcessorValueTreeState apvts;

    std::atomic<bool>  chorusIsActive { false };
    std::atomic<float> inputRmsDb     { -100.0f };

private:
    //==========================================================================
    struct ChorusZone
    {
        int64_t startFrame;
        int64_t endFrame;
        int     fadeInSamples;
        int     fadeOutSamples;
    };

    //==========================================================================
    ChorusEngine      chorusEngine;
    TransientDetector transientDetector;
    PhraseDetector    phraseDetector;

    int     lookaheadSamples = 0;
    int64_t writePos         = 0;

    std::vector<float> dryBufL, dryBufR;
    std::vector<float> chorBufL, chorBufR;

    std::deque<ChorusZone> pendingZones;

    // Pre-computed smoothing coefficient for inputRmsDb (100 ms window)
    double rmsAlpha     = 0.0;
    float  rmsSmoothed  = 0.0f;

    //==========================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalMotzaProcessor)
};