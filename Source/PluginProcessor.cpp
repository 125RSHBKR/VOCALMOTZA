#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <deque>
#include <algorithm>
#include <cmath>

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout VocalMotzaProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "chorusRate", "Chorus Rate",
        juce::NormalisableRange<float> (0.1f, 5.0f, 0.0f, 0.5f),
        1.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "chorusDepth", "Chorus Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "chorusMix", "Chorus Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f),
        0.8f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "silenceThreshold", "Silence Threshold",
        juce::NormalisableRange<float> (-60.0f, -6.0f),
        -40.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "silenceDuration", "Silence Duration",
        juce::NormalisableRange<float> (50.0f, 1000.0f, 0.0f, 0.5f),
        200.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "transientSensitivity", "Transient Sensitivity",
        juce::NormalisableRange<float> (0.0f, 1.0f),
        0.5f));

    layout.add (std::make_unique<juce::AudioParameterInt> (
        "transientLookback", "Transient Lookback",
        1, 2, 1));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "chorusFadeIn", "Chorus Fade In",
        juce::NormalisableRange<float> (5.0f, 200.0f, 0.0f, 0.5f),
        30.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        "chorusTail", "Chorus Tail",
        juce::NormalisableRange<float> (0.0f, 1000.0f, 0.0f, 0.5f),
        200.0f));

    return layout;
}

//==============================================================================
VocalMotzaProcessor::VocalMotzaProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VocalMotzaParams", createParameterLayout())
{
}

VocalMotzaProcessor::~VocalMotzaProcessor() {}

//==============================================================================
bool VocalMotzaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto inSet  = layouts.getMainInputChannelSet();
    auto outSet = layouts.getMainOutputChannelSet();

    if (inSet != outSet)
        return false;

    return (inSet == juce::AudioChannelSet::mono() ||
            inSet == juce::AudioChannelSet::stereo());
}

//==============================================================================
void VocalMotzaProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    lookaheadSamples = (int)(sampleRate * 2.0);

    dryBufL.assign (lookaheadSamples, 0.0f);
    dryBufR.assign (lookaheadSamples, 0.0f);
    chorBufL.assign (lookaheadSamples, 0.0f);
    chorBufR.assign (lookaheadSamples, 0.0f);

    writePos = 0;
    pendingZones.clear();
    chorusIsActive = false;

    chorusEngine.prepare (sampleRate);
    transientDetector.prepare (sampleRate);
    phraseDetector.prepare (sampleRate);

    // 100 ms smoothing window for inputRmsDb
    rmsAlpha    = std::exp (-1.0 / (0.1 * sampleRate));
    rmsSmoothed = 0.0f;

    setLatencySamples (lookaheadSamples);
}

void VocalMotzaProcessor::releaseResources()
{
    dryBufL.clear();
    dryBufR.clear();
    chorBufL.clear();
    chorBufR.clear();
    pendingZones.clear();
}

//==============================================================================
void VocalMotzaProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                        juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    // Silence any output channels that have no corresponding input
    for (int ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    if (lookaheadSamples == 0)
        return;

    // --- Read current parameter values ---
    const float rate       = apvts.getRawParameterValue ("chorusRate")->load();
    const float depth      = apvts.getRawParameterValue ("chorusDepth")->load();
    const float chorMix    = apvts.getRawParameterValue ("chorusMix")->load();
    const float threshDb   = apvts.getRawParameterValue ("silenceThreshold")->load();
    const float silMs      = apvts.getRawParameterValue ("silenceDuration")->load();
    const float sensitivity= apvts.getRawParameterValue ("transientSensitivity")->load();
    const int   lookback   = (int) apvts.getRawParameterValue ("transientLookback")->load();
    const float fadeInMs   = apvts.getRawParameterValue ("chorusFadeIn")->load();
    const float tailMs     = apvts.getRawParameterValue ("chorusTail")->load();

    // Update detectors with current parameter values
    phraseDetector.setThresholdDb (threshDb);
    phraseDetector.setSilenceDurationMs (silMs);
    transientDetector.setSensitivity (sensitivity);

    const double sr = getSampleRate();
    const int fadeInSamples = (int)(fadeInMs  * 0.001 * sr);
    const int tailSamples   = (int)(tailMs    * 0.001 * sr);

    const bool isMono = (totalNumInputChannels == 1);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = isMono ? buffer.getReadPointer (0) : buffer.getReadPointer (1);

    float* outL = buffer.getWritePointer (0);
    float* outR = (totalNumOutputChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inputL = inL[i];
        const float inputR = inR[i];
        const float mono   = (inputL + inputR) * 0.5f;

        // 1. Ring buffer slot for current writePos
        const int bufSlot = (int)(writePos % (int64_t)lookaheadSamples);

        // 2. Read delayed output from ring buffer
        const float dryL  = dryBufL [bufSlot];
        const float dryR  = dryBufR [bufSlot];
        const float chorL = chorBufL[bufSlot];
        const float chorR = chorBufR[bufSlot];

        // 3. Write current input into dry ring buffer
        dryBufL[bufSlot] = inputL;
        dryBufR[bufSlot] = inputR;

        // 4. Process chorus on current input and store in chorus ring buffer
        auto [newChorL, newChorR] = chorusEngine.process (inputL, inputR, rate, depth);
        chorBufL[bufSlot] = newChorL;
        chorBufR[bufSlot] = newChorR;

        // 5. Run detection on current (raw, ahead-of-output) input
        transientDetector.process (mono, writePos);
        const bool phraseEnd = phraseDetector.process (mono, writePos);

        // 6. Update inputRmsDb from local RMS tracking
        rmsSmoothed = (float)(rmsAlpha * rmsSmoothed + (1.0 - rmsAlpha) * (double)(mono * mono));
        const float rmsNow = std::sqrt (rmsSmoothed);
        inputRmsDb.store (juce::Decibels::gainToDecibels (rmsNow));

        // 7. If a phrase end was detected, schedule a chorus zone
        if (phraseEnd)
        {
            const int64_t phraseEndPos   = phraseDetector.getLastPhraseEndPos();
            const int64_t transientPos   = transientDetector.getNthLastTransient (lookback, phraseEndPos);

            if (transientPos >= 0)
            {
                const int64_t endFrame = phraseEndPos + (int64_t)tailSamples;
                pendingZones.push_back ({ transientPos, endFrame, fadeInSamples, fadeInSamples });
            }
        }

        // 8. Determine the output frame (delayed by lookahead)
        const int64_t outputFrame = writePos - (int64_t)lookaheadSamples;

        if (outputFrame < 0)
        {
            // Still filling the lookahead buffer — output silence
            outL[i] = 0.0f;
            if (outR != nullptr)
                outR[i] = 0.0f;

            ++writePos;
            continue;
        }

        // 9. Evict expired zones and compute blend factor
        while (!pendingZones.empty() && outputFrame >= pendingZones.front().endFrame)
            pendingZones.pop_front();

        float blend = 0.0f;
        for (auto& zone : pendingZones)
        {
            if (outputFrame < zone.startFrame)
                continue; // not started yet

            if (outputFrame >= zone.endFrame)
                continue; // already expired (shouldn't happen after the eviction above, but be safe)

            const int64_t posInZone       = outputFrame - zone.startFrame;
            const int64_t zoneLength      = zone.endFrame - zone.startFrame;
            const int64_t fadeOutStart    = zoneLength - (int64_t)zone.fadeOutSamples;

            if (posInZone < (int64_t)zone.fadeInSamples)
            {
                blend = (float)posInZone / (float)std::max (1, zone.fadeInSamples);
            }
            else if (posInZone >= fadeOutStart)
            {
                const int64_t posInFade = posInZone - fadeOutStart;
                blend = 1.0f - (float)posInFade / (float)std::max (1, zone.fadeOutSamples);
            }
            else
            {
                blend = 1.0f;
            }

            break; // use only the first active zone
        }

        blend = std::clamp (blend, 0.0f, 1.0f);

        // 10. Update chorus-active flag
        chorusIsActive.store (blend > 0.01f);

        // 11. Mix dry + chorus and write output
        const float finalL = dryL + blend * chorMix * chorL;
        const float finalR = dryR + blend * chorMix * chorR;

        outL[i] = finalL;
        if (outR != nullptr)
            outR[i] = finalR;
        else
            outL[i] = (finalL + finalR) * 0.5f; // fold to mono if needed

        ++writePos;
    }
}

//==============================================================================
juce::AudioProcessorEditor* VocalMotzaProcessor::createEditor()
{
    return new VocalMotzaEditor (*this);
}

//==============================================================================
void VocalMotzaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VocalMotzaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
// Plugin entry point
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalMotzaProcessor();
}