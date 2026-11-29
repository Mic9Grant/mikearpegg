// © 2026 Danvion Michael Grant — all rights reserved
// HostTest.cpp — runs the real plugin in a fake host and checks timing, order, gate, swing and audio.

#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
    if (! ok)
        ++failures;
}

struct FakePlayHead : juce::AudioPlayHead
{
    double bpm = 120.0, ppq = 0.0;
    bool playing = true;

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setPpqPosition (ppq);
        info.setIsPlaying (playing);
        return info;
    }
};

struct Event
{
    long long time;
    bool on;
    int note, vel;
};

struct Run
{
    std::vector<Event> events;
    float peak = 0.0f;
};

void setParam (CustomArpProcessor& p, const char* id, float plainValue)
{
    auto* param = p.state.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

Run run (CustomArpProcessor& proc, FakePlayHead& head, double sr, int block, double seconds,
         const std::vector<int>& chord)
{
    Run r;
    juce::AudioBuffer<float> audio (2, block);
    const long long total = (long long) (seconds * sr);

    for (long long t = 0; t < total; t += block)
    {
        juce::MidiBuffer midi;
        if (t == 0)
            for (int n : chord)
                midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);

        proc.processBlock (audio, midi);
        r.peak = juce::jmax (r.peak, audio.getMagnitude (0, block));

        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            if (msg.isNoteOnOrOff() && t + m.samplePosition < total)
                r.events.push_back ({ t + m.samplePosition, msg.isNoteOn(), msg.getNoteNumber(), msg.getVelocity() });
        }
        head.ppq += block * head.bpm / (60.0 * sr);
    }
    return r;
}

std::vector<Event> onsOf (const Run& r)
{
    std::vector<Event> ons;
    for (auto& e : r.events)
        if (e.on)
            ons.push_back (e);
    return ons;
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    // Optional: ArpHostTest --snapshot ui.png renders the plugin window to an image.
    if (argc == 3 && juce::String (argv[1]) == "--snapshot")
    {
        CustomArpProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        out.deleteFile();
        juce::FileOutputStream stream (out);
        juce::PNGImageFormat().writeImageToStream (image, stream);
        return 0;
    }
    const double sr = 48000.0;
    const int block = 512;

    // Test 1: 120 BPM, 1/16, Up, gate 60%, playing transport
    {
        CustomArpProcessor proc;
        FakePlayHead head;
        proc.setPlayHead (&head);
        proc.prepareToPlay (sr, block);
        setParam (proc, "gate", 0.6f);

        auto r = run (proc, head, sr, block, 2.0, { 60, 64, 67 });
        auto ons = onsOf (r);

        check (ons.size() == 16, "16 notes in 2 s at 1/16 and 120 BPM (got " + juce::String ((int) ons.size()) + ")");

        bool spacingOk = true;
        for (size_t i = 1; i < ons.size(); ++i)
            spacingOk &= ons[i].time - ons[i - 1].time == 6000;
        check (spacingOk, "Steps are exactly 6000 samples (0.125 s) apart");

        bool orderOk = ons.size() >= 6;
        const int want[] = { 60, 64, 67 };
        for (size_t i = 0; i < ons.size(); ++i)
            orderOk &= ons[i].note == want[i % 3];
        check (orderOk, "Order is C E G C E G ...");

        long long gateLen = -1;
        for (auto& e : r.events)
            if (! e.on && e.note == 60) { gateLen = e.time - ons[0].time; break; }
        check (std::llabs (gateLen - 3600) <= 2, "Gate 60% = 3600 samples (got " + juce::String (gateLen) + ")");

        check (ons[0].vel == 127 && ons[1].vel == 100, "Accent on step 1 (vel 127), normal after (vel 100)");
        check (r.peak > 0.01f, "Built-in synth makes sound (peak " + juce::String (r.peak, 3) + ")");

        int open = 0;
        for (auto& e : r.events)
            open += e.on ? 1 : -1;
        check (open <= 1, "Every note-off is sent (at most the last note still sounding)");
    }

    // Test 2: swing 50% delays odd steps by 25% of a step
    {
        CustomArpProcessor proc;
        FakePlayHead head;
        proc.setPlayHead (&head);
        proc.prepareToPlay (sr, block);
        setParam (proc, "swing", 0.5f);

        auto ons = onsOf (run (proc, head, sr, block, 1.0, { 60, 64, 67 }));
        check (ons.size() >= 3
                   && std::llabs ((ons[1].time - ons[0].time) - 7500) <= 1
                   && std::llabs ((ons[2].time - ons[1].time) - 4500) <= 1,
               "Swing 50%: long-short spacing of 7500 / 4500 samples");
    }

    // Test 3: transport stopped -> free-runs at host tempo; Down pattern; 1/8
    {
        CustomArpProcessor proc;
        FakePlayHead head;
        head.playing = false;
        proc.setPlayHead (&head);
        proc.prepareToPlay (sr, block);
        setParam (proc, "pattern", 1.0f); // Down
        setParam (proc, "rate", 1.0f);    // 1/8

        auto ons = onsOf (run (proc, head, sr, block, 1.0, { 60, 64, 67 }));
        check (ons.size() == 4 && ons[0].note == 67 && ons[1].note == 64 && ons[2].note == 60,
               "Stopped transport still plays; Down at 1/8 gives 4 notes in 1 s: G E C G");
    }

    // Test 4: probability 0 plays nothing
    {
        CustomArpProcessor proc;
        FakePlayHead head;
        proc.setPlayHead (&head);
        proc.prepareToPlay (sr, block);
        setParam (proc, "probability", 0.0f);
        check (onsOf (run (proc, head, sr, block, 1.0, { 60 })).empty(), "Probability 0 skips every step");
    }

    // Test 5: state save and restore
    {
        CustomArpProcessor a, b;
        setParam (a, "octaves", 3.0f);
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        check ((int) b.state.getRawParameterValue ("octaves")->load() == 3, "Settings are saved with the project");
    }

    std::printf (failures == 0 ? "\nAll host tests passed.\n" : "\nSome host tests failed.\n");
    return failures == 0 ? 0 : 1;
}
