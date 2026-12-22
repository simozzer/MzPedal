// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include <array>
#include <atomic>
#include <vector>

namespace pedal
{

//
// What the pedal does besides the effects, to practise with: a tuner, a metronome and a looper.
//

struct MetronomeSettings
{
    bool on = false;      // never saved: the pedal always starts without it
    float bpm = 100.0f;
    float beats = 4.0f;   // in a bar, the first accented; 1 for no accent
    float level = -12.0f; // dB
};

struct LooperSettings
{
    float level = 0.0f;   // dB: the loop against the guitar
};

//
// THE TUNER. The audio thread hands it the guitar, filtered and taken down to about 12 kHz;
// anything else asks it, whenever it likes, what note that was. It finds the period with YIN
// (de Cheveigne and Kawahara, 2002): the lag at which the guitar best matches itself, over the
// last tenth of a second or so, from 60 Hz (a drop-tuned low string) to 1 kHz.
//
class Tuner
{
public:
    struct Pitch
    {
        bool found = false;
        float hz = 0.0f;
    };

    void prepare(double fs);

    // audio thread
    void feed(const float* x, int n);

    // any one thread other than the audio thread
    Pitch listen();

private:
    static constexpr int ringSize = 4096;
    static constexpr double lowest = 60.0, highest = 1000.0;

    int factor = 4, countdown = 0;
    double rate = 12000.0;
    float lpA = 0.0f, lp[3] {};
    std::array<std::atomic<float>, ringSize> ring {};
    std::atomic<unsigned> written { 0 };

    std::vector<float> x, d;   // listen()'s
};

//
// THE METRONOME: a click on every beat, a higher one on the first of the bar, added to what
// the pedal plays. Started, it clicks at once; sync() puts the next click now, for a tap.
//
class Metronome
{
public:
    void prepare(double fs);
    void process(float* out, int n, const MetronomeSettings&);   // audio thread: adds to out

    void sync() { syncNow = true; }                 // any thread

    int beat() const { return beatNow.load(); }     // the bar's beat last clicked, from 0
    bool lit() const { return litNow.load(); }      // a click sounded in the last tenth of a second

private:
    double fs = 48000.0;
    bool was = false;
    double untilNext = 0.0;   // samples to the next click
    int nextBeat = 0;
    long long since = 1 << 30;   // samples since the last click
    double phase = 0.0, step = 0.0;
    float amp = 0.0f, decay = 0.0f;

    std::atomic<bool> syncNow { false }, litNow { false };
    std::atomic<int> beatNow { 0 };
};

//
// THE LOOPER: a loop of what the pedal plays, held in memory only - two minutes of it, set aside
// when the pedal starts (the program locks itself in memory, so none of it is ever swapped out
// to the SD card), and gone when the pedal stops.
//
// One footswitch's worth: press to record, again to play it round, again to overdub, again to
// play; stopOrPlay() stops it and starts it again from the top; clear() empties it. It records
// what the pedal plays, effects and all, so the loop keeps its sound whatever is changed after.
// Each change happens at the top of the next block; each fades over 5 ms, so none clicks.
//
class Looper
{
public:
    enum State { Empty, Recording, Playing, Overdubbing, Stopped };
    static constexpr double longest = 120.0;   // seconds

    void prepare(double fs);   // sets the memory aside: not on the audio thread

    // audio thread: records x, and adds the loop to it
    void process(float* x, int n, const LooperSettings&);

    // any thread
    void press() { request = Press; }
    void stopOrPlay() { request = StopPlay; }
    void clear() { request = Clear; }

    State state() const { return (State) stateNow.load(); }
    double seconds() const { return (double) lengthNow.load() / fs; }   // its length; while recording, so far
    double through() const;                                              // where it is, 0 to 1

private:
    enum Request { None, Press, StopPlay, Clear };
    void finish();   // the recording ended: its length set, its ends faded

    double fs = 48000.0;
    std::vector<float> loop;
    int length = 0, at = 0;
    State current = Empty;
    float playGain = 0.0f, dubGain = 0.0f, step = 0.0f, level = 1.0f;

    std::atomic<int> request { None }, stateNow { Empty }, lengthNow { 0 }, atNow { 0 };
};

} // namespace pedal
