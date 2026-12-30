// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include "Effects.h"
#include "Practice.h"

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
    GateSettings gate;
    CompSettings comp;
    OctaveSettings octave;
    WahSettings wah;
    DriveSettings drive;
    CrushSettings crush;
    ModSettings mod;
    DelaySettings delay;
    ReverbSettings reverb;
    MetronomeSettings metro;
    LooperSettings loop;

    float level = 0.0f;   // the output, dB
    bool bypass = false;

    // The chain: one (false), switching an effect on switches the other effects off - the
    // gate and the compressor apart, which stay as they are - so a beginner gets one at a time;
    // full (true), every effect on or off on its own. Only the commands heed it (Commands.h):
    // the pedal plays whatever is on.
    bool fullChain = false;
};

//
// A guitar multi-effect: one guitar in, mono, through a noise gate, a compressor, an octave, an auto-wah, a
// drive, a bit crusher, a modulation, a delay and a reverb, each on or off on its own, then a
// level. Besides them, a tuner, a metronome and a looper (Practice.h).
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

    // what the gate hears, dB of full scale, and whether it is open: for the screen
    float inputLevel() const { return heard.load(); }
    bool gateOpen() const { return gateIsOpen.load(); }

    // the tuner: while tuning the pedal is silent. pitch() from any one thread, not the audio's.
    void setTuning(bool on) { tuning = on; }
    bool isTuning() const { return tuning.load(); }
    Tuner::Pitch pitch() { return tuner.listen(); }

    // the metronome: the next click now, for a tap; the beat it is on, and whether it just clicked
    void syncBeat() { metronome.sync(); }
    int beat() const { return metronome.beat(); }
    bool clicked() const { return metronome.lit(); }

    // the looper: the footswitch, stop or play, clear; and how it is
    void loopPress() { looper.press(); }
    void loopStopOrPlay() { looper.stopOrPlay(); }
    void loopClear() { looper.clear(); }
    const Looper& loop() const { return looper; }

    // the delay the effects make, in samples: none
    static constexpr int latency() { return 0; }

private:
    void run(float* x, int n, const Settings&);

    Gate gate;
    Comp comp;
    Octave octave;
    Wah wah;
    Drive drive;
    Crush crush;
    Modulation mod;
    Delay delay;
    Reverb reverb;
    dsp::Glide level;
    Tuner tuner;
    Metronome metronome;
    Looper looper;
    std::atomic<bool> tuning { false };
    float heardAll = 1.0f;   // 0 while tuning, faded

    double fs = 48000.0;
    int maxBlock = 512;
    std::vector<float> wet;

    // the settings, handed to the audio thread
    mutable std::mutex settingsLock;
    Settings wanted, current;
    std::atomic<bool> fresh { true };
    std::atomic<unsigned> changes { 0 };
    std::atomic<float> heard { -100.0f };
    std::atomic<bool> gateIsOpen { true };

    float through = 1.0f, throughStep = 0.0f;   // how much of the effects is heard; the bypass fades it
};

} // namespace pedal
