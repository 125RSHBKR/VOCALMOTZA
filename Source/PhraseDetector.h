#pragma once
#include <JuceHeader.h>

class PhraseDetector
{
public:
    PhraseDetector() = default;

    void prepare(double sr)
    {
        sampleRate = sr;
        alpha = std::exp(-1.0 / (0.05 * sampleRate));
        reset();
    }

    void reset()
    {
        rmsSmoothed       = 0.0f;
        state             = State::SILENCE;
        silenceStartPos   = -1;
        phraseEndTriggered = false;
        lastPhraseEndPos  = -1;
    }

    void setThresholdDb(float db)
    {
        thresholdLinear = juce::Decibels::decibelsToGain(db);
    }

    void setSilenceDurationMs(float ms)
    {
        silenceDurationSamples = (int64_t)(ms * 0.001 * sampleRate);
    }

    // Returns true on the sample when a phrase end is detected.
    bool process(float monoSample, int64_t absolutePos)
    {
        phraseEndTriggered = false;

        // Update smoothed RMS
        float sq = monoSample * monoSample;
        rmsSmoothed = (float)(alpha * rmsSmoothed + (1.0 - alpha) * sq);
        float rmsNow = std::sqrt(rmsSmoothed);

        switch (state)
        {
            case State::SILENCE:
                if (rmsNow > thresholdLinear)
                {
                    state           = State::ACTIVE;
                    silenceStartPos = -1;
                }
                break;

            case State::ACTIVE:
                if (rmsNow > thresholdLinear)
                {
                    // Still active – reset any pending silence measurement
                    silenceStartPos = -1;
                }
                else
                {
                    // Below threshold
                    if (silenceStartPos < 0)
                        silenceStartPos = absolutePos; // first sub-threshold sample

                    int64_t silenceDuration = absolutePos - silenceStartPos;
                    if (silenceDuration >= silenceDurationSamples)
                    {
                        // Phrase has ended
                        lastPhraseEndPos   = silenceStartPos;
                        phraseEndTriggered = true;
                        state              = State::SILENCE;
                        silenceStartPos    = -1;
                    }
                }
                break;
        }

        return phraseEndTriggered;
    }

    int64_t getLastPhraseEndPos() const { return lastPhraseEndPos; }

    // Expose the current smoothed RMS value so the processor can compute inputRmsDb
    float getSmoothedRms() const { return std::sqrt(rmsSmoothed); }

private:
    enum class State { SILENCE, ACTIVE };

    double  sampleRate             = 44100.0;
    double  alpha                  = 0.0;
    float   rmsSmoothed            = 0.0f;
    float   thresholdLinear        = juce::Decibels::decibelsToGain(-40.0f);
    int64_t silenceDurationSamples = 8820; // 200 ms @ 44100
    int64_t silenceStartPos        = -1;
    int64_t lastPhraseEndPos       = -1;
    bool    phraseEndTriggered     = false;
    State   state                  = State::SILENCE;
};