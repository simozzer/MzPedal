// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include "Effects.h"

#include <atomic>
#include <mutex>
#include <vector>

namespace pedal
{

//
// Everything the pedal is set to: each effect's own settings, and the pedal's.
//
struct Settings
{
    DriveSettings drive;
    ModSettings mod;
    DelaySettings delay;
    ReverbSettings reverb;

    float level = 0.0f;   // the output, dB
    bool bypass = false;
};

//
// A guitar multi-effect: one guitar in, mono, through a drive, a modulation, a delay and a
// reverb, each on or off on its own, then a level.
//
// The bypass is a soft one: the effects fade out over 5 ms and the guitar comes straight
// through, so it never clicks. (On the pedal, the relay's true bypass is around all of it.)
//
// The audio thread calls process(); anything else - the footswitches, the knobs, a terminal -
// may call the rest, from any thread, at any time.
//
class Pedal
{
public:
    void prepare(double sampleRate, int maxBlock);

    // audio thread: n samples of the guitar to n of the pedal's output; in may be out
    void process(const float* in, float* out, int n);

    // any thread
    void setSettings(const Settings&);
    Settings settings() const;
    unsigned revision() const { return changes.load(); }   // goes up with every change

    // the delay the effects make, in samples: none
    static constexpr int latency() { return 0; }

private:
    void run(float* x, int n, const Settings&);

    Drive drive;
    Modulation mod;
    Delay delay;
    Reverb reverb;
    dsp::Glide level;

    double fs = 48000.0;
    int maxBlock = 512;
    std::vector<float> wet;

    // the settings, handed to the audio thread
    mutable std::mutex settingsLock;
    Settings wanted, current;
    std::atomic<bool> fresh { true };
    std::atomic<unsigned> changes { 0 };

    float through = 1.0f, throughStep = 0.0f;   // how much of the effects is heard; the bypass fades it
};

} // namespace pedal
