// © 2026 Danvion Michael Grant — all rights reserved
// PluginProcessor.h — Custom Arp audio processor.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <random>
#include "ArpEngine.h"

class CustomArpProcessor : public juce::AudioProcessor
{
public:
    CustomArpProcessor();
    ~CustomArpProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState state;

private:
    struct PendingOff
    {
        int note;
        int samplesLeft;
    };

    double stepTimeInBeats (long long step, double stepBeats) const;
    void triggerStep (long long step, double stepBeats, double stepStartBeat, int offset,
                      double beatsPerSample, int numSamples, juce::MidiBuffer& out);
    void flushAllNotes (juce::MidiBuffer& out, int sample);

    // Parameters (read lock-free on the audio thread)
    std::atomic<float> *rate, *pattern, *octaves, *gate, *swing, *latch, *velocity,
                       *accentEvery, *accentAmount, *probability, *synthOn, *volume;

    arp::NoteBuffer notes;
    std::vector<int> sequence;
    bool sequenceDirty = true;
    int lastPattern = -1, lastOctaves = -1;
    bool lastLatch = false;

    // Clock state
    double sampleRate = 44100.0;
    long long nextStep = 0;
    size_t noteIndex = 0;
    double freeBeat = 0.0;          // internal beat position when the host transport is stopped
    double expectedBeat = -1.0;     // where we expect the next block to start
    double lastStepBeats = -1.0;
    bool wasPlaying = false;

    std::vector<PendingOff> pending;
    std::mt19937 rng { 0x5eed };

    juce::Synthesiser synth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CustomArpProcessor)
};
