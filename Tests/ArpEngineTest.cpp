// © 2026 Danvion Michael Grant — all rights reserved
// ArpEngineTest.cpp — checks the note buffer and every pattern against known output.

#include "ArpEngine.h"
#include <cstdio>
#include <string>

static int failures = 0;

static void expect (const std::vector<int>& got, const std::vector<int>& want, const char* name)
{
    if (got == want)
    {
        std::printf ("PASS  %s\n", name);
        return;
    }
    std::string g, w;
    for (int n : got) g += std::to_string (n) + " ";
    for (int n : want) w += std::to_string (n) + " ";
    std::printf ("FAIL  %s\n      got:  %s\n      want: %s\n", name, g.c_str(), w.c_str());
    ++failures;
}

int main()
{
    using arp::Pattern;
    std::vector<int> seq;
    const std::vector<int> chord { 64, 60, 67 }; // E, C, G pressed in that order

    arp::buildSequence (chord, Pattern::Up, 2, seq);
    expect (seq, { 60, 64, 67, 72, 76, 79 }, "Up, 2 octaves");

    arp::buildSequence (chord, Pattern::Down, 1, seq);
    expect (seq, { 67, 64, 60 }, "Down");

    arp::buildSequence (chord, Pattern::UpDown, 2, seq);
    expect (seq, { 60, 64, 67, 72, 76, 79, 76, 72, 67, 64 }, "Up-Down, 2 octaves");

    arp::buildSequence (chord, Pattern::AsPlayed, 1, seq);
    expect (seq, { 64, 60, 67 }, "As Played");

    arp::buildSequence (chord, Pattern::Converge, 1, seq);
    expect (seq, { 60, 67, 64 }, "Converge");

    arp::buildSequence ({ 60, 62, 64, 65 }, Pattern::Converge, 1, seq);
    expect (seq, { 60, 65, 62, 64 }, "Converge, 4 notes");

    arp::buildSequence ({ 120 }, Pattern::Up, 3, seq);
    expect (seq, { 120 }, "Octaves stay inside MIDI range");

    // Latch behaviour
    arp::NoteBuffer buf;
    buf.noteOn (60, true);
    buf.noteOn (64, true);
    buf.noteOff (60, true);
    buf.noteOff (64, true);
    expect (buf.getActive(), { 60, 64 }, "Latch keeps released notes");
    buf.noteOn (67, true);
    expect (buf.getActive(), { 67 }, "Latch: new chord replaces old");
    buf.latchChanged (false);
    expect (buf.getActive(), { 67 }, "Latch off keeps held notes");
    buf.noteOff (67, false);
    expect (buf.getActive(), {}, "Release without latch clears");

    std::printf (failures == 0 ? "\nAll tests passed.\n" : "\n%d test(s) failed.\n", failures);
    return failures == 0 ? 0 : 1;
}
