// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include <array>
#include <atomic>
#include <vector>

namespace pedal
{

//
// What the pedal does besides the effects, to practise with: a tuner and a metronome.
//

struct MetronomeSettings
{
    bool on = false;      // never saved: the pedal always starts without it
    float bpm = 100.0f;
    float beats = 4.0f;   // in a bar, the first accented; 1 for no accent
    float level = -12.0f; // dB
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

} // namespace pedal
