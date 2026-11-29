// © 2026 Danvion Michael Grant — all rights reserved
// SynthVoice.h — the built-in synth voice: band-limited oscillator -> low-pass filter -> envelope.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

struct ArpSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

class ArpVoice : public juce::SynthesiserVoice
{
public:
    explicit ArpVoice (juce::AudioProcessorValueTreeState& state)
        : wave (state.getRawParameterValue ("wave")),
          cutoff (state.getRawParameterValue ("cutoff")),
          release (state.getRawParameterValue ("release"))
    {
    }

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<ArpSound*> (s) != nullptr; }

    void startNote (int note, float velocity, juce::SynthesiserSound*, int) override
    {
        const double sr = getSampleRate();
        phase = 0.0;
        increment = juce::MidiMessage::getMidiNoteInHertz (note) / sr;
        level = velocity * 0.25f;
        waveform = (int) wave->load();

        adsr.setSampleRate (sr);
        adsr.setParameters ({ 0.002f, 0.25f, 0.6f, release->load() });
        adsr.noteOn();

        const double fc = juce::jlimit (20.0, sr * 0.45, (double) cutoff->load());
        filter.setCoefficients (juce::IIRCoefficients::makeLowPass (sr, fc, 0.9));
        filter.reset();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            adsr.noteOff();
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (getCurrentlyPlayingNote() < 0)
            return;

        for (int i = start; i < start + num; ++i)
        {
            float s = filter.processSingleSampleRaw (oscillator()) * adsr.getNextSample() * level;

            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, i, s);

            phase += increment;
            if (phase >= 1.0)
                phase -= 1.0;

            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    // PolyBLEP smooths the oscillator's jumps to reduce aliasing.
    static double polyBlep (double t, double dt)
    {
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0;
        }
        if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            return t * t + t + t + 1.0;
        }
        return 0.0;
    }

    float oscillator() const
    {
        switch (waveform)
        {
            case 1: // square
            {
                double s = phase < 0.5 ? 1.0 : -1.0;
                s += polyBlep (phase, increment);
                s -= polyBlep (std::fmod (phase + 0.5, 1.0), increment);
                return (float) s;
            }
            case 2: // sine
                return (float) std::sin (juce::MathConstants<double>::twoPi * phase);
            default: // saw
                return (float) (2.0 * phase - 1.0 - polyBlep (phase, increment));
        }
    }

    std::atomic<float>* wave;
    std::atomic<float>* cutoff;
    std::atomic<float>* release;

    double phase = 0.0, increment = 0.0;
    float level = 0.0f;
    int waveform = 0;
    juce::ADSR adsr;
    juce::IIRFilter filter;
};
