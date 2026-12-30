// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include "Drums.h"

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
    float style = 0.0f;   // 0, the click; else a drum machine style (Drums.h), which sets the beats itself
};

// the beats in the metronome's bar: its own, or its drum style's
int beatsInBar(const MetronomeSettings&);

struct LooperSettings
{
    float level = 0.0f;       // dB: the loop against the guitar
    float countIn = 0.0f;     // bars of clicks before it records: 0, none, to 4
    float bars = 0.0f;        // the loop's length: 0, free (DELAY ends it), or 1 to 16 bars
    bool clickAlways = false; // the click through the loop too, not only to count in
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
// the pedal plays - or, with a style, the drum machine playing it. Started, it plays at once;
// sync() puts the next beat, as the first of the bar, now, for a tap. Like the click, the drums
// are heard and never recorded by the looper.
//
class Metronome
{
public:
    void prepare(double fs);
    void process(float* out, int n, const MetronomeSettings&);   // audio thread: adds to out

    void sync() { syncNow = true; }                 // any thread

    // audio thread, before process(): samples to the next first beat of a bar; -1, stopped
    long long toDownbeat() const;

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
    double period = 24000.0;   // samples a beat, as last played
    int beats = 4;             // in the bar, as last played

    // the drums: the beat being played, and its steps
    DrumKit kit;
    int style = 0, beatPlaying = 0, stepInBeat = 1 << 20;
    long long bar = -1;        // bars since it started, the one playing
    double untilStep = 0.0;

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
// To be in time, if it is wanted, the first recording can be counted in - a bar or more of
// clicks, at the metronome's tempo and beats, recording from the downbeat after them - and it
// can be of so many bars, when it stops recording by itself, to the sample, and plays round. A
// press while it counts in calls it off; a press while a loop of so many bars records has it
// overdub, not play, when it gets to the end. The click can carry on through the loop, in time
// with it. It is heard, never recorded.
//
class Looper
{
public:
    enum State { Empty, Recording, Playing, Overdubbing, Stopped, CountingIn };
    static constexpr double longest = 120.0;   // seconds

    void prepare(double fs);   // sets the memory aside: not on the audio thread

    // audio thread: records x, and adds the loop, and the click, to it; the tempo and the beats
    // in a bar are the metronome's; toDownbeat, from Metronome::toDownbeat(): playing, a count in
    // starts at its next bar, and the looper leaves the clicks to it
    void process(float* x, int n, const LooperSettings&, const MetronomeSettings&, long long toDownbeat = -1);

    // any thread
    void press() { request = Press; }
    void stopOrPlay() { request = StopPlay; }
    void clear() { request = Clear; }

    State state() const { return (State) stateNow.load(); }
    double seconds() const { return (double) lengthNow.load() / fs; }   // its length; while recording, so far
    double through() const;     // where it is, 0 to 1; recording so many bars, how far to the end
    int beatsLeft() const { return beatsLeftNow.load(); }   // counting in, the beats to go
    int bar() const { return barNow.load(); }               // the bar it is in, from 1
    int bars() const { return barsNow.load(); }             // the bars it is to be; 0, free
    bool thenDubs() const { return thenDubNow.load(); }     // recording so many bars, it overdubs after
    bool clicked() const { return clickedNow.load(); }      // it clicked in the last tenth of a second

private:
    enum Request { None, Press, StopPlay, Clear };
    void begin(const LooperSettings&, const MetronomeSettings&, long long toDownbeat);   // counting in, or recording
    void finish();                // the recording ended: its length set, its ends faded
    void clickIf(long long at);   // a click, if a beat falls on this sample of the count or the loop
    float click();                // the click, sample by sample

    double fs = 48000.0;
    std::vector<float> loop;
    int length = 0, at = 0;
    State current = Empty;
    float playGain = 0.0f, dubGain = 0.0f, step = 0.0f, level = 1.0f;

    double beatLength = 24000.0;  // samples: set as each loop begins, and kept with it
    int beatsInBar = 4, target = 0, barCount = 0;
    long long counted = 0, countLength = 0;
    bool clickThrough = false, thenDub = false;
    float clickLevel = 0.0f, clickAmp = 0.0f, clickDecay = 0.0f;
    double clickPhase = 0.0, clickStep = 0.0;
    long long sinceClick = 1 << 30;

    std::atomic<int> request { None }, stateNow { Empty }, lengthNow { 0 }, atNow { 0 }, targetNow { 0 };
    std::atomic<int> beatsLeftNow { 0 }, barNow { 1 }, barsNow { 0 };
    std::atomic<bool> thenDubNow { false }, clickedNow { false };
};

} // namespace pedal
