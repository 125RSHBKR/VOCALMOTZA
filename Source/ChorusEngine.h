#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <array>
#include <vector>

class ChorusEngine
{
public:
    static constexpr int MAX_DELAY_SAMPLES = 8192;
    static constexpr int NUM_VOICES = 4;

    ChorusEngine() = default;

    void prepare(double sampleRate)
    {
        mSampleRate = sampleRate;

        for (int v = 0; v < NUM_VOICES; ++v)
        {
            mDelayBufferL[v].assign(MAX_DELAY_SAMPLES, 0.0f);
            mDelayBufferR[v].assign(MAX_DELAY_SAMPLES, 0.0f);
            mWritePos[v] = 0;
            mLfoPhase[v] = kLfoInitPhases[v];
        }
    }

    void reset()
    {
        for (int v = 0; v < NUM_VOICES; ++v)
        {
            std::fill(mDelayBufferL[v].begin(), mDelayBufferL[v].end(), 0.0f);
            std::fill(mDelayBufferR[v].begin(), mDelayBufferR[v].end(), 0.0f);
            mWritePos[v] = 0;
            mLfoPhase[v] = kLfoInitPhases[v];
        }
    }

    std::pair<float, float> process(float L, float R, float rate, float depth)
    {
        float outL = 0.0f;
        float outR = 0.0f;

        const float lfoIncrement = static_cast<float>(rate * juce::MathConstants<double>::twoPi / mSampleRate);
        const float maxModSamples = depth * 5.0e-3f * static_cast<float>(mSampleRate);

        for (int v = 0; v < NUM_VOICES; ++v)
        {
            // Write current input into delay buffer
            mDelayBufferL[v][mWritePos[v]] = L;
            mDelayBufferR[v][mWritePos[v]] = R;

            // Compute LFO modulation
            const float lfoValue = std::sin(mLfoPhase[v]); // -1..+1

            // Base delay in samples + LFO modulation
            const float baseDelaySamples = static_cast<float>(kBaseDelayMs[v] * 1e-3 * mSampleRate);
            const float delaySamples = baseDelaySamples + lfoValue * maxModSamples;

            // Clamp to valid range
            const float clampedDelay = std::max(1.0f, std::min(delaySamples, static_cast<float>(MAX_DELAY_SAMPLES - 1)));

            // Fractional read position
            const float readPosF = static_cast<float>(mWritePos[v]) - clampedDelay;
            int readPos0 = static_cast<int>(std::floor(readPosF));
            const float frac = readPosF - static_cast<float>(readPos0);

            // Wrap indices
            readPos0 = ((readPos0 % MAX_DELAY_SAMPLES) + MAX_DELAY_SAMPLES) % MAX_DELAY_SAMPLES;
            const int readPos1 = (readPos0 + 1) % MAX_DELAY_SAMPLES;

            // Linear interpolation
            const float sampleL = mDelayBufferL[v][readPos0] + frac * (mDelayBufferL[v][readPos1] - mDelayBufferL[v][readPos0]);
            const float sampleR = mDelayBufferR[v][readPos0] + frac * (mDelayBufferR[v][readPos1] - mDelayBufferR[v][readPos0]);

            // Apply panning
            const float pan = kVoicePan[v]; // -1..+1
            const float gainL = std::sqrt(0.5f * (1.0f - pan));
            const float gainR = std::sqrt(0.5f * (1.0f + pan));

            outL += sampleL * gainL;
            outR += sampleR * gainR;

            // Advance LFO phase
            mLfoPhase[v] += lfoIncrement;
            if (mLfoPhase[v] >= static_cast<float>(juce::MathConstants<double>::twoPi))
                mLfoPhase[v] -= static_cast<float>(juce::MathConstants<double>::twoPi);

            // Advance write position
            mWritePos[v] = (mWritePos[v] + 1) % MAX_DELAY_SAMPLES;
        }

        // Normalize: average over voices, divided by sqrt(numVoices)
        const float norm = 1.0f / (static_cast<float>(NUM_VOICES) / std::sqrt(static_cast<float>(NUM_VOICES)));
        outL *= norm;
        outR *= norm;

        return { outL, outR };
    }

private:
    double mSampleRate = 44100.0;

    // Base delays in ms
    static constexpr std::array<double, NUM_VOICES> kBaseDelayMs  = { 7.0, 13.0, 18.0, 23.0 };
    // Pan positions: -1 = hard left, +1 = hard right
    static constexpr std::array<float,  NUM_VOICES> kVoicePan     = { -0.7f, 0.7f, -0.4f, 0.4f };
    // LFO initial phases
    static constexpr std::array<float,  NUM_VOICES> kLfoInitPhases = {
        0.0f,
        static_cast<float>(juce::MathConstants<double>::pi / 2.0),
        static_cast<float>(juce::MathConstants<double>::pi),
        static_cast<float>(3.0 * juce::MathConstants<double>::pi / 2.0)
    };

    std::array<std::vector<float>, NUM_VOICES> mDelayBufferL;
    std::array<std::vector<float>, NUM_VOICES> mDelayBufferR;
    std::array<int,   NUM_VOICES> mWritePos    = {};
    std::array<float, NUM_VOICES> mLfoPhase    = {};
};