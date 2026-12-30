// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Drums.h"

#include <cmath>

namespace pedal
{

namespace
{
    constexpr double twoPi = 6.283185307179586;
}

//============================================================================== the styles

const std::vector<DrumStyle>& drumStyles()
{
    // Each line is one bar (or two) of steps, a character a step: X loud, x a hit, o soft.
    static const std::vector<DrumStyle> styles = {
        { "click", 4, 1, 1, {} },

        // an eight-beat: the kick on 1, 3 and the "and" after it, the snare on 2 and 4
        { "rock", 4, 4, 1, {
            { Kick,      "X.......X.x....." },
            { Snare,     "....X.......X..." },
            { ClosedHat, "x.x.x.x.x.x.x.x." } } },

        // four on the floor, the open hi-hat on every off-beat
        { "disco", 4, 4, 1, {
            { Kick,      "X...X...X...X..." },
            { Snare,     "....X.......X..." },
            { ClosedHat, "x...x...x...x..." },
            { OpenHat,   "..x...x...x...x." } } },

        // sixteenths on the hi-hat, ghost notes on the snare, the kick syncopated
        { "funk", 4, 4, 1, {
            { Kick,      "X......x..X..x.." },
            { Snare,     "....X..o.o..X..o" },
            { ClosedHat, "xoxoxoxoxoxoxoxo" } } },

        // triplets, the middle one left out: the blues' lope
        { "shuffle", 4, 3, 1, {
            { Kick,      "X.....X....." },
            { Snare,     "...X.....X.." },
            { ClosedHat, "x.xx.xx.xx.x" } } },

        // the jazz ride's "ding, ding-a ding", the hi-hat's foot on 2 and 4, a soft kick under it
        { "swing", 4, 3, 1, {
            { Ride,      "X..x.xX..x.x" },
            { ClosedHat, "...x.....x.." },
            { Kick,      "o..o..o..o.." } } },

        // the one drop: nothing on 1, the kick and the rim together on 3
        { "reggae", 4, 4, 1, {
            { Kick,      "........X......." },
            { Rim,       "........X......." },
            { ClosedHat, "x.x.x.x.x.x.x.x." } } },

        // two bars of eighths: the kick's steady lilt, the rim's bossa clave across them
        { "bossa", 4, 2, 2, {
            { Kick,      "X..xX..xX..xX..x" },
            { Rim,       "x..x..x...x..x.." },
            { ClosedHat, "oooooooooooooooo" } } },

        // the clave's 3-2, congas answering it, a shaker
        { "rhumba", 4, 4, 1, {
            { Kick,      "X..x....X..x...." },
            { Clave,     "X..x..x...x.x..." },
            { HighTom,   "......x.......x." },
            { LowTom,    ".......x.......x" },
            { Shaker,    "x.x.x.x.x.x.x.x." } } },

        // the surdo's push to the second beat, a shaker on every sixteenth, the rim's pattern
        { "samba", 4, 4, 1, {
            { Kick,      "x..oX..ox..oX..o" },
            { Shaker,    "xooXxooXxooXxooX" },
            { Rim,       "x..x..x...x..x.." } } },

        // three to a bar: the kick on 1, the hi-hat and rim on 2 and 3
        { "waltz", 3, 2, 1, {
            { Kick,      "X....." },
            { ClosedHat, "x.x.x." },
            { Rim,       "..x.x." } } },

        // 12/8: four beats of three, the hi-hat on every one, the snare on 2 and 4
        { "slow-rock", 4, 3, 1, {
            { Kick,      "X.....X..x.." },
            { Snare,     "...X.....X.." },
            { ClosedHat, "XxxXxxXxxXxx" } } },

        // the train beat: the snare on every sixteenth, loud on 2 and 4
        { "country", 4, 4, 1, {
            { Kick,      "X.......X......." },
            { Snare,     "ooooXoooooooXooo" } } },
    };
    return styles;
}

float drumHit(char c)
{
    switch (c)
    {
        case 'X': return 1.0f;
        case 'x': return 0.7f;
        case 'o': return 0.35f;
        default:  return 0.0f;
    }
}

//============================================================================== the kit

void DrumKit::prepare(double sampleRate)
{
    fs = sampleRate;
    for (auto& x : v) x = Voice {};
    hatLp1 = hatLp2 = snareLp1 = snareLp2 = shakeLp1 = shakeLp2 = rideLp1 = rideLp2 = 0.0f;
    hiA = (float) (1.0 - std::exp(-twoPi * 6000.0 / fs));    // the hi-hats' hiss: above 6 kHz
    midA = (float) (1.0 - std::exp(-twoPi * 1500.0 / fs));   // the snare's: above 1.5 kHz
}

void DrumKit::hit(DrumVoice d, float howHard)
{
    const auto dies = [this] (double seconds) { return (float) std::exp(-1.0 / (seconds * fs)); };
    Voice& x = v[d];
    x.amp = howHard;
    x.phase = x.phase2 = 0.0;
    switch (d)
    {
        case Kick:      x.decay = dies(0.25);  x.amp2 = 1.0f; x.decay2 = dies(0.03); break;      // amp2: its pitch, falling
        case Snare:     x.decay = dies(0.12);  x.amp2 = howHard; x.decay2 = dies(0.05); break;   // amp2: its tone
        case Rim:       x.decay = dies(0.012); break;
        case ClosedHat: x.decay = dies(0.035); v[OpenHat].amp = 0.0f; break;   // and the open one stops
        case OpenHat:   x.decay = dies(0.3);   break;
        case Ride:      x.decay = dies(0.6);   x.amp2 = howHard; x.decay2 = dies(0.05); break;   // amp2: the ping
        case Cowbell:   x.decay = dies(0.09);  break;
        case Clave:     x.decay = dies(0.025); break;
        case LowTom:    x.decay = dies(0.2);   x.amp2 = 1.0f; x.decay2 = dies(0.08); break;
        case HighTom:   x.decay = dies(0.16);  x.amp2 = 1.0f; x.decay2 = dies(0.08); break;
        case Shaker:    x.decay = dies(0.03);  break;
        case drumVoices: break;
    }
}

float DrumKit::noise()
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (float) seed * (2.0f / 4294967296.0f) - 1.0f;
}

float DrumKit::bright(float x, float& lp1, float& lp2, float a)
{
    lp1 += a * (x - lp1);
    const float once = x - lp1;
    lp2 += a * (once - lp2);
    return once - lp2;
}

float DrumKit::next()
{
    float out = 0.0f;
    const float hiss = noise();
    const auto sine = [this] (double& phase, double hz) { const float s = (float) std::sin(phase); phase += twoPi * hz / fs; return s; };
    const auto square = [this] (double& phase, double hz) { const float s = phase < 0.5 ? 1.0f : -1.0f; phase += hz / fs; if (phase >= 1.0) phase -= 1.0; return s; };
    const float hat = bright(hiss, hatLp1, hatLp2, hiA);

    if (Voice& x = v[Kick]; x.amp > 1e-4f)
    {
        out += 0.9f * x.amp * sine(x.phase, 48.0 + 110.0 * x.amp2);   // a thump, from 158 Hz down to 48
        x.amp *= x.decay; x.amp2 *= x.decay2;
    }
    if (Voice& x = v[Snare]; x.amp > 1e-4f || x.amp2 > 1e-4f)
    {
        out += 0.45f * x.amp2 * sine(x.phase, 185.0) + 0.55f * x.amp * bright(hiss, snareLp1, snareLp2, midA);
        x.amp *= x.decay; x.amp2 *= x.decay2;
    }
    if (Voice& x = v[Rim]; x.amp > 1e-4f)
    {
        out += 0.5f * x.amp * (0.7f * sine(x.phase, 1700.0) + 0.3f * sine(x.phase2, 480.0));
        x.amp *= x.decay;
    }
    if (Voice& x = v[ClosedHat]; x.amp > 1e-4f) { out += 0.35f * x.amp * hat; x.amp *= x.decay; }
    if (Voice& x = v[OpenHat]; x.amp > 1e-4f) { out += 0.3f * x.amp * hat; x.amp *= x.decay; }
    if (Voice& x = v[Ride]; x.amp > 1e-4f || x.amp2 > 1e-4f)
    {
        out += 0.12f * x.amp * bright(hiss, rideLp1, rideLp2, midA) + 0.08f * x.amp2 * sine(x.phase, 3150.0);
        x.amp *= x.decay; x.amp2 *= x.decay2;
    }
    if (Voice& x = v[Cowbell]; x.amp > 1e-4f)
    {
        out += 0.12f * x.amp * (square(x.phase, 562.0) + square(x.phase2, 845.0));
        x.amp *= x.decay;
    }
    if (Voice& x = v[Clave]; x.amp > 1e-4f) { out += 0.5f * x.amp * sine(x.phase, 2500.0); x.amp *= x.decay; }
    if (Voice& x = v[LowTom]; x.amp > 1e-4f)
    {
        out += 0.6f * x.amp * sine(x.phase, 95.0 + 30.0 * x.amp2);
        x.amp *= x.decay; x.amp2 *= x.decay2;
    }
    if (Voice& x = v[HighTom]; x.amp > 1e-4f)
    {
        out += 0.55f * x.amp * sine(x.phase, 160.0 + 40.0 * x.amp2);
        x.amp *= x.decay; x.amp2 *= x.decay2;
    }
    if (Voice& x = v[Shaker]; x.amp > 1e-4f)
    {
        out += 0.2f * x.amp * bright(hiss, shakeLp1, shakeLp2, hiA);
        x.amp *= x.decay;
    }
    return out;
}

} // namespace pedal
