#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <array>
#include <cstdint>

class TransientDetector
{
public:
    TransientDetector() = default;

    void prepare(double sampleRate)
    {
        currentSampleRate = sampleRate;
        minTransientInterval = (int)(sampleRate * 0.060); // 60ms
        // 1-pole high-pass: y[n] = x[n] - x[n-1] + coeff * y[n-1]
        // cutoff ~500 Hz: coeff = exp(-2*pi*fc/fs)
        hpCoeff = (float)std::exp(-2.0 * juce::MathConstants<double>::pi * 500.0 / sampleRate);
        reset();
    }

    void reset()
    {
        hpPrevIn      = 0.0f;
        hpPrevOut     = 0.0f;
        prevEnergy    = 0.0f;
        lastTransientPos = -1LL;
        transientCount = 0;
        transientHead  = 0;
        transientBuf.fill(-1LL);
    }

    void setSensitivity(float s)
    {
        // clamp to [0,1]
        sensitivity = juce::jlimit(0.0f, 1.0f, s);
    }

    // Call once per sample with the mono input and its absolute position
    void process(float monoSample, int64_t absolutePos)
    {
        // --- 1-pole high-pass filter ---
        // H(z) = (1 - z^-1) / (1 - coeff*z^-1)
        float hpOut = monoSample - hpPrevIn + hpCoeff * hpPrevOut;
        hpPrevIn  = monoSample;
        hpPrevOut = hpOut;

        // --- Energy delta ---
        float energy = hpOut * hpOut;
        float delta  = energy - prevEnergy;
        prevEnergy   = energy;

        // --- Threshold: higher sensitivity → lower threshold → more transients ---
        float threshold = (1.0f - sensitivity) * 0.05f + 0.001f;

        if (delta > threshold)
        {
            // Enforce minimum interval
            if (lastTransientPos < 0 || (absolutePos - lastTransientPos) >= (int64_t)minTransientInterval)
            {
                // Store in circular buffer
                transientBuf[transientHead] = absolutePos;
                transientHead = (transientHead + 1) & (kBufSize - 1);
                if (transientCount < kBufSize)
                    ++transientCount;
                lastTransientPos = absolutePos;
            }
        }
    }

    /**
     * Returns the n-th last transient strictly before `beforePos`.
     * n=1 → most recent, n=2 → second most recent.
     * Returns -1 if not enough transients found.
     */
    int64_t getNthLastTransient(int n, int64_t beforePos) const
    {
        if (n < 1 || n > kBufSize)
            return -1LL;

        int found = 0;
        // Walk backwards through circular buffer
        for (int i = 1; i <= kBufSize; ++i)
        {
            int idx = ((transientHead - i) + kBufSize) & (kBufSize - 1);
            int64_t pos = transientBuf[idx];
            if (pos < 0LL)
                break; // no more valid entries

            if (pos < beforePos)
            {
                ++found;
                if (found == n)
                    return pos;
            }
        }
        return -1LL;
    }

private:
    static constexpr int kBufSize = 16; // must be power-of-two

    double  currentSampleRate = 44100.0;
    int     minTransientInterval = 2646; // 60ms @ 44100

    // High-pass filter state
    float   hpCoeff   = 0.0f;
    float   hpPrevIn  = 0.0f;
    float   hpPrevOut = 0.0f;

    float   prevEnergy = 0.0f;
    float   sensitivity = 0.5f;

    int64_t lastTransientPos = -1LL;

    // Circular buffer of absolute transient positions
    std::array<int64_t, kBufSize> transientBuf {};
    int  transientHead  = 0;   // next write index
    int  transientCount = 0;   // how many valid entries (up to kBufSize)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransientDetector)
};