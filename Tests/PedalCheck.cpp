// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// The pedal's checks, and its benchmark. No JUCE, no sound card: each effect, the bypass and
// the commands, run on made-up guitar.
//
//     PedalCheck            the checks
//     PedalCheck --bench    and how much of one core the pedal takes - run it on the Pi
//

#include "Panel/Panel.h"
#include "Pedal/Commands.h"
#include "Pedal/Pedal.h"
#include "Pedal/Store.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace pedal;

namespace
{
    int failures = 0;
    constexpr double fs = 48000.0;
    constexpr double pi = 3.14159265358979323846;

    void check(bool ok, const char* what, const std::string& detail = {})
    {
        std::printf("%s  %-62s %s\n", ok ? "ok  " : "FAIL", what, detail.c_str());
        if (! ok) ++failures;
    }

    template <class... A> std::string fmt(const char* f, A... a)
    {
        char s[200];
        std::snprintf(s, sizeof s, f, a...);
        return s;
    }

    //
    // Made-up guitar: picked notes over a little hiss. Each is a click from the pick, a few
    // milliseconds of noise, and twenty harmonics dying away - the higher, the faster, as a
    // string's do. A new pick on a string stops what it was playing.
    //
    struct Pluck { double at; double hz; float level; };

    std::vector<float> guitar(const std::vector<Pluck>& plucks, double seconds, unsigned seed = 1)
    {
        std::vector<float> x((size_t) (seconds * fs), 0.0f);
        std::mt19937 rng(seed);
        std::normal_distribution<float> hiss(0.0f, 0.0003f);   // about -70 dBFS
        std::uniform_real_distribution<float> click(-1.0f, 1.0f);
        for (auto& v : x) v = hiss(rng);

        for (size_t p = 0; p < plucks.size(); ++p)
        {
            const auto& k = plucks[p];
            const size_t from = (size_t) (k.at * fs);
            const size_t to = p + 1 < plucks.size() ? (size_t) (plucks[p + 1].at * fs) : x.size();
            for (size_t i = from; i < to && i < x.size(); ++i)
            {
                const double t = (double) (i - from) / fs;
                const double attack = std::min(1.0, t / 0.001);
                double v = 0.0;
                for (int h = 1; h <= 20; ++h)
                    v += std::sin(2.0 * pi * k.hz * h * t) / h * std::exp(-t * (1.5 + k.hz * h / 150.0));
                if (t < 0.004) v += 0.3 * click(rng) * (1.0 - t / 0.004);   // the pick
                x[i] += (float) (k.level * attack * v);
            }
        }
        return x;
    }

    std::vector<float> sine(double hz, float level, double seconds)
    {
        std::vector<float> x((size_t) (seconds * fs));
        for (size_t i = 0; i < x.size(); ++i) x[i] = level * (float) std::sin(2.0 * pi * hz * (double) i / fs);
        return x;
    }

    std::vector<float> noise(float level, double seconds, unsigned seed = 3)
    {
        std::vector<float> x((size_t) (seconds * fs));
        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> u(-level, level);
        for (auto& v : x) v = u(rng);
        return x;
    }

    // runs a pedal over x in blocks, calling each(block start sample) first
    template <class F>
    std::vector<float> play(Pedal& p, const std::vector<float>& x, int block, F&& each)
    {
        std::vector<float> out(x.size());
        for (size_t at = 0; at < x.size(); at += (size_t) block)
        {
            const int n = (int) std::min<size_t>((size_t) block, x.size() - at);
            each((long long) at);
            p.process(x.data() + at, out.data() + at, n);
        }
        return out;
    }

    std::vector<float> play(Pedal& p, const std::vector<float>& x) { return play(p, x, 64, [] (long long) {}); }

    // every effect off: the pedal a wire, until a test turns one on
    Settings allOff()
    {
        Settings s;
        s.drive.on = s.mod.on = s.delay.on = s.reverb.on = false;
        s.gate.on = s.comp.on = false;
        return s;
    }

    void start(Pedal& p, const Settings& s)
    {
        p.setSettings(s);
        p.prepare(fs, 64);
    }

    float peak(const std::vector<float>& x, size_t from = 0, size_t to = (size_t) -1)
    {
        float m = 0.0f;
        for (size_t i = from; i < std::min(to, x.size()); ++i) m = std::max(m, std::fabs(x[i]));
        return m;
    }

    bool finite(const std::vector<float>& x)
    {
        return std::all_of(x.begin(), x.end(), [] (float v) { return std::isfinite(v); });
    }

    float largestStep(const std::vector<float>& x)
    {
        float m = 0.0f;
        for (size_t i = 1; i < x.size(); ++i) m = std::max(m, std::fabs(x[i] - x[i - 1]));
        return m;
    }

    // how much of x, from `from` on, is not the sine at hz: its harmonics and anything else,
    // as a fraction of the sine
    double distortion(const std::vector<float>& x, double hz, size_t from)
    {
        double s = 0, c = 0, n = 0;
        for (size_t i = from; i < x.size(); ++i)
        {
            const double w = 2.0 * pi * hz * (double) i / fs;
            s += x[i] * std::sin(w);
            c += x[i] * std::cos(w);
            ++n;
        }
        s *= 2.0 / n;
        c *= 2.0 / n;
        double rest = 0, mean = 0;
        for (size_t i = from; i < x.size(); ++i) mean += x[i];
        mean /= n;
        for (size_t i = from; i < x.size(); ++i)
        {
            const double w = 2.0 * pi * hz * (double) i / fs;
            const double r = x[i] - mean - s * std::sin(w) - c * std::cos(w);
            rest += r * r;
        }
        return std::sqrt(rest / n) / std::sqrt((s * s + c * c) / 2.0);
    }

    std::vector<float> impulse(double at, double seconds)
    {
        std::vector<float> x((size_t) (seconds * fs), 0.0f);
        x[(size_t) (at * fs)] = 1.0f;
        return x;
    }

    size_t loudestIn(const std::vector<float>& x, double from, double to)
    {
        size_t best = (size_t) (from * fs);
        for (size_t i = best; i < (size_t) (to * fs) && i < x.size(); ++i)
            if (std::fabs(x[i]) > std::fabs(x[best])) best = i;
        return best;
    }
}

//============================================================================== the pedal

static void bypass()
{
    std::printf("\nTHE PEDAL, OFF AND ON\n");

    const auto x = guitar({ { 0.1, 110.0, 0.5f }, { 0.6, 147.0, 0.5f } }, 1.2);

    {
        Pedal p;
        start(p, allOff());
        const auto out = play(p, x);
        float apart = 0;
        for (size_t i = 0; i < x.size(); ++i) apart = std::max(apart, std::fabs(out[i] - x[i]));
        check(apart == 0.0f, "every effect off, the guitar comes through untouched", fmt("%.2g apart", apart));
    }

    Pedal p;
    Settings s;   // the defaults: the gate, the compressor and the reverb on
    s.drive.on = true;
    s.drive.gain = 0.9f;
    s.bypass = true;
    start(p, s);
    const auto through = play(p, x);
    float apart = 0;
    for (size_t i = 0; i < x.size(); ++i) apart = std::max(apart, std::fabs(through[i] - x[i]));
    check(apart == 0.0f, "bypassed, the guitar comes through untouched", fmt("%.2g apart", apart));

    s.bypass = false;
    p.setSettings(s);
    const auto on = play(p, x);
    float moved = 0;
    for (size_t i = 0; i < x.size(); ++i) moved = std::max(moved, std::fabs(on[i] - x[i]));
    check(moved > 0.05f, "switched in, it is changed", fmt("%.3f apart", moved));
    check(finite(on) && largestStep(on) < 1.0f, "and comes in without a click", fmt("largest step %.3f", largestStep(on)));

    // each effect switched on and off while the guitar plays: no click
    for (int e = 0; e < 4; ++e)
    {
        Pedal q;
        Settings t = allOff();
        start(q, t);
        const auto tone = sine(220.0, 0.3f, 1.0);
        const auto out = play(q, tone, 64, [&] (long long at)
        {
            const bool on = at >= (long long) (0.3 * fs) && at < (long long) (0.7 * fs);
            bool* sw[] = { &t.drive.on, &t.mod.on, &t.delay.on, &t.reverb.on };
            if (*sw[e] != on) { *sw[e] = on; q.setSettings(t); }
        });
        const char* names[] = { "the drive", "the modulation", "the delay", "the reverb" };
        const float step = largestStep(out);
        check(finite(out) && step < 0.08f, fmt("%s switched in and out mid-note, without a click", names[e]).c_str(),
              fmt("largest step %.3f", step));
    }
}

//============================================================================== drive

static void drive()
{
    std::printf("\nDRIVE\n");

    const auto tone = sine(220.0, 0.3f, 1.0);
    const size_t settled = (size_t) (0.5 * fs);
    const char* names[] = { "overdrive", "distortion", "fuzz" };

    for (int t = 0; t < 3; ++t)
    {
        auto run = [&] (float gain)
        {
            Pedal p;
            Settings s = allOff();
            s.drive.on = true;
            s.drive.type = (DriveType) t;
            s.drive.gain = gain;
            s.drive.tone = 1.0f;
            start(p, s);
            return play(p, tone);
        };
        const auto low = run(0.0f), high = run(1.0f);
        const double dLow = distortion(low, 220.0, settled), dHigh = distortion(high, 220.0, settled);
        check(dHigh > dLow && dHigh > 0.2, fmt("the %s distorts more as its gain goes up", names[t]).c_str(),
              fmt("%.0f%% to %.0f%%", dLow * 100, dHigh * 100));
        double mean = 0;
        for (size_t i = settled; i < high.size(); ++i) mean += high[i];
        mean /= (double) (high.size() - settled);
        check(finite(high) && peak(high) < 1.0f && std::fabs(mean) < 0.002,
              fmt("and turned right up stays under full scale, with no DC").c_str(),
              fmt("peak %.2f, DC %.4f", peak(high), mean));
    }

    // a high note turned right up: what the clip folds back below it - aliases - stays far
    // under the note
    {
        Pedal p;
        Settings s = allOff();
        s.drive.on = true;
        s.drive.type = DriveType::Distortion;
        s.drive.gain = 1.0f;
        s.drive.tone = 1.0f;
        start(p, s);
        const double hz = 1975.5;   // the top B on a 22-fret guitar's first string
        const auto out = play(p, sine(hz, 0.3f, 1.0));
        // the energy between 60 Hz and the note, where a clean clip makes nothing - only
        // aliases - against the note's own
        const size_t n = 16384, from = out.size() - n;
        auto bin = [&] (int k)
        {
            double re = 0, im = 0;
            for (size_t i = 0; i < n; ++i)
            {
                const double w = 2.0 * pi * k * (double) i / (double) n;
                const double win = 0.5 - 0.5 * std::cos(2.0 * pi * (double) i / (double) n);
                re += out[from + i] * win * std::cos(w);
                im += out[from + i] * win * std::sin(w);
            }
            return re * re + im * im;
        };
        const double perBin = fs / (double) n;
        double below = 0, note = 0;
        for (int k = (int) (60.0 / perBin); k < (int) (0.9 * hz / perBin); ++k) below += bin(k);
        for (int k = (int) (hz / perBin) - 3; k <= (int) (hz / perBin) + 3; ++k) note += bin(k);
        const double db = 10.0 * std::log10(below / note + 1e-30);
        check(db < -30.0, "a high note driven hard folds back little below it", fmt("%.0f dB", db));
    }
}

//============================================================================== modulation

static void modulation()
{
    std::printf("\nMODULATION\n");

    const char* names[] = { "chorus", "flanger", "vibrato", "phaser" };
    const auto in = noise(0.3f, 3.0);
    for (int t = 0; t < 4; ++t)
    {
        Pedal p;
        Settings s = allOff();
        s.mod.on = true;
        s.mod.type = (ModType) t;
        s.mod.depth = 1.0f;
        s.mod.feedback = 1.0f;
        s.mod.rate = 3.0f;
        start(p, s);
        const auto out = play(p, in);
        float moved = 0;
        for (size_t i = 0; i < in.size(); ++i) moved = std::max(moved, std::fabs(out[i] - in[i]));
        check(finite(out) && peak(out) < 2.0f && moved > 0.05f,
              fmt("the %s, all the way up, changes the sound and stays steady", names[t]).c_str(),
              fmt("peak %.2f", peak(out)));
    }
}

//============================================================================== delay

static void delay()
{
    std::printf("\nDELAY\n");

    Settings s = allOff();
    s.delay.on = true;
    s.delay.time = 300.0f;
    s.delay.feedback = 0.5f;
    s.delay.mix = 1.0f;     // the repeats alone
    s.delay.tone = 1.0f;
    s.delay.wobble = 0.0f;

    {
        Pedal p;
        start(p, s);
        const auto out = play(p, impulse(0.1, 1.5));
        const size_t first = loudestIn(out, 0.11, 0.55), second = loudestIn(out, 0.55, 0.85);
        const double at = (double) first / fs - 0.1;
        check(std::fabs(at - 0.3) < 3.0 / fs, "a 300 ms delay repeats 300 ms later", fmt("%.2f ms", at * 1000));
        const float ratio = std::fabs(out[second]) / std::fabs(out[first]);
        check(ratio > 0.35f && ratio < 0.75f, "and again, quieter, with the feedback at half", fmt("%.2f as loud", ratio));
    }

    // turned right up, it runs away, but no further than full scale
    {
        Pedal p;
        Settings t = s;
        t.delay.feedback = 1.0f;
        start(p, t);
        auto x = noise(0.5f, 0.5);
        x.resize((size_t) (12.0 * fs), 0.0f);
        const auto out = play(p, x);
        check(finite(out) && peak(out) < 1.05f, "at full feedback it runs away, but never past full scale",
              fmt("peak %.2f, %.2f at the end", peak(out), peak(out, out.size() - (size_t) fs)));
    }

    // switched off, what it holds rings out, and nothing new goes in
    {
        Pedal p;
        Settings t = s;
        t.delay.feedback = 0.0f;
        start(p, t);
        auto x = impulse(0.1, 1.2);
        x[(size_t) (0.6 * fs)] = 1.0f;
        const auto out = play(p, x, 64, [&] (long long at)
        {
            if (at >= (long long) (0.2 * fs) && t.delay.on) { t.delay.on = false; p.setSettings(t); }
        });
        const float trail = peak(out, (size_t) (0.39 * fs), (size_t) (0.41 * fs));
        const float after = peak(out, (size_t) (0.89 * fs), (size_t) (0.91 * fs));
        check(trail > 0.5f && after < 0.001f, "switched off, its repeats ring out, and nothing new goes in",
              fmt("%.2f then %.4f", trail, after));
    }

    // turning the time while a note plays bends it, as tape does, without a click
    {
        Pedal p;
        Settings t = s;
        t.delay.feedback = 0.0f;
        start(p, t);
        const auto out = play(p, sine(440.0, 0.3f, 2.0), 64, [&] (long long at)
        {
            if (at >= (long long) fs && t.delay.time != 600.0f) { t.delay.time = 600.0f; p.setSettings(t); }
        });
        const float step = largestStep(std::vector<float>(out.begin() + (long) (0.5 * fs), out.end()));
        check(finite(out) && step < 0.1f, "turning its time mid-note glides, without a click", fmt("largest step %.3f", step));
    }
}

//============================================================================== reverb

static void reverb()
{
    std::printf("\nREVERB\n");

    // the decay: DECAY at 2 s, the tail measured from 5 dB down to 35 dB down (T30)
    {
        Pedal p;
        Settings s = allOff();
        s.reverb.on = true;
        s.reverb.mix = 1.0f;
        s.reverb.tone = 1.0f;
        s.reverb.predelay = 0.0f;
        s.reverb.decay = (float) (std::log(2.0 / 0.3) / std::log(10.0 / 0.3));
        start(p, s);
        const auto out = play(p, impulse(0.01, 5.0));

        // Schroeder's: the energy still to come, from each moment on
        std::vector<double> left(out.size() + 1, 0.0);
        for (size_t i = out.size(); i-- > 0;) left[i] = left[i + 1] + (double) out[i] * out[i];
        auto when = [&] (double db)
        {
            for (size_t i = 0; i < out.size(); ++i)
                if (10.0 * std::log10(left[i] / left[0]) < db) return (double) i / fs;
            return -1.0;
        };
        const double t60 = 2.0 * (when(-35.0) - when(-5.0));
        check(std::fabs(t60 - 2.0) < 0.5, "a 2 s reverb dies away 60 dB in 2 s", fmt("%.2f s", t60));
    }

    // the longest, fed noise: steady, and dying away when the noise stops
    {
        Pedal p;
        Settings s = allOff();
        s.reverb.on = true;
        s.reverb.decay = 1.0f;
        s.reverb.mix = 1.0f;
        start(p, s);
        auto x = noise(0.5f, 2.0);
        x.resize((size_t) (14.0 * fs), 0.0f);
        const auto out = play(p, x);
        const float loud = peak(out, 0, (size_t) (2.5 * fs)), late = peak(out, out.size() - (size_t) fs);
        check(finite(out) && loud < 2.0f && late < loud * 0.1f, "the longest reverb, fed noise, stays steady and dies away",
              fmt("peak %.2f, %.3f 12 s on", loud, late));
    }

    // switched off, it rings out, and nothing new goes in
    {
        Pedal p;
        Settings s = allOff();
        s.reverb.on = true;
        s.reverb.mix = 1.0f;
        start(p, s);
        auto x = impulse(0.1, 2.0);
        x[(size_t) (1.0 * fs)] = 1.0f;
        float before = 0;
        const auto out = play(p, x, 64, [&] (long long at)
        {
            if (at >= (long long) (0.5 * fs) && s.reverb.on) { s.reverb.on = false; p.setSettings(s); }
        });
        before = peak(out, (size_t) (0.5 * fs), (size_t) (0.6 * fs));
        // what comes after the second click is only the first's tail, still dying
        const float after = peak(out, (size_t) (1.05 * fs), (size_t) (1.15 * fs));
        check(before > 0.002f && after < before, "switched off, it rings out, and nothing new goes in",
              fmt("%.4f, then %.4f", before, after));
    }
}

//============================================================================== the octave

static void octave()
{
    std::printf("\nTHE OCTAVE\n");

    // the part of x at hz, as an amplitude
    auto at = [] (const std::vector<float>& x, double hz, size_t from)
    {
        double s = 0, c = 0, n = 0;
        for (size_t i = from; i < x.size(); ++i)
        {
            const double w = 2.0 * pi * hz * (double) i / fs;
            s += x[i] * std::sin(w);
            c += x[i] * std::cos(w);
            ++n;
        }
        return 2.0 * std::sqrt(s * s + c * c) / n;
    };
    auto rms = [] (const std::vector<float>& x, size_t from)
    {
        double e = 0;
        for (size_t i = from; i < x.size(); ++i) e += (double) x[i] * x[i];
        return std::sqrt(e / (double) (x.size() - from));
    };

    {
        Settings s = allOff();
        s.octave.shift = 0;
        s.octave.mix = 1.0f;
        Pedal p;
        start(p, s);
        const auto x = guitar({ { 0.1, 110.0, 0.5f } }, 0.6);
        const auto out = play(p, x);
        float apart = 0.0f;
        for (size_t i = 0; i < x.size(); ++i) apart = std::max(apart, std::fabs(out[i] - x[i]));
        check(apart == 0.0f, "off, the guitar comes through untouched", fmt("%.2g apart", apart));
    }

    // each octave: a note in, its pitch out, measured by the pedal's own tuner
    const char* names[4] = { "two octaves down", "one octave down", "one octave up", "two octaves up" };
    const double played[4] = { 330.0, 220.0, 220.0, 220.0 };
    for (int which = 0; which < 4; ++which)
    {
        Settings s = allOff();
        s.octave.on = true;
        s.octave.shift = which;
        s.octave.mix = 1.0f;
        Pedal p;
        start(p, s);
        const auto x = sine(played[which], 0.3f, 1.2);
        const auto out = play(p, x);
        const size_t from = (size_t) (0.6 * fs);

        Tuner t;
        t.prepare(fs);
        t.feed(out.data() + from, (int) (out.size() - from));
        const auto heard = t.listen();
        const double want = played[which] * Octave::ratio(which);
        const double cents = heard.found ? 1200.0 * std::log2(heard.hz / want) : 9999.0;
        check(heard.found && std::fabs(cents) < 15.0, names[which],
              fmt("%.0f Hz in, %.1f Hz out (%.0f wanted)", played[which], heard.found ? heard.hz : 0.0f, want));

        const double db = 20.0 * std::log10(rms(out, from) / rms(x, from));
        check(finite(out) && std::fabs(db) < 3.0, "  and about as loud", fmt("%+.1f dB", db));
        check(at(out, played[which], from) < 0.05 * 0.3, "  and the note played is gone",
              fmt("%.1f%% of it left", 100.0 * at(out, played[which], from) / 0.3));
    }

    // a plucked string, as a guitar's is - dying away, full of harmonics - an octave down
    {
        Settings s = allOff();
        s.octave.on = true;
        s.octave.shift = 1;
        s.octave.mix = 1.0f;
        Pedal p;
        start(p, s);
        const auto x = guitar({ { 0.05, 146.8, 0.5f } }, 1.0);
        const auto out = play(p, x);
        Tuner t;
        t.prepare(fs);
        const size_t from = (size_t) (0.3 * fs);
        t.feed(out.data() + from, (int) (0.5 * fs));
        const auto heard = t.listen();
        const double cents = heard.found ? 1200.0 * std::log2(heard.hz / 73.4) : 9999.0;
        check(heard.found && std::fabs(cents) < 15.0, "a plucked D string, an octave down",
              fmt("%.1f Hz out (73.4 wanted)", heard.found ? heard.hz : 0.0f));
    }

    // two octaves up costs the most - its head jumps most often - and off, it costs next to nothing
    {
        const auto x = guitar({ { 0.0, 110.0, 0.5f }, { 0.5, 196.0, 0.5f } }, 1.0);
        auto cost = [&x] (bool on)
        {
            Octave o;
            OctaveSettings s;
            s.on = on;
            s.shift = 3;
            o.prepare(fs, s);
            std::vector<float> b(128);
            const auto t0 = std::chrono::steady_clock::now();
            for (int k = 0; k < 10; ++k)
                for (size_t at = 0; at + 128 <= x.size(); at += 128)
                {
                    std::copy(x.begin() + (long) at, x.begin() + (long) at + 128, b.begin());
                    o.process(b.data(), 128, s);
                }
            return 100.0 * std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 10.0;
        };
        const double on = cost(true), off = cost(false);
        check(on < 10.0 && off < 1.0, "two octaves up, a few % of one core; off, next to none",
              fmt("%.2f%% on, %.2f%% off, here", on, off));
    }

    // half and half: the guitar and the octave under it
    {
        Settings s = allOff();
        s.octave.on = true;
        s.octave.shift = 1;
        s.octave.mix = 0.5f;
        Pedal p;
        start(p, s);
        const auto x = sine(220.0, 0.3f, 1.2);
        const auto out = play(p, x);
        const size_t from = (size_t) (0.6 * fs);
        const double guitar = at(out, 220.0, from) / 0.3, under = at(out, 110.0, from) / 0.3;
        check(guitar > 0.4 && guitar < 0.6 && under > 0.25, "mixed half and half: the guitar and the octave both",
              fmt("guitar %.2f, octave %.2f", guitar, under));
    }

    // on, another octave, and off, mid-note: no clicks
    {
        Settings s = allOff();
        s.octave.shift = 1;
        s.octave.mix = 1.0f;
        Pedal p;
        start(p, s);
        const auto x = sine(196.0, 0.5f, 1.6);
        const auto out = play(p, x, 64, [&] (long long at)
        {
            if (at == (long long) (0.3 * fs) / 64 * 64) { s.octave.on = true; p.setSettings(s); }
            if (at == (long long) (0.7 * fs) / 64 * 64) { s.octave.shift = 2; p.setSettings(s); }
            if (at == (long long) (1.1 * fs) / 64 * 64) { s.octave.shift = 0; p.setSettings(s); }
            if (at == (long long) (1.4 * fs) / 64 * 64) { s.octave.on = false; p.setSettings(s); }
        });
        check(finite(out) && largestStep(out) < 0.08f, "on, another octave, then off, mid-note: no click",
              fmt("largest step %.3f (the note's own %.3f)", largestStep(out), largestStep(x)));
    }

    // chords: two notes in, both an octave down
    {
        Settings s = allOff();
        s.octave.on = true;
        s.octave.shift = 1;
        s.octave.mix = 1.0f;
        Pedal p;
        start(p, s);
        auto x = sine(220.0, 0.2f, 1.2);
        const auto y = sine(330.0, 0.2f, 1.2);
        for (size_t i = 0; i < x.size(); ++i) x[i] += y[i];
        const auto out = play(p, x);
        const size_t from = (size_t) (0.6 * fs);
        const double a = at(out, 110.0, from) / 0.2, b = at(out, 165.0, from) / 0.2;
        check(a > 0.4 && b > 0.4, "a chord: each note an octave down", fmt("%.2f and %.2f of each", a, b));
    }

    {
        Pedal p;
        Commands c(p);
        check(c.run("octave-shift -2") == "octave-shift -2" && c.run("octave-shift +1") == "octave-shift +1"
              && c.run("octave-shift 0").rfind("octave-shift: ", 0) == 0,
              "the commands: octave-shift -2 to +2, and not 0");
    }
}

//============================================================================== the auto-wah, the crusher, the shimmer

namespace
{
    // how bright a stretch is: its slope's energy against its own - more highs, more slope
    double brightness(const std::vector<float>& x, size_t from, size_t to)
    {
        double e = 1e-20, d = 0.0;
        for (size_t i = from + 1; i < std::min(to, x.size()); ++i)
        {
            e += (double) x[i] * x[i];
            d += (double) (x[i] - x[i - 1]) * (x[i] - x[i - 1]);
        }
        return d / e;
    }

    double amplitudeAt(const std::vector<float>& x, double hz, size_t from, size_t to)
    {
        double s = 0, c = 0, n = 0;
        for (size_t i = from; i < std::min(to, x.size()); ++i)
        {
            const double w = 2.0 * pi * hz * (double) i / fs;
            s += x[i] * std::sin(w);
            c += x[i] * std::cos(w);
            ++n;
        }
        return 2.0 * std::sqrt(s * s + c * c) / n;
    }

    double rmsOf(const std::vector<float>& x, size_t from, size_t to)
    {
        double e = 0.0;
        size_t n = 0;
        for (size_t i = from; i < std::min(to, x.size()); ++i, ++n) e += (double) x[i] * x[i];
        return std::sqrt(e / (double) std::max<size_t>(n, 1));
    }
}

static void wahCrushShimmer()
{
    std::printf("\nTHE AUTO-WAH\n");
    const size_t ms = (size_t) (fs / 1000.0);
    {
        Settings s = allOff();
        s.wah.res = 1.0f;
        Pedal p;
        start(p, s);
        const auto x = guitar({ { 0.1, 110.0, 0.5f } }, 0.5);
        const auto out = play(p, x);
        float apart = 0.0f;
        for (size_t i = 0; i < x.size(); ++i) apart = std::max(apart, std::fabs(out[i] - x[i]));
        check(apart == 0.0f, "off, the guitar comes through untouched", fmt("%.2g apart", apart));
    }
    {
        Settings s = allOff();
        s.wah.on = true;
        Pedal p;
        start(p, s);
        const auto x = guitar({ { 0.1, 110.0, 0.6f } }, 2.0);
        const auto out = play(p, x);
        // brighter than the guitar as the string is struck, darker as it dies: it says "wow"
        const size_t a0 = 105 * ms, a1 = 160 * ms, t0 = 1500 * ms, t1 = 1900 * ms;
        const double attack = brightness(out, a0, a1) / brightness(x, a0, a1);
        const double tail = brightness(out, t0, t1) / brightness(x, t0, t1);
        check(attack > 2.0 * tail, "open as the string is struck, closing as it dies",
              fmt("%.2f as bright as the guitar at first, %.2f at the end", attack, tail));
        const double db = 20.0 * std::log10(rmsOf(out, a0, t1) / rmsOf(x, a0, t1));
        check(finite(out) && std::fabs(db) < 6.0, "about as loud as the guitar", fmt("%+.1f dB", db));
    }
    {
        auto opened = [] (float sens)
        {
            Settings s = allOff();
            s.wah.on = true;
            s.wah.sens = sens;
            Pedal p;
            start(p, s);
            const auto x = guitar({ { 0.1, 147.0, 0.15f } }, 0.6);
            const auto out = play(p, x);
            return brightness(out, (size_t) (0.12 * fs), (size_t) (0.3 * fs));
        };
        const double low = opened(0.1f), high = opened(0.9f);
        check(high > 1.5 * low, "more SENS, a soft note opens it further", fmt("%.3f against %.3f", high, low));
    }
    {
        Settings s = allOff();
        s.wah.on = true;
        s.wah.sens = s.wah.range = s.wah.res = 1.0f;
        Pedal p;
        start(p, s);
        auto x = guitar({ { 0.05, 82.4, 1.0f }, { 0.4, 330.0, 1.0f } }, 1.0);
        for (auto& v : x) v = std::clamp(v * 2.0f, -1.0f, 1.0f);
        const auto out = play(p, x);
        check(finite(out) && peak(out) < 4.0f, "all the way up, hit hard: it rings, but holds", fmt("peak %.2f", peak(out)));
    }
    {
        Settings s = allOff();
        Pedal p;
        start(p, s);
        const auto x = sine(196.0, 0.5f, 1.0);
        const auto out = play(p, x, 64, [&] (long long at)
        {
            if (at == (long long) (0.3 * fs) / 64 * 64) { s.wah.on = true; p.setSettings(s); }
            if (at == (long long) (0.7 * fs) / 64 * 64) { s.wah.on = false; p.setSettings(s); }
        });
        check(finite(out) && largestStep(out) < 0.08f, "on and off mid-note: no click", fmt("largest step %.3f", largestStep(out)));
    }

    std::printf("\nTHE BIT CRUSHER\n");
    {
        Settings s = allOff();
        s.crush.bits = 2.0f;
        Pedal p;
        start(p, s);
        const auto x = guitar({ { 0.1, 110.0, 0.5f } }, 0.5);
        const auto out = play(p, x);
        float apart = 0.0f;
        for (size_t i = 0; i < x.size(); ++i) apart = std::max(apart, std::fabs(out[i] - x[i]));
        check(apart == 0.0f, "off, the guitar comes through untouched", fmt("%.2g apart", apart));
    }
    auto crushed = [] (float bits, float rate, float mix, const std::vector<float>& x)
    {
        Settings s = allOff();
        s.crush.on = true;
        s.crush.bits = bits;
        s.crush.rate = rate;
        s.crush.mix = mix;
        Pedal p;
        start(p, s);
        return play(p, x);
    };
    {
        const auto x = sine(220.0, 0.6f, 0.5);
        const auto out = crushed(4, 48, 1.0f, x);
        bool onSteps = true;
        for (size_t i = (size_t) (0.1 * fs); i < out.size(); ++i)
            onSteps = onSteps && std::fabs(out[i] * 8.0f - std::round(out[i] * 8.0f)) < 1e-4f;
        check(onSteps, "4 bits: every sample on one of its steps, an eighth apart");
    }
    {
        const auto out = crushed(16, 6, 1.0f, sine(220.0, 0.6f, 0.6));
        int changes = 0;
        for (size_t i = (size_t) (0.2 * fs) + 1; i < (size_t) (0.5 * fs); ++i) changes += out[i] != out[i - 1];
        check(std::abs(changes - 1800) < 20, "6 kHz: a new sample 6000 times a second", fmt("%d in 0.3 s", changes));
    }
    {
        const auto x = guitar({ { 0.1, 110.0, 0.5f } }, 0.5);
        const auto out = crushed(16, 48, 1.0f, x);
        float apart = 0.0f;
        for (size_t i = (size_t) (0.1 * fs); i < x.size(); ++i) apart = std::max(apart, std::fabs(out[i] - x[i]));
        check(apart <= 1.0f / 32768.0f, "16 bits at 48 kHz: as good as the guitar", fmt("%.2g apart", apart));
    }
    {
        const auto x = sine(220.0, 0.6f, 0.5);
        const auto full = crushed(3, 4, 1.0f, x), half = crushed(3, 4, 0.5f, x);
        float apart = 0.0f;
        for (size_t i = (size_t) (0.1 * fs); i < x.size(); ++i)
            apart = std::max(apart, std::fabs(half[i] - 0.5f * (x[i] + full[i])));
        check(apart < 1e-4f, "half mix: half the guitar, half crushed", fmt("%.2g apart", apart));
    }

    std::printf("\nTHE SHIMMER\n");
    auto tailOf = [] (float shimmer, float decay, double seconds, float level)
    {
        Settings s = allOff();
        s.reverb.on = true;
        s.reverb.mix = 1.0f;
        s.reverb.decay = decay;
        s.reverb.shimmer = shimmer;
        Pedal p;
        start(p, s);
        auto x = sine(220.0, level, seconds);
        for (size_t i = (size_t) (0.4 * fs); i < x.size(); ++i) x[i] = 0.0f;   // a note, then nothing
        return play(p, x);
    };
    {
        const auto plain = tailOf(0.0f, 0.5f, 3.0, 0.3f), shim = tailOf(0.7f, 0.5f, 3.0, 0.3f);
        const size_t t0 = (size_t) (1.0 * fs), t1 = (size_t) (2.0 * fs);
        auto up = [&] (const std::vector<float>& y)
        {
            return (amplitudeAt(y, 440.0, t0, t1) + amplitudeAt(y, 880.0, t0, t1)) / (amplitudeAt(y, 220.0, t0, t1) + 1e-9);
        };
        check(up(shim) > 5.0 * up(plain) && up(shim) > 0.3, "the tail rises an octave, and another",
              fmt("an octave or two up, %.2f of the note itself; without it %.3f", up(shim), up(plain)));
    }
    {
        // a loud note held into the longest reverb builds up whatever the shimmer; with it all the
        // way up, no louder than that, and dying away, not running away
        const auto y = tailOf(1.0f, 1.0f, 14.0, 0.9f), without = tailOf(0.0f, 1.0f, 14.0, 0.9f);
        const double early = rmsOf(y, (size_t) (3.0 * fs), (size_t) (4.0 * fs));
        const double late = rmsOf(y, (size_t) (13.0 * fs), (size_t) (14.0 * fs));
        check(finite(y) && peak(y) < 1.75f * peak(without) && late < early, "all the way up, the longest decay: it never runs away",
              fmt("peak %.2f (%.2f without); %.3f at 3 s, %.4f at 13 s", peak(y), peak(without), early, late));
    }
    {
        Settings s = allOff();
        s.reverb.on = true;
        Pedal p;
        start(p, s);
        const auto x = sine(196.0, 0.5f, 1.4);
        const auto out = play(p, x, 64, [&] (long long at)
        {
            if (at == (long long) (0.4 * fs) / 64 * 64) { s.reverb.shimmer = 1.0f; p.setSettings(s); }
            if (at == (long long) (0.9 * fs) / 64 * 64) { s.reverb.shimmer = 0.0f; p.setSettings(s); }
        });
        check(finite(out) && largestStep(out) < 0.08f, "turned up and down mid-note: no click", fmt("largest step %.3f", largestStep(out)));
    }
}

//============================================================================== the gate

static void gate()
{
    std::printf("\nTHE GATE\n");

    auto plus = [] (std::vector<float> a, const std::vector<float>& b) { for (size_t i = 0; i < a.size(); ++i) a[i] += b[i]; return a; };
    auto gated = [] (bool on, float threshold = -60.0f)
    {
        Settings s = allOff();
        s.gate.on = on;
        s.gate.threshold = threshold;
        return s;
    };

    // a whine, as the Pi puts on the input, under the threshold: shut out
    const auto whine = sine(3000.0, 0.0005f, 1.0);   // -66 dB
    {
        Pedal p;
        start(p, gated(true));
        const auto out = play(p, whine);
        const float left = peak(out, (size_t) (0.5 * fs));
        check(left < 1e-5f, "a whine under the threshold is shut out", fmt("%.0f dB", 20 * std::log10(std::max(left, 1e-9f))));
    }
    {
        Pedal p;
        start(p, gated(false));
        const auto out = play(p, whine);
        check(peak(out, (size_t) (0.5 * fs)) > 0.00049f, "switched off, it lets it through");
    }

    // a high whine over the threshold is heard through the low-pass, under it
    {
        Pedal p;
        start(p, gated(true));
        const auto out = play(p, sine(9000.0, 0.0018f, 1.0));   // -55 dB
        check(peak(out, (size_t) (0.5 * fs)) < 1e-5f, "a high whine a little over it is shut out too");
    }

    // a note over the whine: the gate opens on the pick, the note comes through whole, and when
    // it has died away the gate closes on the whine again
    {
        const auto x = plus(guitar({ { 0.2, 110.0, 0.3f } }, 6.0), sine(3000.0, 0.0005f, 6.0));
        Pedal p;
        start(p, gated(true));
        const auto out = play(p, x);

        float apart = 0.0f;
        for (size_t i = (size_t) (0.21 * fs); i < (size_t) (1.2 * fs); ++i) apart = std::max(apart, std::fabs(out[i] - x[i]));
        check(apart < 0.003f, "a note opens it at once, and comes through whole", fmt("%.4f apart at most", apart));
        check(p.gateOpen() == false && peak(out, (size_t) (5.5 * fs)) < 1e-5f, "and when it has died away, it shuts on the whine again");
        check(finite(out) && largestStep(out) < largestStep(x) + 0.01f, "without a click either way",
              fmt("largest step %.3f", largestStep(out)));
    }

    Pedal p;
    Commands c(p);
    check(c.run("gate-thresh -45") == "gate-thresh -45" && p.settings().gate.threshold == -45.0f, "its threshold is set in dB");
    check(c.run("gate-thresh -5") == "gate-thresh -20", "and held to its range");
}

//============================================================================== the compressor

static void compressor()
{
    std::printf("\nTHE COMPRESSOR\n");

    auto squashed = [] (bool on, float sustain = 0.6f, bool slow = false)
    {
        Settings s = allOff();
        s.comp.on = on;
        s.comp.sustain = sustain;
        s.comp.slow = slow;
        return s;
    };
    auto db = [] (float v) { return 20.0f * std::log10(std::max(v, 1e-9f)); };

    // loud and soft playing, 28 dB apart: on, they come out much closer
    auto spread = [&] (bool on)
    {
        Pedal loud, soft;
        start(loud, squashed(on));
        start(soft, squashed(on));
        const size_t from = (size_t) (0.5 * fs);
        return db(peak(play(loud, sine(220.0, 0.5f, 1.0)), from)) - db(peak(play(soft, sine(220.0, 0.02f, 1.0)), from));
    };
    const float off = spread(false), on = spread(true);
    check(std::fabs(off - 28.0f) < 0.1f && on < 14.0f, "loud and soft playing, 28 dB apart, come out much closer",
          fmt("%.1f dB apart off, %.1f on", off, on));

    // a note dying away: on, it holds up longer
    auto held = [&] (bool on)
    {
        Pedal p;
        start(p, squashed(on));
        const auto out = play(p, guitar({ { 0.1, 196.0, 0.3f } }, 2.0));
        return db(peak(out, (size_t) (1.5 * fs), (size_t) (1.6 * fs))) - db(peak(out, (size_t) (0.2 * fs), (size_t) (0.3 * fs)));
    };
    const float fell = held(false), fellOn = held(true);
    check(fellOn > fell + 6.0f, "a note sustains: it dies away much less", fmt("%.1f dB down off, %.1f on", -fell, -fellOn));

    // about as loud on as off, for a note played firmly
    {
        Pedal a, b;
        start(a, squashed(false, 0.5f));
        start(b, squashed(true, 0.5f));
        const auto x = guitar({ { 0.1, 196.0, 0.3f } }, 1.0);
        const float apart = db(peak(play(b, x), (size_t) (0.2 * fs))) - db(peak(play(a, x), (size_t) (0.2 * fs)));
        check(std::fabs(apart) < 6.0f, "its level made up: about as loud on as off", fmt("%+.1f dB", apart));
    }

    // a slow attack lets the pick's attack through, before it clamps down
    auto pick = [&] (bool slow)
    {
        Pedal p;
        start(p, squashed(true, 0.8f, slow));
        const auto out = play(p, guitar({ { 0.1, 196.0, 0.3f } }, 0.6));
        return db(peak(out, (size_t) (0.1 * fs), (size_t) (0.106 * fs))) - db(peak(out, (size_t) (0.3 * fs), (size_t) (0.4 * fs)));
    };
    const float fast = pick(false), slow = pick(true);
    check(slow > fast + 3.0f, "a slow attack lets the pick through first", fmt("the pick %.1f dB over the note fast, %.1f slow", fast, slow));

    // switched on and off while playing: never a click
    {
        Pedal p;
        start(p, squashed(false, 1.0f));
        const auto x = sine(220.0, 0.3f, 1.0);
        Settings s = squashed(false, 1.0f);
        const auto out = play(p, x, 64, [&] (long long at)
        {
            if (at == (long long) (0.3 * fs) / 64 * 64) { s.comp.on = true; p.setSettings(s); }
            if (at == (long long) (0.6 * fs) / 64 * 64) { s.comp.on = false; p.setSettings(s); }
        });
        check(finite(out) && largestStep(out) < largestStep(x) * 2.0f + 0.01f, "switched on and off while playing, without a click",
              fmt("largest step %.3f", largestStep(out)));
    }

    Pedal p;
    Commands c(p);
    check(c.run("comp-sustain 70") == "comp-sustain 70" && std::fabs(p.settings().comp.sustain - 0.7f) < 1e-6f,
          "its sustain is set in percent");
    check(c.run("comp-attack slow") == "comp-attack slow" && p.settings().comp.slow, "its attack, fast or slow");
    check(c.run("comp-level 20") == "comp-level 12", "its level held to its range");
    c.run("comp off");
    c.run("preset default");
    check(p.settings().comp.on && std::fabs(p.settings().comp.sustain - 0.3f) < 1e-6f,
          "DEFAULT puts it back on, as it was made");
}

//============================================================================== the chain: one at a time, or full

static void chain()
{
    std::printf("\nTHE CHAIN\n");
    const auto on = [] (const Settings& s)
    {
        std::string out;
        const std::pair<const char*, bool> e[] = { { "octave", s.octave.on }, { "wah", s.wah.on }, { "drive", s.drive.on },
                                                   { "crush", s.crush.on }, { "mod", s.mod.on }, { "delay", s.delay.on },
                                                   { "reverb", s.reverb.on } };
        for (const auto& [name, isOn] : e)
            if (isOn) out += std::string(out.empty() ? "" : " ") + name;
        return out;
    };

    Pedal p;
    Commands c(p);
    const Settings made;
    check(! made.fullChain && made.gate.on && made.comp.on && on(made) == "reverb",
          "as made: one at a time, the gate, the compressor and the reverb", on(made));

    const std::string reply = c.run("delay on");
    check(on(p.settings()) == "delay" && p.settings().gate.on && p.settings().comp.on,
          "switching the delay on switches the reverb off, the gate and compressor stay", reply);
    c.run("mod toggle");
    check(on(p.settings()) == "mod", "and so does a toggle", on(p.settings()));
    c.run("mod off");
    check(on(p.settings()).empty() && p.settings().comp.on, "one switched off leaves the gate and compressor alone");
    c.run("drive on");
    c.run("drive-gain 80");
    c.run("drive on");
    check(on(p.settings()) == "drive" && std::fabs(p.settings().drive.gain - 0.8f) < 1e-6f,
          "setting one, or switching on one already on, leaves it as it is");

    check(c.run("chain full") == "chain full" && p.settings().fullChain, "the full chain is chosen with chain full");
    c.run("delay on");
    c.run("reverb on");
    check(on(p.settings()) == "drive delay reverb", "in it, each is on or off on its own", on(p.settings()));

    // saved and loaded in the full chain, then the pedal back at one: the saved sound comes back whole
    const std::string saved = c.save();
    Pedal q;
    Commands d(q);
    d.load(saved);
    check(on(q.settings()) == "drive delay reverb" && q.settings().fullChain, "saved, the full chain loads back as it was",
          on(q.settings()));
    Pedal r;
    Commands e(r);
    std::string asOne = saved;
    asOne.replace(asOne.find("chain full"), 10, "chain one");
    e.load(asOne);
    check(on(r.settings()) == "drive delay reverb" && ! r.settings().fullChain,
          "and so does a saved sound with several on, in the chain's one", on(r.settings()));

    // a preset sets its sound whole, whichever chain
    c.run("chain one");
    c.run("preset 5");
    check(on(p.settings()).find(' ') != std::string::npos, "a preset sets all its effects, in the chain's one too",
          on(p.settings()));

    // switched on: simple, whatever was saved, and the last sound one step away
    {
        Pedal a;
        Commands k(a);
        k.load(saved + "gate-thresh -50\n");
        k.startSimple();
        const Settings s = a.settings();
        check(on(s) == "reverb" && ! s.fullChain && s.comp.on && s.gate.threshold == -50.0f,
              "switched on, it starts simple: the gate as it was, the compressor and the reverb", on(s));
        check(k.presetCanGoBack(), "with the last sound kept, for MY SOUND");
        k.run("preset 3");
        k.run("preset back");
        check(on(a.settings()) == "drive delay reverb" && a.settings().fullChain,
              "which a preset tried first does not lose, and puts back whole", on(a.settings()));

        Pedal b;
        Commands m(b);
        m.load(saved);
        m.startSimple();
        m.run("delay on");
        m.run("preset 3");
        m.run("preset back");
        check(on(b.settings()) == "delay", "changed after the start, the changed sound is the one kept", on(b.settings()));
    }
}

//============================================================================== the tuner and the metronome

static void practice()
{
    std::printf("\nTHE TUNER AND THE METRONOME\n");

    // each open string, half a second after it is picked
    {
        double worst = 0.0;
        std::string detail;
        bool all = true;
        for (const double hz : { 82.41, 110.0, 146.83, 196.0, 246.94, 329.63 })
        {
            Pedal p;
            start(p, allOff());
            play(p, guitar({ { 0.0, hz, 0.3f } }, 0.5));
            const auto heard = p.pitch();
            const double cents = heard.found ? 1200.0 * std::log2(heard.hz / hz) : 1e9;
            all = all && heard.found;
            if (std::fabs(cents) > std::fabs(worst)) { worst = cents; detail = fmt("%.2f Hz, %+.1f cents", hz, cents); }
        }
        check(all && std::fabs(worst) < 3.0, "the tuner finds each open string to within 3 cents", detail);
    }
    {
        Pedal p;
        start(p, allOff());
        play(p, noise(0.0005f, 0.5));
        check(! p.pitch().found, "and finds nothing in the hiss between notes");
    }
    {
        Pedal p;
        start(p, allOff());
        p.setTuning(true);
        const auto out = play(p, guitar({ { 0.0, 110.0, 0.3f } }, 0.5));
        check(peak(out, (size_t) (0.01 * fs)) == 0.0f, "tuning, the pedal is silent");
    }

    // the metronome at 120: a click each half second, the first of the bar higher and louder
    {
        Pedal p;
        Settings s = allOff();
        s.metro.on = true;
        s.metro.bpm = 120.0f;
        s.metro.beats = 4.0f;
        s.metro.level = 0.0f;
        start(p, s);
        const auto out = play(p, std::vector<float>((size_t) (2.1 * fs), 0.0f));
        std::vector<double> at;
        size_t quiet = 100000;
        for (size_t i = 0; i < out.size(); ++i)
        {
            if (std::fabs(out[i]) > 0.01f && quiet > (size_t) (0.1 * fs)) at.push_back((double) i / fs);
            quiet = std::fabs(out[i]) > 0.001f ? 0 : quiet + 1;
        }
        bool even = at.size() == 5;
        for (size_t i = 0; even && i < at.size(); ++i) even = std::fabs(at[i] - 0.5 * (double) i) < 0.001;
        check(even, "the metronome at 120 clicks every half second", fmt("%d clicks", (int) at.size()));
        const float first = peak(out, 0, (size_t) (0.05 * fs)), second = peak(out, (size_t) (0.5 * fs), (size_t) (0.55 * fs));
        check(first > second * 1.2f, "the first of the bar louder", fmt("%.2f and %.2f", first, second));
    }
    {
        Pedal p;
        Commands c(p);
        c.run("metro on");
        c.run("metro-bpm 140");
        const std::string saved = c.save();
        check(saved.find("\nmetro on") == std::string::npos && saved.find("metro-bpm 140") != std::string::npos,
              "its tempo is saved, but not that it was going");
    }

    // the panel: held, the modes; pushed, the tuner; pushed again, back
    {
        Pedal p;
        Commands c(p);
        panel::Panel ui(p, c);
        panel::Ms t = 1000;
        auto press = [&] (panel::Ms forMs) { ui.encoderButton(true, t); for (panel::Ms m = 0; m < forMs; m += 10) ui.encoderButton(true, t += 10); ui.encoderButton(false, t += 10); };

        press(700);
        press(100);
        check(p.isTuning(), "the encoder held, then pushed, opens the tuner");
        c.run("bypass on");
        check(ui.relay(), "and holds the relay in, even bypassed, to hear the guitar");
        c.run("bypass off");
        panel::Screen s;
        ui.draw(s, t += 40);
        check(s.lit() > 50, "which draws", fmt("%d pixels", s.lit()));
        press(100);
        check(! p.isTuning(), "and pushed again, leaves it");

        press(700);
        ui.turn(1, t += 100);
        press(100);
        for (int i = 0; i < 4; ++i) ui.delaySwitch(t += 500);
        check(c.get("metro") == "on" && c.get("metro-bpm") == "120", "in the metronome, DELAY taps the tempo, and starts it",
              c.get("metro-bpm"));
        ui.turn(2, t += 200);
        check(c.get("metro-bpm") == "122", "turned, the tempo moves", c.get("metro-bpm"));
        ui.draw(s, t += 40);
        check(s.lit() > 50, "which draws", fmt("%d pixels", s.lit()));
        press(700);
        check(c.get("metro") == "off", "and held, it stops and goes back to the pedal");
        ui.delaySwitch(t += 100);
        check(c.get("delay") == "on", "where DELAY is the delay's again", c.get("delay"));
    }
}

//============================================================================== the looper

static void looper()
{
    std::printf("\nTHE LOOPER\n");
    using L = Looper;

    // half a second recorded, then played round; then a sine overdubbed over one pass; then stopped
    const size_t half = (size_t) (0.5 * fs);
    std::vector<float> x((size_t) (3.5 * fs), 0.0f);
    const auto hiss = noise(0.3f, 0.5);
    const auto tone = sine(440.0, 0.2f, 0.5);
    std::copy(hiss.begin(), hiss.end(), x.begin());
    std::copy(tone.begin(), tone.end(), x.begin() + (long) (4 * half));

    Pedal p;
    start(p, allOff());
    L::State recording = L::Empty, playing = L::Empty, dubbing = L::Empty;
    const auto out = play(p, x, 64, [&] (long long at) {
        if (at == 0) p.loopPress();
        if (at == 64) recording = p.loop().state();
        if (at == (long long) half) p.loopPress();
        if (at == (long long) half + 64) playing = p.loop().state();
        if (at == (long long) (4 * half)) p.loopPress();
        if (at == (long long) (4 * half) + 64) dubbing = p.loop().state();
        if (at == (long long) (5 * half)) p.loopPress();
        if (at == (long long) (6 * half)) p.loopStopOrPlay();
    });

    check(recording == L::Recording && playing == L::Playing && dubbing == L::Overdubbing,
          "DELAY records, plays it round, and overdubs");
    check(std::fabs(p.loop().seconds() - 0.5) < 1e-9, "the loop is as long as was recorded", fmt("%.4f s", p.loop().seconds()));

    float apart = 0.0f;
    for (size_t k = (size_t) (0.01 * fs); k < half - (size_t) (0.01 * fs); ++k) apart = std::max(apart, std::fabs(out[half + k] - hiss[k]));
    check(apart < 1e-5f, "it plays back what was recorded, sample for sample", fmt("%.2g apart", apart));
    apart = 0.0f;
    for (size_t k = (size_t) (0.01 * fs); k < half - (size_t) (0.01 * fs); ++k) apart = std::max(apart, std::fabs(out[5 * half + k] - hiss[k] - tone[k]));
    check(apart < 1e-5f, "and what was overdubbed, over it", fmt("%.2g apart", apart));
    check(peak(out, 6 * half + (size_t) (0.01 * fs)) == 0.0f && p.loop().state() == L::Stopped, "stopped, it is silent");
    check(finite(out) && largestStep(out) < 0.7f, "without a click anywhere", fmt("largest step %.3f", largestStep(out)));

    p.loopClear();
    play(p, std::vector<float>(64, 0.0f));
    check(p.loop().state() == L::Empty && p.loop().seconds() == 0.0, "cleared, it is empty");

    // two minutes is all there is: recording on, it starts playing round
    {
        Pedal q;
        start(q, allOff());
        q.loopPress();
        play(q, std::vector<float>((size_t) ((L::longest + 1.0) * fs), 0.0f));
        check(q.loop().state() == L::Playing && std::fabs(q.loop().seconds() - L::longest) < 1e-6,
              "recording two minutes, it plays round", fmt("%.1f s", q.loop().seconds()));
    }

    // counted in, a bar at 120 a minute in 4: four clicks, two seconds, then two bars recorded
    // from the downbeat, to the sample, and played round by themselves
    {
        Settings s = allOff();
        s.metro.bpm = 120.0f;
        s.metro.beats = 4.0f;
        s.loop.countIn = 1.0f;
        s.loop.bars = 2.0f;
        Pedal q;
        start(q, s);
        const size_t beat = (size_t) (0.5 * fs), count = 4 * beat, bars = 8 * beat;
        std::vector<float> x(count + 2 * bars, 0.0f);
        const auto hiss = noise(0.3f, (double) bars / fs, 7);
        std::copy(hiss.begin(), hiss.end(), x.begin() + (long) count);

        L::State counting = L::Empty, recording = L::Empty;
        int leftAtStart = 0;
        const auto out = play(q, x, 64, [&] (long long at) {
            if (at == 0) q.loopPress();
            if (at == 64) { counting = q.loop().state(); leftAtStart = q.loop().beatsLeft(); }
            if (at == (long long) count + 64 * 10) recording = q.loop().state();
        });
        check(counting == L::CountingIn && leftAtStart == 4 && recording == L::Recording,
              "counted in, it counts four beats, then records", fmt("%d to go", leftAtStart));

        int clicks = 0;
        for (size_t b = 0; b < 4; ++b) clicks += peak(out, b * beat, b * beat + 480) > 0.05f && peak(out, b * beat + 4800, (b + 1) * beat) < 1e-3f;
        check(clicks == 4 && peak(out, 0, 480) > 1.3f * peak(out, beat, beat + 480),
              "a click on each beat, the first higher and louder", fmt("%d clicks", clicks));

        float apart = 0.0f;
        for (size_t k = 0; k < bars; ++k) apart = std::max(apart, std::fabs(out[count + k] - x[count + k]));
        check(apart < 1e-6f, "recording from the downbeat, without a click over it", fmt("%.2g", apart));
        check(q.loop().state() == L::Playing && q.loop().seconds() == 4.0 && q.loop().bars() == 2,
              "two bars long, to the sample, and playing round by itself", fmt("%.6f s", q.loop().seconds()));
        apart = 0.0f;
        for (size_t k = (size_t) (0.01 * fs); k < bars - (size_t) (0.01 * fs); ++k)
            apart = std::max(apart, std::fabs(out[count + bars + k] - hiss[k]));
        check(apart < 1e-5f, "what was played on the downbeat comes round on it", fmt("%.2g apart", apart));
    }

    // a press while counting in calls it off; one while so many bars record has them overdub after
    {
        Settings s = allOff();
        s.metro.bpm = 240.0f;
        s.loop.countIn = 2.0f;
        s.loop.bars = 1.0f;
        Pedal q;
        start(q, s);
        q.loopPress();
        play(q, std::vector<float>(4800, 0.0f));
        q.loopPress();
        play(q, std::vector<float>(64, 0.0f));
        const bool off = q.loop().state() == L::Empty;

        s.loop.countIn = 0.0f;
        q.setSettings(s);
        q.loopPress();
        play(q, std::vector<float>(4800, 0.0f));
        const bool now = q.loop().state() == L::Recording;
        q.loopPress();
        play(q, std::vector<float>(64, 0.0f));
        const bool dubs = q.loop().thenDubs() && q.loop().state() == L::Recording;
        play(q, std::vector<float>((size_t) fs, 0.0f));
        check(off && now && dubs && q.loop().state() == L::Overdubbing && q.loop().seconds() == 1.0,
              "a press counting in calls it off; without a count it records at once; and a press "
              "while a bar records has it overdub at the end");
    }

    // the click through the loop: in time with it, round and round, and never recorded
    {
        Settings s = allOff();
        s.metro.bpm = 120.0f;
        s.metro.beats = 4.0f;
        s.loop.bars = 1.0f;
        s.loop.clickAlways = true;
        Pedal q;
        start(q, s);
        const size_t beat = (size_t) (0.5 * fs);
        std::vector<float> x(12 * beat, 0.0f);
        const auto out = play(q, x, 64, [&] (long long at) { if (at == 0) q.loopPress(); });
        float apart = 0.0f;
        for (size_t k = 0; k < 4 * beat; ++k) apart = std::max(apart, std::fabs(out[4 * beat + k] - out[k]));
        float apart2 = 0.0f;
        for (size_t k = 0; k < 4 * beat; ++k) apart2 = std::max(apart2, std::fabs(out[8 * beat + k] - out[k]));
        check(peak(out, 0, 480) > 0.05f && peak(out, 2 * beat, 2 * beat + 480) > 0.05f && apart < 1e-6f && apart2 < 1e-6f,
              "the click carries on, on the loop's beats, and none of it was recorded", fmt("%.2g apart", std::max(apart, apart2)));
    }

    // the commands for it
    {
        Pedal q;
        Commands c(q);
        check(c.run("loop-count 9") == "loop-count 4" && c.run("loop-bars 2.4") == "loop-bars 2"
              && c.run("loop-click always") == "loop-click always" && q.settings().loop.clickAlways,
              "loop-count, loop-bars and loop-click set it up");
    }

    // the panel: LOOPER from the modes; DELAY records and plays; held, clears
    {
        Pedal q;
        Commands c(q);
        panel::Panel ui(q, c);
        start(q, allOff());
        panel::Ms t = 1000;
        const std::vector<float> block(64, 0.0f);
        auto press = [&] (panel::Ms forMs) { ui.encoderButton(true, t); for (panel::Ms m = 0; m < forMs; m += 10) ui.encoderButton(true, t += 10); ui.encoderButton(false, t += 10); };
        auto stamp = [&] (panel::Ms forMs) { ui.delayButton(true, t); for (panel::Ms m = 0; m < forMs; m += 10) ui.delayButton(true, t += 10); ui.delayButton(false, t += 10); play(q, block); };

        press(700);
        ui.turn(3, t += 100);   // TUNER, METRONOME, DRUMS, LOOPER
        press(100);

        // empty, its setup: turned, the count; pushed, the next row; turned, the length
        ui.turn(1, t += 100);
        press(100);
        ui.turn(2, t += 100);
        panel::Screen setup;
        ui.draw(setup, t += 40);
        const bool set = c.get("loop-count") == "1" && c.get("loop-bars") == "2" && setup.lit() > 200;
        ui.turn(-1, t += 100);
        press(100);
        press(100);
        press(100);
        press(100);
        ui.turn(-1, t += 100);
        check(set && c.get("loop-count") == "0" && c.get("loop-bars") == "1",
              "empty, it is set up from the encoder: pushed, the next row, turned, that one",
              c.get("loop-count") + " " + c.get("loop-bars"));
        c.run("loop-bars 0");
        stamp(50);
        const bool rec = q.loop().state() == L::Recording && ui.delayLed();
        for (int i = 0; i < 100; ++i) play(q, block);
        stamp(50);
        check(rec && q.loop().state() == L::Playing && ! ui.delayLed(), "from the modes, DELAY records, lit, then plays");
        panel::Screen s;
        ui.draw(s, t += 40);
        check(s.lit() > 100, "which draws", fmt("%d pixels", s.lit()));
        stamp(1100);
        check(q.loop().state() == L::Empty, "and DELAY held clears it");
        const std::string delayWas = c.get("delay");
        press(700);
        ui.delayButton(true, t += 100);
        ui.delayButton(false, t += 50);
        check(c.get("delay") != delayWas, "held, the encoder goes back to the pedal, where DELAY is the delay's");
    }
}

//============================================================================== the drum machine

static void drums()
{
    std::printf("\nTHE DRUM MACHINE\n");
    const auto& styles = drumStyles();

    // the styles: each line a whole bar (or two) of steps
    {
        bool whole = true, named = true;
        std::string bad;
        for (size_t i = 0; i < styles.size(); ++i)
        {
            const auto& d = styles[i];
            for (const auto& [voice, line] : d.lines)
                if ((int) std::strlen(line) != d.beats * d.steps * d.bars) { whole = false; bad = d.name; }
            for (size_t j = 0; j < i; ++j)
                if (std::string(styles[j].name) == d.name) named = false;
        }
        check(styles.size() == 13 && std::string(styles[0].name) == "click" && styles[0].lines.empty(),
              "twelve styles, after the plain click", fmt("%d", (int) styles.size() - 1));
        check(whole && named, "each line of each a whole bar, and each name its own", bad);
    }

    // each style, at 120, alone: it plays, under full scale, and goes round in time
    const auto styleAt = [&] (const char* name)
    {
        for (size_t i = 0; i < styles.size(); ++i)
            if (std::string(styles[i].name) == name) return (float) i;
        return 0.0f;
    };
    {
        float loudest = 0.0f, quietest = 1.0f, worst = 1.0f;
        std::string loud, quiet, adrift;
        bool fine = true;
        for (size_t i = 1; i < styles.size(); ++i)
        {
            const auto& d = styles[i];
            Pedal p;
            Settings s = allOff();
            s.metro.on = true;
            s.metro.bpm = 120.0f;
            s.metro.level = 0.0f;
            s.metro.style = (float) i;
            start(p, s);
            const double round = 0.5 * d.beats * d.bars;   // seconds: once round the style
            const auto out = play(p, std::vector<float>((size_t) ((1.0 + 3.0 * round) * fs), 0.0f));
            fine = fine && finite(out);
            const float top = peak(out);
            if (top > loudest) { loudest = top; loud = d.name; }
            if (top < quietest) { quietest = top; quiet = d.name; }

            // its loudness, 5 ms at a time, once round and the next time round: the same shape
            const size_t win = (size_t) (0.005 * fs), length = (size_t) (round * fs);
            std::vector<double> a, b;
            for (size_t at = 0; at + win <= length; at += win)
            {
                double ea = 0.0, eb = 0.0;
                for (size_t k = 0; k < win; ++k)
                {
                    ea += std::fabs(out[length + at + k]);
                    eb += std::fabs(out[2 * length + at + k]);
                }
                a.push_back(ea);
                b.push_back(eb);
            }
            double ab = 0.0, aa = 0.0, bb = 0.0;
            for (size_t k = 0; k < a.size(); ++k) { ab += a[k] * b[k]; aa += a[k] * a[k]; bb += b[k] * b[k]; }
            const double same = ab / std::sqrt(aa * bb + 1e-30);
            if (same < worst) { worst = (float) same; adrift = d.name; }
        }
        check(fine && quietest > 0.05f, "each style plays", fmt("quietest %.2f, %s", quietest, quiet.c_str()));
        check(loudest < 0.9f, "at its loudest, under full scale", fmt("%.2f, %s", loudest, loud.c_str()));
        check(worst > 0.95f, "each goes round its bar in time, the same each time round",
              fmt("least alike %.3f, %s", worst, adrift.c_str()));
    }

    // the kick on the beat: rock at 120, its first hit at once and the next on the third beat
    {
        Pedal p;
        Settings s = allOff();
        s.metro.on = true;
        s.metro.bpm = 120.0f;
        s.metro.style = styleAt("rock");
        start(p, s);
        const auto out = play(p, std::vector<float>((size_t) (2.0 * fs), 0.0f));
        const size_t beat = (size_t) (0.5 * fs);
        const float first = peak(out, 0, 64), before = peak(out, 2 * beat - 600, 2 * beat - 100), on = peak(out, 2 * beat, 2 * beat + 400);
        check(first > 0.02f && on > 3.0f * before, "the kick hits on the first beat and the third",
              fmt("%.3f before the third, %.3f on it", before, on));
    }

    // a waltz is three to a bar
    {
        Pedal p;
        Settings s = allOff();
        s.metro.on = true;
        s.metro.style = styleAt("waltz");
        s.metro.beats = 4.0f;   // its own beats count, not these
        start(p, s);
        int most = 0;
        for (int b = 0; b < 2000; ++b) { play(p, std::vector<float>(64, 0.0f)); most = std::max(most, p.beat()); }
        check(most == 2 && beatsInBar(s.metro) == 3, "a waltz is three beats to the bar", fmt("beats 0 to %d", most));
    }

    // looped over: the drums are heard, never recorded
    {
        Pedal p;
        Settings s = allOff();
        s.metro.on = true;
        s.metro.level = 0.0f;
        s.metro.style = styleAt("disco");
        start(p, s);
        const long long second = (long long) fs;
        const auto out = play(p, std::vector<float>((size_t) (4.0 * fs), 0.0f), 64, [&] (long long at) {
            if (at == 0) p.loopPress();
            if (at == second / 64 * 64) { p.loopPress(); s.metro.on = false; p.setSettings(s); }
        });
        const float left = peak(out, (size_t) (3.0 * fs));   // two seconds on: their last hits rung out
        check(p.loop().state() == Looper::Playing && left < 1e-4f, "the drums are not recorded into a loop",
              fmt("%.2g left once they stop", left));
    }

    // a count in waits for the drums' next bar, then counts in from it
    {
        const auto countIn = [&] (double pressAt)
        {
            Pedal p;
            Settings s = allOff();
            s.metro.on = true;
            s.metro.bpm = 120.0f;   // a bar, 2 s
            s.metro.style = styleAt("rock");
            s.loop.countIn = 1.0f;
            s.loop.bars = 1.0f;
            start(p, s);
            long long recordedFrom = -1;
            play(p, std::vector<float>((size_t) (6.0 * fs), 0.0f), 64, [&] (long long at) {
                if (at == (long long) (pressAt * fs) / 64 * 64) p.loopPress();
                if (recordedFrom < 0 && p.loop().state() == Looper::Recording) recordedFrom = at;
            });
            return (double) recordedFrom / fs;
        };
        const double late = countIn(0.7), onTheOne = countIn(2.05);
        check(std::fabs(late - 4.0) < 0.01, "a count in, pressed mid-bar, waits for the drums' next bar, then counts a bar",
              fmt("recording from %.3f s", late));
        check(std::fabs(onTheOne - 4.0) < 0.01, "and pressed just after the downbeat, counts from it", fmt("recording from %.3f s", onTheOne));
    }

    // a loop of so many bars over the drums, started anywhere: exactly that long, so it stays in time
    {
        Pedal p;
        Settings s = allOff();
        s.metro.on = true;
        s.metro.bpm = 100.0f;
        s.metro.style = styleAt("bossa");
        s.loop.bars = 1.0f;
        start(p, s);
        play(p, std::vector<float>((size_t) (4.0 * fs), 0.0f), 64, [&] (long long at) { if (at == 6400) p.loopPress(); });
        check(std::fabs(p.loop().seconds() - 2.4) < 2.0 / fs, "a loop of a bar over them, started anywhere, is exactly a bar",
              fmt("%.5f s", p.loop().seconds()));
    }

    // the commands
    {
        Pedal p;
        Commands c(p);
        const std::string reply = c.run("drums bossa");
        check(p.settings().metro.on && c.get("metro-style") == "bossa", "drums and a style starts it", reply);
        c.run("drums off");
        check(! p.settings().metro.on && c.get("metro-style") == "bossa", "drums off stops it, the style kept");
        c.run("drums on");
        check(p.settings().metro.on && c.get("metro-style") == "bossa", "drums on starts it again");
        check(c.run("drums polka").rfind("drums: ", 0) == 0, "a style it does not know is refused, with the list");
        check(c.save().find("metro-style bossa") != std::string::npos, "the style is saved with the settings");
    }

    // the panel: the DRUMS mode, its DELAY, its rows, and the drums playing on after it
    {
        Pedal p;
        Commands c(p);
        panel::Panel ui(p, c);
        start(p, allOff());
        panel::Ms t = 1000;
        auto press = [&] (panel::Ms forMs) { ui.encoderButton(true, t); for (panel::Ms m = 0; m < forMs; m += 10) ui.encoderButton(true, t += 10); ui.encoderButton(false, t += 10); };

        press(700);
        ui.turn(2, t += 100);   // TUNER, METRONOME, DRUMS
        press(100);
        const bool chosen = c.get("metro-style") == "rock" && c.get("metro") == "off";
        ui.delaySwitch(t += 100);
        check(chosen && c.get("metro") == "on", "from the modes, DRUMS: a style ready, and DELAY starts it");
        ui.turn(1, t += 100);
        check(c.get("metro-style") == "disco", "turned, the next style", c.get("metro-style"));
        ui.turn(-2, t += 100);
        check(c.get("metro-style") == "country", "and round past the first to the last, never the click", c.get("metro-style"));
        press(100);
        ui.turn(5, t += 1000);
        press(100);
        ui.turn(-2, t += 1000);
        check(c.get("metro-bpm") == "105" && c.get("metro-level") == "-14", "pushed, the tempo, then the level",
              c.get("metro-bpm") + ", " + c.get("metro-level"));
        panel::Screen s;
        ui.draw(s, t += 40);
        check(s.lit() > 150, "which draws", fmt("%d pixels", s.lit()));
        press(700);
        check(c.get("metro") == "on", "left, the drums play on, for the looper");
        press(700);
        ui.turn(-5, t += 100);
        ui.turn(1, t += 100);
        press(100);
        check(c.get("metro") == "off" && c.get("metro-style") == "click", "the metronome stops them, for its click");
        press(700);
    }
}

//============================================================================== the commands

static void presets()
{
    std::printf("\nTHE PRESETS\n");

    Pedal p;
    Commands c(p);
    start(p, allOff());
    const auto names = Commands::presetNames();
    check(names.size() == 12 && c.run("preset").find("12 runaway echo") != std::string::npos, "twelve of them, listed",
          std::to_string(names.size()));

    // the player's sound: some effects, and their gate, level, tempo and loop set up
    c.load("drive on\ndrive-gain 33\ndelay on\ndelay-time 500\ngate-thresh -55\nlevel -3\nmetro-bpm 101\nloop-bars 4\nbypass off");

    // every one sets, every line of it, plays something, and never past full scale
    const auto x = guitar({ { 0.1, 110.0, 0.5f }, { 1.0, 147.0, 0.5f }, { 1.9, 196.0, 0.5f } }, 3.0);
    int whole = 0, sounds = 0;
    float loudest = 0.0f;
    std::string worst;
    for (size_t n = 1; n <= names.size(); ++n)
    {
        const std::string reply = c.run("preset " + std::to_string(n));
        whole += reply == "preset " + std::to_string(n) + ": " + names[n - 1];
        Pedal q;
        start(q, p.settings());
        const auto out = play(q, x);
        const float pk = peak(out);
        sounds += finite(out) && pk > 0.05f;
        if (pk > loudest) { loudest = pk; worst = names[n - 1]; }
    }
    check(whole == 12, "each sets every line of it", fmt("%d of 12", whole));
    check(sounds == 12 && loudest < 1.0f, "each plays, and none past full scale", fmt("loudest %.2f, %s", loudest, worst.c_str()));

    // one sets every effect, and leaves the player's gate, level, tempo and loop
    c.run("preset 1");
    const Settings s = p.settings();
    check(s.octave.on && s.octave.shift == 1 && s.octave.mix == 1.0f && ! s.drive.on && ! s.delay.on && ! s.reverb.on
              && ! s.wah.on && ! s.mod.on && ! s.crush.on,
          "BASS GUITAR: the octave down, alone, and every other effect off");
    check(s.gate.threshold == -55.0f && s.level == -3.0f && s.metro.bpm == 101.0f && s.loop.bars == 4.0f && ! s.bypass,
          "the gate, the level, the tempo and the loop left as they were");
    check(c.presetPlaying() == 1 && c.presetCanGoBack(), "it is the one playing");
    c.run("preset 6");
    check(c.presetPlaying() == 6, "another, and that is");
    c.run("reverb-mix 20");
    check(c.presetPlaying() == Commands::noPreset, "changed, it is a preset no longer");
    c.run("preset 4");
    c.run("preset back");
    check(p.settings().reverb.mix == 0.2f && p.settings().reverb.shimmer == 0.5f && c.presetPlaying() == Commands::noPreset,
          "back goes to the sound before the last, as it was changed");
    c.run("preset 2");
    c.run("preset 3");
    c.run("preset back");
    check(p.settings().reverb.mix == 0.2f && ! c.presetCanGoBack(),
          "and to the sound from before a run of them, not one of them");

    // the default, preset 0: every effect off, as made; the gate, level, tempo and loop kept
    {
        check(c.run("preset").find("0 default") != std::string::npos, "the default is listed");
        c.run("preset 7");
        const std::string reply = c.run("preset default");
        const Settings d = p.settings(), made;
        check(reply == "preset 0: default" && ! d.octave.on && ! d.wah.on && ! d.drive.on && ! d.crush.on
                  && ! d.mod.on && ! d.delay.on && ! d.reverb.on && d.reverb.mix == made.reverb.mix
                  && d.drive.gain == made.drive.gain,
              "DEFAULT: every effect off, as made", reply);
        check(d.gate.threshold == -55.0f && d.level == -3.0f && d.metro.bpm == 101.0f && d.loop.bars == 4.0f && ! d.bypass,
              "and the gate, the level, the tempo and the loop left as they were");
        check(c.presetPlaying() == 0, "it is the one playing, as preset 0");
        check(c.run("preset 0") == "preset 0: default", "preset 0 is the same");
        c.run("preset back");
        check(p.settings().reverb.mix == 0.2f && c.presetPlaying() == Commands::noPreset,
              "and back goes to the sound before, as for any preset");
        check(c.run("preset 13").find("0 or default") != std::string::npos && c.run("preset -1").find("0 or default") != std::string::npos,
              "past either end, it says what it takes");
    }

    // the panel: PRESETS from the modes; turned, pushed, it plays; MY SOUND, back
    {
        Pedal q;
        Commands d(q);
        panel::Panel ui(q, d);
        start(q, allOff());
        d.run("delay-time 640");
        panel::Ms t = 1000;
        auto press = [&] (panel::Ms forMs) { ui.encoderButton(true, t); for (panel::Ms m = 0; m < forMs; m += 10) ui.encoderButton(true, t += 10); ui.encoderButton(false, t += 10); };
        press(700);
        ui.turn(5, t += 100);   // PRESETS, the last of the modes
        press(100);
        ui.turn(3, t += 100);   // opened at DEFAULT: three down is preset 3
        press(100);
        const bool third = d.presetPlaying() == 3 && q.settings().octave.on;
        panel::Screen s1;
        ui.draw(s1, t += 2000);
        ui.turn(-5, t += 100);
        press(100);
        check(third && s1.lit() > 200 && d.presetPlaying() == Commands::noPreset && q.settings().delay.time == 640.0f
                  && ! q.settings().octave.on,
              "from the modes: turned and pushed, a preset plays; MY SOUND puts back the sound before");
        d.run("reverb on");
        ui.turn(1, t += 100);
        press(100);
        check(d.presetPlaying() == 0 && ! q.settings().reverb.on && ! q.settings().delay.on,
              "DEFAULT, one down from MY SOUND, turns every effect off");
        press(700);
        const bool was = q.settings().delay.on;
        ui.delaySwitch(t += 100);
        check(q.settings().delay.on != was, "held, back to the pedal, where DELAY is the delay's");
    }
}

static void commands()
{
    std::printf("\nTHE COMMANDS\n");

    Pedal p;
    Commands c(p);

    std::string reply = c.run("drive-gain 70");
    check(reply == "drive-gain 70" && std::fabs(p.settings().drive.gain - 0.7f) < 1e-6f, "a command sets a control", reply);
    reply = c.run("drive-gain 400");
    check(reply == "drive-gain 100", "and holds it to its range", reply);
    check(c.run("drive-gain loud").find("0 to 100") != std::string::npos, "and says what it takes when it can't");

    reply = c.run("drive-type fuzz");
    check(reply == "drive-type fuzz" && p.settings().drive.type == DriveType::Fuzz, "a choice is a word", reply);
    check(c.run("mod-type wah").find("chorus, flanger") != std::string::npos, "and a wrong one says what there are");

    c.run("delay on");
    reply = c.run("delay toggle");
    check(reply == "delay off" && ! p.settings().delay.on, "an effect switches off, on and toggles", reply);
    reply = c.run("delay");
    check(reply.rfind("delay off, time ", 0) == 0, "and its name alone shows all of it", reply);

    reply = c.run("delay-time 420");
    check(reply == "delay-time 420" && p.settings().delay.time == 420.0f, "times are in ms", reply);
    check(c.run("frobnicate").rfind("no such", 0) == 0, "an unknown command is said to be");
    check(c.run("bypass") == "bypass on" && c.run("bypass") == "bypass off", "bypass alone toggles it");

    c.run("mod on");
    c.run("mod-type phaser");
    c.run("reverb-decay 80");
    c.run("level -3");
    const std::string saved = c.save();

    Pedal q;
    Commands d(q);
    const int failed = d.load(saved);
    check(failed == 0 && d.save() == saved, "saved settings read back as they were", fmt("%d lines failed", failed));
}

//============================================================================== the panel

static void panelChecks()
{
    std::printf("\nTHE PANEL\n");

    Pedal p;
    Commands c(p);
    panel::Panel ui(p, c);
    panel::Ms t = 1000;

    // the knobs: GAIN, LEVEL and TIME, by where each is in the panel's order
    ui.knob(0, 255, t);
    ui.knob(3, 0, t);
    ui.knob(4, 0, t);
    check(c.get("drive-gain") == "100" && c.get("level") == "-24" && c.get("delay-time") == "20",
          "each knob's first reading sets its control", c.get("drive-gain") + ", " + c.get("level") + ", " + c.get("delay-time"));
    check(panel::Panel::knobValue(4, 255) == "2000" && panel::Panel::knobValue(4, 128) == "202"
          && panel::Panel::knobValue(3, 170) == "0",
          "TIME runs 20 ms to 2 s, LEVEL -24 to +12 dB", panel::Panel::knobValue(4, 128) + " ms half way");

    ui.knob(1, 128, t);
    const unsigned before = p.revision();
    for (int i = 0; i < 50; ++i) ui.knob(1, 128 + (i % 3) - 1, t += 5);   // a count either way: noise
    check(p.revision() == before, "a knob's noise sends nothing");
    for (int i = 0; i < 50; ++i) ui.knob(1, 200, t += 5);
    check(c.get("drive-tone") == "78", "and a real turn does", c.get("drive-tone"));
    for (int i = 0; i < 50; ++i) ui.knob(1, 0, t += 5);
    check(c.get("drive-tone") == "0", "all the way to each end", c.get("drive-tone"));

    // the encoder: the first turn shows the menu, at its top (CHAIN, then WAH and its settings),
    // five more reach DRIVE; pushed, the drive switches
    t += 20000;
    c.run("drive off");
    ui.turn(1, t += 100);
    ui.turn(5, t += 100);
    ui.push(t += 100);
    check(p.settings().drive.on, "the encoder pushed on an effect switches it");
    ui.turn(1, t += 100);   // DRIVE TYPE
    ui.push(t += 100);
    c.run("drive-type od");
    ui.turn(1, t += 100);
    check(c.get("drive-type") == "dist", "turned on a choice, it moves to the next", c.get("drive-type"));
    ui.turn(-2, t += 100);
    check(c.get("drive-type") == "fuzz", "and round from the first to the last", c.get("drive-type"));
    ui.push(t += 100);
    ui.turn(1, t += 100);   // DRIVE LEVEL
    ui.push(t += 100);
    c.run("drive-level 0");
    ui.turn(3, t += 200);
    check(c.get("drive-level") == "1.5", "turned on a number, it moves by its step", c.get("drive-level"));
    ui.turn(1, t += 10);
    check(c.get("drive-level") == "3.5", "and further for a fast turn", c.get("drive-level"));

    // the footswitches, and what they light
    c.run("bypass off");
    ui.onSwitch(t += 100);
    check(p.settings().bypass && ! ui.relay(), "ON bypasses the pedal, and lets the relay go");
    ui.onSwitch(t += 100);
    check(! p.settings().bypass && ui.relay(), "and brings it back, with the relay");
    c.run("delay off");
    ui.delaySwitch(t += 100);
    check(p.settings().delay.on && ui.delayLed(), "DELAY switches the delay, and its LED");

    // the screen
    check(panel::Screen::fontIsWhole(), "every character of the font is 5 x 7");
    panel::Screen s;
    ui.draw(s, t += 5000);
    const int menu = s.lit();
    ui.draw(s, t += 20000);
    check(menu > 200 && s.lit() > 200, "the screen draws the menu, and home when left alone",
          fmt("%d and %d pixels", menu, s.lit()));

    // the encoder's switches, a click at a time
    panel::Quadrature q;
    int clicks = 0;
    const bool cw[][2] = { { 1, 1 }, { 0, 1 }, { 0, 0 }, { 1, 0 }, { 1, 1 } };
    for (int n = 0; n < 3; ++n)
        for (const auto& ab : cw) clicks += q.feed(ab[0], ab[1]);
    check(clicks == 3, "three clicks clockwise count three", fmt("%d", clicks));
    clicks = 0;
    for (int n = 0; n < 2; ++n)
        for (int i = 4; i >= 0; --i) clicks += q.feed(cw[i][0], cw[i][1]);
    check(clicks == -2, "two back count minus two", fmt("%d", clicks));
    clicks = q.feed(0, 1) + q.feed(1, 1) + q.feed(0, 1) + q.feed(1, 1);
    check(clicks == 0, "a click not quite made counts nothing", fmt("%d", clicks));

    panel::Debounce d(15);
    int presses = 0;
    panel::Ms m = 0;
    for (int i = 0; i < 10; ++i) presses += d.feed(i % 2 == 0, m += 1);   // a switch's bounce
    for (int i = 0; i < 30; ++i) presses += d.feed(true, m += 1);
    for (int i = 0; i < 30; ++i) presses += d.feed(false, m += 1);
    check(presses == 1, "a footswitch bouncing as it closes is one press", fmt("%d", presses));
}

//============================================================================== the bench

static void bench()
{
    std::printf("\nHOW MUCH OF ONE CORE\n");

    // a minute of a riff through every effect at once - the octave down, the phaser, the dearest
    // modulation -
    // in the blocks a pedal runs at
    const auto riff = guitar({ { 0.0, 82.4, 0.5f }, { 0.25, 110.0, 0.4f }, { 0.5, 146.8, 0.5f }, { 0.75, 98.0, 0.4f } }, 1.0);
    for (int block : { 32, 64, 128 })
    {
        Pedal p;
        Settings s;
        s.drive.on = s.mod.on = s.delay.on = s.reverb.on = s.octave.on = s.wah.on = s.crush.on = true;
        s.reverb.shimmer = 0.5f;
        s.drive.type = DriveType::Fuzz;
        s.mod.type = ModType::Phaser;
        p.setSettings(s);
        p.prepare(fs, block);

        std::vector<float> out((size_t) block);
        const int seconds = 60;
        const auto t0 = std::chrono::steady_clock::now();
        for (int sec = 0; sec < seconds; ++sec)
            for (size_t at = 0; at + (size_t) block <= riff.size(); at += (size_t) block)
                p.process(riff.data() + at, out.data(), block);
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("      everything on, at %3d samples a block: %5.2f%% of one core\n", block, 100.0 * took / seconds);
    }
}

//============================================================================== the settings on the card

void store()
{
    std::printf("\nthe settings on the card\n");
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / fmt("mzpedal-check-%d", (int) std::random_device {}() & 0xFFFF);
    fs::remove_all(dir);
    fs::create_directories(dir);
    const std::string file = (dir / "settings.txt").string();
    const std::string one = (dir / "settings-1.txt").string(), two = (dir / "settings-2.txt").string();

    auto slurp = [] (const std::string& p) { std::ifstream in(p, std::ios::binary); std::ostringstream s; s << in.rdbuf(); return s.str(); };
    auto spit = [] (const std::string& p, const std::string& t) { std::ofstream(p, std::ios::binary | std::ios::trunc) << t; };

    check(Store::crc("123456789") == 0xCBF43926u, "the check is CRC-32", fmt("%08x", Store::crc("123456789")));

    std::string text, said;
    check(! Store(file).read(text, said), "nothing there: the defaults", said);

    Store s(file);
    s.read(text, said);
    check(s.write("drive on\n"), "a first save is written");
    check(fs::exists(one) && ! fs::exists(two), "to the first copy");
    check(s.write("drive off\n") && fs::exists(two), "the next to the other");
    check(! fs::exists(one + ".new") && ! fs::exists(two + ".new"), "and nothing left half-written beside them");

    check(Store(file).read(text, said) && text == "drive off\n", "read back: the newer", said);

    // the newer spoilt, a byte changed: the older is read
    std::string spoilt = slurp(two);
    spoilt[2] ^= 0x20;
    spit(two, spoilt);
    check(Store(file).read(text, said) && text == "drive on\n", "the newer spoilt: the older is read", said);

    // cut short, as a power cut in the middle of writing it might
    spit(two, slurp(one).substr(0, 5));
    check(Store(file).read(text, said) && text == "drive on\n", "the newer cut short: the older is read");

    // the next save goes over the spoilt one, never the good one
    {
        Store t(file);
        t.read(text, said);
        const std::string good = slurp(one);
        check(t.write("drive on\nreverb on\n") && slurp(one) == good, "the next save goes over the spoilt copy, not the good one");
        check(Store(file).read(text, said) && text == "drive on\nreverb on\n", "and is read back", said);
    }

    // both spoilt: zeros, as a card can leave a file, and a stray line of rubbish
    spit(one, std::string(300, '\0'));
    spit(two, "drive on\n# saved 9 00000000\n");
    check(! Store(file).read(text, said), "both copies spoilt, no plain file: the defaults", said);

    // the plain file, as saved before there were copies
    spit(file, "drive-gain 70\n");
    check(Store(file).read(text, said) && text == "drive-gain 70\n", "both spoilt: the plain file, as saved before", said);
    fs::remove(one);
    fs::remove(two);
    check(Store(file).read(text, said) && text == "drive-gain 70\n", "no copies yet: the plain file", said);

    // whatever rubbish is loaded, the pedal starts, and as it would from the defaults
    {
        Pedal p;
        Commands c(p);
        const std::string before = c.save();
        std::string junk(4000, '\0');
        std::mt19937 rng(7);
        for (auto& ch : junk) ch = (char) (rng() & 0xFF);
        const int failed = c.load(junk) + c.load(std::string(500, '\0')) + c.load("drive-gain banana\nzzz 4\n");
        check(failed > 0 && c.save() == before, "rubbish loaded: the defaults kept, nothing broken", fmt("%d lines not understood", failed));
    }

    // a whole round: every setting saved, and loaded back the same
    {
        Pedal p;
        Commands c(p);
        c.run("drive-gain 63");
        c.run("delay on");
        c.run("gate-thresh -51");
        Store w(file);
        w.read(text, said);
        w.write(c.save());
        Pedal q;
        Commands d(q);
        Store(file).read(text, said);
        check(d.load(text) == 0 && d.save() == c.save(), "every setting saved and read back the same");
    }

    fs::remove_all(dir);
}

int main(int argc, char** argv)
{
    std::printf("MzPedal's checks\n");
    bypass();
    drive();
    modulation();
    delay();
    reverb();
    gate();
    compressor();
    chain();
    octave();
    wahCrushShimmer();
    practice();
    drums();
    looper();
    presets();
    commands();
    store();
    panelChecks();

    if (argc > 1 && std::strcmp(argv[1], "--bench") == 0) bench();

    std::printf("\n%s\n", failures == 0 ? "all checks passed" : fmt("%d FAILED", failures).c_str());
    return failures == 0 ? 0 : 1;
}
