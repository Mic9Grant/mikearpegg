// © 2026 Danvion Michael Grant — all rights reserved
// ArpEngine.h — note buffer and pattern generator for Custom Arp.
// Pure C++ with no JUCE dependency, so it can be unit-tested on its own.

#pragma once

#include <algorithm>
#include <vector>

namespace arp
{

enum class Pattern { Up = 0, Down, UpDown, Random, AsPlayed, Converge };

// Tracks keys held down and the notes the arpeggiator plays.
// The two lists differ only when Latch is on.
class NoteBuffer
{
public:
    NoteBuffer()
    {
        held.reserve (128);
        active.reserve (128);
    }

    // Returns true when this note starts a fresh chord (the arp should restart its pattern).
    bool noteOn (int note, bool latch)
    {
        if (contains (held, note))
            return false;

        bool freshChord = active.empty();

        // With latch on, a new chord played after all keys were released replaces the old one.
        if (latch && held.empty())
        {
            active.clear();
            freshChord = true;
        }

        held.push_back (note);
        if (! contains (active, note))
            active.push_back (note);

        return freshChord;
    }

    void noteOff (int note, bool latch)
    {
        erase (held, note);
        if (! latch)
            erase (active, note);
    }

    // Turning latch off drops notes that are no longer physically held.
    void latchChanged (bool latch)
    {
        if (! latch)
            active = held;
    }

    void clear()
    {
        held.clear();
        active.clear();
    }

    const std::vector<int>& getActive() const noexcept { return active; }

private:
    static bool contains (const std::vector<int>& v, int n) { return std::find (v.begin(), v.end(), n) != v.end(); }
    static void erase (std::vector<int>& v, int n) { v.erase (std::remove (v.begin(), v.end(), n), v.end()); }

    std::vector<int> held, active;
};

// Turns the active notes into the ordered sequence the arp steps through.
// 'Random' returns the expanded note pool; the processor picks from it each step.
inline void buildSequence (const std::vector<int>& active, Pattern pattern, int octaves, std::vector<int>& out)
{
    out.clear();
    if (active.empty())
        return;

    std::vector<int> base (active);
    if (pattern != Pattern::AsPlayed)
        std::sort (base.begin(), base.end());

    // Octave expansion: repeat the chord 12 semitones higher per extra octave.
    for (int o = 0; o < std::max (1, octaves); ++o)
        for (int n : base)
            if (n + 12 * o <= 127)
                out.push_back (n + 12 * o);

    switch (pattern)
    {
        case Pattern::Down:
            std::reverse (out.begin(), out.end());
            break;

        case Pattern::UpDown:
            // Up, then back down without repeating the top and bottom notes.
            if (out.size() > 2)
                for (int i = (int) out.size() - 2; i >= 1; --i)
                    out.push_back (out[(size_t) i]);
            break;

        case Pattern::Converge:
        {
            // Lowest, highest, second-lowest, second-highest...
            std::vector<int> sorted (out);
            std::sort (sorted.begin(), sorted.end());
            out.clear();
            size_t lo = 0, hi = sorted.size() - 1;
            while (lo <= hi)
            {
                out.push_back (sorted[lo]);
                if (hi != lo)
                    out.push_back (sorted[hi]);
                ++lo;
                if (hi == 0)
                    break;
                --hi;
            }
            break;
        }

        case Pattern::Up:
        case Pattern::Random:
        case Pattern::AsPlayed:
        default:
            break;
    }
}

// Note-length values for the Rate parameter, in beats (quarter notes).
inline double rateToBeats (int rateIndex)
{
    static const double beats[] = { 1.0, 0.5, 0.25, 0.125, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };
    return beats[std::clamp (rateIndex, 0, 6)];
}

} // namespace arp
