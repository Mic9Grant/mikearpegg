// © 2026 Danvion Michael Grant — all rights reserved
// PluginProcessor.cpp — Custom Arp: a tempo-synced arpeggiator with a built-in synth and MIDI out.

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SynthVoice.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout CustomArpProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout layout;

    // How values read in the plugin window and in FL Studio's automation.
    const auto percent = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; })
        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100.0f; });
    const auto hertz = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz"; })
        .withValueFromStringFunction ([] (const String& t) { return t.containsIgnoreCase ("k") ? t.getFloatValue() * 1000.0f : t.getFloatValue(); });
    const auto seconds = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return v < 1.0f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; })
        .withValueFromStringFunction ([] (const String& t) { return t.containsIgnoreCase ("ms") ? t.getFloatValue() / 1000.0f : t.getFloatValue(); });

    // Arpeggiator
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 }, "Rate",
                    StringArray { "1/4", "1/8", "1/16", "1/32", "1/4 T", "1/8 T", "1/16 T" }, 2));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "pattern", 1 }, "Pattern",
                    StringArray { "Up", "Down", "Up-Down", "Random", "As Played", "Converge" }, 0));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "octaves", 1 }, "Octaves", 1, 4, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "gate", 1 }, "Gate",
                    NormalisableRange<float> (0.05f, 1.0f), 0.6f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "swing", 1 }, "Swing",
                    NormalisableRange<float> (0.0f, 0.75f), 0.0f, percent));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "latch", 1 }, "Latch", false));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "velocity", 1 }, "Velocity", 1, 127, 100));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "accentEvery", 1 }, "Accent Every", 0, 16, 4));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "accentAmount", 1 }, "Accent Amount", 0, 60, 27));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "probability", 1 }, "Probability",
                    NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));

    // Built-in synth
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "synthOn", 1 }, "Synth On", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Wave",
                    StringArray { "Saw", "Square", "Sine" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Cutoff",
                    NormalisableRange<float> (200.0f, 18000.0f, 0.0f, 0.3f), 3000.0f, hertz));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release",
                    NormalisableRange<float> (0.01f, 2.0f, 0.0f, 0.5f), 0.15f, seconds));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume",
                    NormalisableRange<float> (0.0f, 1.0f), 0.7f, percent));

    return layout;
}

CustomArpProcessor::CustomArpProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CustomArp", createLayout())
{
    rate         = state.getRawParameterValue ("rate");
    pattern      = state.getRawParameterValue ("pattern");
    octaves      = state.getRawParameterValue ("octaves");
    gate         = state.getRawParameterValue ("gate");
    swing        = state.getRawParameterValue ("swing");
    latch        = state.getRawParameterValue ("latch");
    velocity     = state.getRawParameterValue ("velocity");
    accentEvery  = state.getRawParameterValue ("accentEvery");
    accentAmount = state.getRawParameterValue ("accentAmount");
    probability  = state.getRawParameterValue ("probability");
    synthOn      = state.getRawParameterValue ("synthOn");
    volume       = state.getRawParameterValue ("volume");

    for (int i = 0; i < 8; ++i)
        synth.addVoice (new ArpVoice (state));
    synth.addSound (new ArpSound());

    sequence.reserve (512);
    pending.reserve (128);
}

bool CustomArpProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void CustomArpProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    synth.setCurrentPlaybackSampleRate (sr);
    pending.clear();
    expectedBeat = -1.0;
}

// Grid time of a step in beats. Odd steps are pushed late by the swing amount (up to 37.5% of a step).
double CustomArpProcessor::stepTimeInBeats (long long step, double stepBeats) const
{
    const double swingOffset = (step % 2 != 0) ? stepBeats * swing->load() * 0.5 : 0.0;
    return (double) step * stepBeats + swingOffset;
}

void CustomArpProcessor::flushAllNotes (juce::MidiBuffer& out, int sample)
{
    for (const auto& p : pending)
        out.addEvent (juce::MidiMessage::noteOff (1, p.note), sample);
    pending.clear();
}

void CustomArpProcessor::triggerStep (long long step, double stepBeats, double stepStartBeat, int offset,
                                      double beatsPerSample, int numSamples, juce::MidiBuffer& out)
{
    if (sequence.empty())
        return;

    // Probability: randomly skip steps (the melody does not advance on a skipped step).
    const float prob = probability->load();
    if (prob < 1.0f && std::uniform_real_distribution<float> (0.0f, 1.0f) (rng) >= prob)
        return;

    int note;
    if ((arp::Pattern) (int) pattern->load() == arp::Pattern::Random)
    {
        note = sequence[std::uniform_int_distribution<size_t> (0, sequence.size() - 1) (rng)];
    }
    else
    {
        if (noteIndex >= sequence.size())
            noteIndex = 0;
        note = sequence[noteIndex];
        noteIndex = (noteIndex + 1) % sequence.size();
    }

    // Accent every N steps on the grid.
    int vel = (int) velocity->load();
    const int every = (int) accentEvery->load();
    if (every > 0 && step % every == 0)
        vel += (int) accentAmount->load();
    vel = juce::jlimit (1, 127, vel);

    // Gate length, capped so a note always ends before the next step starts (no overlaps).
    const double nextStart = stepTimeInBeats (step + 1, stepBeats);
    const double maxLenBeats = nextStart - stepStartBeat;
    const double lenBeats = juce::jmin ((double) gate->load() * stepBeats, maxLenBeats);
    const int lenSamples = juce::jmax (1, (int) (lenBeats / beatsPerSample) - 1);

    out.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) vel), offset);

    const int offAt = offset + lenSamples;
    if (offAt < numSamples)
        out.addEvent (juce::MidiMessage::noteOff (1, note), offAt);
    else
        pending.push_back ({ note, offAt - numSamples });
}

void CustomArpProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    juce::MidiBuffer out;

    // 1. Input: update the note buffer and pass through non-note MIDI (CCs, pitch bend...).
    const bool isLatched = latch->load() > 0.5f;
    if (isLatched != lastLatch)
    {
        notes.latchChanged (isLatched);
        lastLatch = isLatched;
        sequenceDirty = true;
    }

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())
        {
            if (notes.noteOn (msg.getNoteNumber(), isLatched))
                noteIndex = 0; // a fresh chord starts the pattern from its first note
            sequenceDirty = true;
        }
        else if (msg.isNoteOff())
        {
            notes.noteOff (msg.getNoteNumber(), isLatched);
            sequenceDirty = true;
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            notes.clear();
            flushAllNotes (out, meta.samplePosition);
            sequenceDirty = true;
        }
        else
        {
            out.addEvent (msg, meta.samplePosition);
        }
    }

    // 2. Pattern: rebuild the sequence only when notes or pattern settings change.
    const int pat = (int) pattern->load();
    const int oct = (int) octaves->load();
    if (sequenceDirty || pat != lastPattern || oct != lastOctaves)
    {
        arp::buildSequence (notes.getActive(), (arp::Pattern) pat, oct, sequence);
        lastPattern = pat;
        lastOctaves = oct;
        sequenceDirty = false;
        if (noteIndex >= sequence.size())
            noteIndex = 0;
    }

    // 3. Note-offs carried over from the previous block.
    for (auto it = pending.begin(); it != pending.end();)
    {
        if (it->samplesLeft < numSamples)
        {
            out.addEvent (juce::MidiMessage::noteOff (1, it->note), it->samplesLeft);
            it = pending.erase (it);
        }
        else
        {
            it->samplesLeft -= numSamples;
            ++it;
        }
    }

    // 4. Clock: follow the host transport when it plays, otherwise free-run at the host tempo.
    double bpm = 120.0, hostBeat = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())
                bpm = *b;
            if (auto p = pos->getPpqPosition())
            {
                hostBeat = *p;
                playing = pos->getIsPlaying();
            }
        }
    }

    const double stepBeats = arp::rateToBeats ((int) rate->load());
    const double beatsPerSample = bpm / (60.0 * sampleRate);
    const double blockStart = playing ? hostBeat : freeBeat;
    const double blockEnd = blockStart + numSamples * beatsPerSample;

    // Re-align to the grid after a transport jump, start/stop, loop, or rate change.
    const bool jumped = std::abs (blockStart - expectedBeat) > beatsPerSample * 2.0;
    if (jumped || playing != wasPlaying || std::abs (stepBeats - lastStepBeats) > 1.0e-12)
        nextStep = (long long) std::ceil (blockStart / stepBeats - 1.0e-9);

    while (true)
    {
        const double t = stepTimeInBeats (nextStep, stepBeats);
        if (t >= blockEnd)
            break;

        // Round up to the first sample at or after the step time (tolerating tiny floating-point error).
        const int offset = juce::jlimit (0, numSamples - 1,
                                         (int) std::ceil ((t - blockStart) / beatsPerSample - 1.0e-4));
        triggerStep (nextStep, stepBeats, t, offset, beatsPerSample, numSamples, out);
        ++nextStep;
    }

    expectedBeat = blockEnd;
    freeBeat = blockEnd;
    wasPlaying = playing;
    lastStepBeats = stepBeats;

    // 5. Output: render the built-in synth, then send the arp's notes out as MIDI.
    if (synthOn->load() > 0.5f)
    {
        synth.renderNextBlock (buffer, out, 0, numSamples);
        buffer.applyGain (volume->load());
    }
    else
    {
        synth.allNotesOff (0, false);
    }

    midi.swapWith (out);
}

juce::AudioProcessorEditor* CustomArpProcessor::createEditor()
{
    return new CustomArpEditor (*this);
}

void CustomArpProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void CustomArpProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CustomArpProcessor();
}
