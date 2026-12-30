// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include <cstdint>
#include <utility>
#include <vector>

namespace pedal
{

//
// THE DRUM MACHINE: the metronome's styles besides its click - rock, disco, bossa nova and the
// rest, as the preset rhythms of an 80s home keyboard were. The metronome keeps the time; the
// styles are what it plays on it, and the kit plays them.
//

enum DrumVoice { Kick, Snare, Rim, ClosedHat, OpenHat, Ride, Cowbell, Clave, LowTom, HighTom, Shaker, drumVoices };

//
// A style: its name, as the command takes it; the beats in its bar, each cut into so many
// steps (4, sixteenths; 3, triplets, for a shuffle or 12/8; 2, eighths); how many bars it runs
// before it goes round; and, for each drum it uses, a line of that many steps: X a loud hit,
// x a hit, o a soft one (a ghost note), anything else none.
//
struct DrumStyle
{
    const char* name;
    int beats, steps, bars;
    std::vector<std::pair<DrumVoice, const char*>> lines;
};

// the styles, from 0, the plain click - no lines: the metronome's own
const std::vector<DrumStyle>& drumStyles();

// a style's hit on a step: 0, none, else how hard, up to 1
float drumHit(char c);

//
// THE KIT: each drum made from a tone or hiss and how it dies away, as the drum machines of the
// time made them - nothing recorded, so nothing to load, and next to nothing for the Pi to do.
// A closed hi-hat stops an open one ringing, as a real one does.
//
class DrumKit
{
public:
    void prepare(double fs);
    void hit(DrumVoice, float howHard);   // audio thread
    float next();                         // audio thread: the kit's next sample, about -1 to 1

private:
    struct Voice
    {
        float amp = 0.0f, decay = 0.0f;   // its level, and what it is multiplied by each sample
        float amp2 = 0.0f, decay2 = 0.0f; // a second part: the snare's tone, the kick's pitch drop
        double phase = 0.0, phase2 = 0.0;
    };

    float noise();
    float bright(float x, float& lp1, float& lp2, float a);   // hiss with its lows taken out

    double fs = 48000.0;
    Voice v[drumVoices];
    std::uint32_t seed = 22222u;
    float hatLp1 = 0, hatLp2 = 0, snareLp1 = 0, snareLp2 = 0, shakeLp1 = 0, shakeLp2 = 0, rideLp1 = 0, rideLp2 = 0;
    float hiA = 0, midA = 0;   // the hiss filters' coefficients
};

} // namespace pedal
