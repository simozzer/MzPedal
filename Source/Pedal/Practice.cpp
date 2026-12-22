// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Practice.h"

#include <algorithm>
#include <cmath>

namespace pedal
{

namespace
{
    constexpr double twoPi = 6.28318530717958647692;
}

//============================================================================== Tuner

void Tuner::prepare(double fs)
{
    factor = std::max(1, (int) std::lround(fs / 12000.0));
    rate = fs / factor;
    lpA = (float) (1.0 - std::exp(-twoPi * 2500.0 / fs));   // three of these keep the alias out
    std::fill(std::begin(lp), std::end(lp), 0.0f);
    countdown = 0;
    for (auto& v : ring) v.store(0.0f, std::memory_order_relaxed);
    written = 0;
}

void Tuner::feed(const float* in, int n)
{
    unsigned at = written.load(std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        float v = in[i];
        for (auto& y : lp) { y += (v - y) * lpA; v = y; }
        if (--countdown > 0) continue;
        countdown = factor;
        ring[at % ringSize].store(v, std::memory_order_relaxed);
        ++at;
    }
    written.store(at, std::memory_order_release);
}

Tuner::Pitch Tuner::listen()
{
    const int tauMax = (int) std::ceil(rate / lowest) + 2;
    const int tauMin = std::max(2, (int) std::floor(rate / highest));
    const int window = (int) (rate * 0.085);           // 85 ms: five periods of the lowest note
    const int length = window + tauMax + 1;
    x.resize((size_t) length);
    d.assign((size_t) tauMax + 1, 0.0f);

    const unsigned end = written.load(std::memory_order_acquire);
    if (end < (unsigned) length) return {};
    for (int i = 0; i < length; ++i)
        x[(size_t) i] = ring[(end - (unsigned) length + (unsigned) i) % ringSize].load(std::memory_order_relaxed);

    // too quiet to tell: nothing
    double power = 0.0;
    for (int i = 0; i < window; ++i) power += (double) x[(size_t) i] * x[(size_t) i];
    if (std::sqrt(power / window) < 0.0015) return {};   // about -56 dB of full scale

    // the difference at each lag, then each over the mean of those before it
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        double sum = 0.0;
        for (int j = 0; j < window; ++j)
        {
            const double e = (double) x[(size_t) j] - x[(size_t) (j + tau)];
            sum += e * e;
        }
        d[(size_t) tau] = (float) sum;
    }
    d[0] = 1.0f;
    double running = 0.0;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        running += d[(size_t) tau];
        d[(size_t) tau] = running > 0.0 ? (float) (d[(size_t) tau] * tau / running) : 1.0f;
    }

    // the first dip well under the rest, at the bottom of it; failing that, the deepest
    int best = -1;
    for (int tau = tauMin; tau < tauMax; ++tau)
        if (d[(size_t) tau] < 0.15f)
        {
            while (tau + 1 < tauMax && d[(size_t) (tau + 1)] < d[(size_t) tau]) ++tau;
            best = tau;
            break;
        }
    if (best < 0)
    {
        best = tauMin;
        for (int tau = tauMin; tau < tauMax; ++tau)
            if (d[(size_t) tau] < d[(size_t) best]) best = tau;
        if (d[(size_t) best] > 0.3f) return {};
    }

    // between samples: a parabola through the dip
    double tau = best;
    if (best > 1 && best < tauMax)
    {
        const double a = d[(size_t) (best - 1)], b = d[(size_t) best], c = d[(size_t) (best + 1)];
        const double under = a - 2.0 * b + c;
        if (under > 0.0) tau += 0.5 * (a - c) / under;
    }
    return { true, (float) (rate / tau) };
}

//============================================================================== Metronome

void Metronome::prepare(double sampleRate)
{
    fs = sampleRate;
    was = false;
    since = 1 << 30;
    amp = 0.0f;
    decay = (float) std::exp(-1.0 / (0.008 * fs));   // the click dies away over 8 ms
}

void Metronome::process(float* out, int n, const MetronomeSettings& s)
{
    const double period = 60.0 * fs / std::clamp(s.bpm, 30.0f, 300.0f);
    const int beats = std::clamp((int) std::lround(s.beats), 1, 12);
    const float level = std::pow(10.0f, std::clamp(s.level, -60.0f, 0.0f) / 20.0f) * 0.5f;

    const bool synced = syncNow.exchange(false);
    if (s.on && (! was || synced)) { untilNext = 0.0; nextBeat = 0; }
    was = s.on;

    for (int i = 0; i < n; ++i)
    {
        if (s.on && untilNext <= 0.0)
        {
            const bool first = nextBeat == 0 && beats > 1;
            step = twoPi * (first ? 1600.0 : 1000.0) / fs;
            phase = 0.0;
            amp = level * (first ? 1.0f : 0.7f);
            beatNow = nextBeat;
            nextBeat = (nextBeat + 1) % beats;
            untilNext += period;
            since = 0;
        }
        untilNext -= 1.0;
        ++since;

        if (amp > 1e-5f)
        {
            out[i] += amp * (float) std::sin(phase);
            phase += step;
            amp *= decay;
        }
    }
    if (! s.on) untilNext = 0.0;
    litNow = s.on && since < (long long) (0.1 * fs);
}

//============================================================================== Looper

void Looper::prepare(double sampleRate)
{
    fs = sampleRate;
    loop.assign((size_t) (longest * fs), 0.0f);   // touched now, so it is in memory, and locked
    length = at = 0;
    current = Empty;
    playGain = dubGain = 0.0f;
    step = (float) (1.0 / (0.005 * fs));
    target = barCount = 0;
    thenDub = false;
    clickAmp = 0.0f;
    clickDecay = (float) std::exp(-1.0 / (0.008 * fs));   // as the metronome's: over 8 ms
    sinceClick = 1 << 30;
    request = None;
    stateNow = Empty;
    lengthNow = atNow = targetNow = 0;
    beatsLeftNow = barsNow = 0;
    barNow = 1;
    thenDubNow = clickedNow = false;
}

double Looper::through() const
{
    const int t = targetNow.load();
    if (stateNow.load() == Recording && t > 0) return (double) lengthNow.load() / t;
    const int n = lengthNow.load();
    return n > 0 ? (double) atNow.load() / n : 0.0;
}

void Looper::begin(const LooperSettings& s, const MetronomeSettings& m)
{
    beatLength = 60.0 * fs / std::clamp(m.bpm, 30.0f, 300.0f);
    beatsInBar = std::clamp((int) std::lround(m.beats), 1, 12);
    clickLevel = std::pow(10.0f, std::clamp(m.level, -60.0f, 0.0f) / 20.0f) * 0.5f;
    clickThrough = s.clickAlways;
    thenDub = false;

    const double bar = beatLength * beatsInBar;
    barCount = std::clamp((int) std::lround(s.bars), 0, 16);
    target = barCount > 0 ? (int) std::min<double>((double) loop.size(), std::round(barCount * bar)) : 0;

    at = length = 0;
    counted = 0;
    countLength = (long long) std::llround(std::clamp((int) std::lround(s.countIn), 0, 4) * bar);
    current = countLength > 0 ? CountingIn : Recording;
}

void Looper::finish()
{
    length = at;
    const int fade = std::min(length / 4, (int) (0.002 * fs));
    for (int i = 0; i < fade; ++i)
    {
        const float g = (float) i / (float) fade;
        loop[(size_t) i] *= g;
        loop[(size_t) (length - 1 - i)] *= g;
    }
    at = 0;
}

void Looper::clickIf(long long where)
{
    const long long beat = std::llround((double) where / beatLength);
    if (std::llround((double) beat * beatLength) != where) return;
    const bool first = beat % beatsInBar == 0 && beatsInBar > 1;
    clickStep = twoPi * (first ? 1600.0 : 1000.0) / fs;
    clickPhase = 0.0;
    clickAmp = clickLevel * (first ? 1.0f : 0.7f);
    sinceClick = 0;
}

float Looper::click()
{
    ++sinceClick;
    if (clickAmp <= 1e-5f) return 0.0f;
    const float v = clickAmp * (float) std::sin(clickPhase);
    clickPhase += clickStep;
    clickAmp *= clickDecay;
    return v;
}

void Looper::process(float* x, int n, const LooperSettings& s, const MetronomeSettings& m)
{
    if (loop.empty()) return;

    switch ((Request) request.exchange(None))
    {
        case None: break;
        case Press:
            switch (current)
            {
                case Empty:       begin(s, m); break;
                case CountingIn:  current = Empty; break;   // called off
                case Recording:
                    if (target > 0) thenDub = ! thenDub;   // so many bars: it ends by itself
                    else { finish(); current = length > 0 ? Playing : Empty; }
                    break;
                case Playing:     current = Overdubbing; break;
                case Overdubbing: current = Playing; break;
                case Stopped:     at = 0; current = Playing; break;
            }
            break;
        case StopPlay:
            switch (current)
            {
                case Empty:       break;
                case CountingIn:  current = Empty; break;
                case Recording:   finish(); current = length > 0 ? Stopped : Empty; break;
                case Playing:
                case Overdubbing: current = Stopped; break;
                case Stopped:     at = 0; current = Playing; break;
            }
            break;
        case Clear:
            current = Empty;
            length = at = 0;
            target = barCount = 0;
            playGain = dubGain = 0.0f;
            break;
    }

    const float wantLevel = std::pow(10.0f, std::clamp(s.level, -60.0f, 12.0f) / 20.0f);
    const float play = current == Playing || current == Overdubbing ? 1.0f : 0.0f;
    const float dub = current == Overdubbing ? 1.0f : 0.0f;

    for (int i = 0; i < n; ++i)
    {
        if (current == CountingIn)
        {
            if (counted < countLength)
            {
                clickIf(counted++);
                x[i] += click();
                continue;
            }
            current = Recording;   // the downbeat: it records from this very sample
        }

        if (current == Recording)
        {
            if (clickThrough) clickIf(at);
            loop[(size_t) at++] = x[i];
            x[i] += click();   // heard, not recorded
            if (at == (int) loop.size() || at == target)   // full, or so many bars: round it goes
            {
                finish();
                current = thenDub ? Overdubbing : Playing;
            }
            continue;
        }

        if (clickThrough && length > 0 && current != Stopped) clickIf(at);   // its click, on the beat
        const float heard = click();   // a count called off, or a loop stopped, lets its click ring out
        if (length == 0) { x[i] += heard; continue; }

        playGain = play > playGain ? std::min(play, playGain + step) : std::max(play, playGain - step);
        dubGain = dub > dubGain ? std::min(dub, dubGain + step) : std::max(dub, dubGain - step);
        level += (wantLevel - level) * step;

        // stopped and faded out: back to the top, and nothing to do
        if (playGain == 0.0f && current == Stopped) { at = 0; x[i] += heard; continue; }

        const float was = loop[(size_t) at];
        if (dubGain > 0.0f) loop[(size_t) at] = was + x[i] * dubGain;
        x[i] += was * playGain * level + heard;
        if (++at >= length) at = 0;
    }

    stateNow = current;
    lengthNow = current == Recording ? at : length;
    atNow = at;
    targetNow = target;
    barsNow = barCount;
    thenDubNow = thenDub;
    clickedNow = sinceClick < (long long) (0.1 * fs);

    const double bar = beatLength * beatsInBar;
    if (current == CountingIn)
        beatsLeftNow = (int) std::ceil((double) (countLength - counted) / beatLength - 1e-9);
    else beatsLeftNow = 0;
    barNow = current == Empty ? 1 : 1 + (int) ((double) at / bar);
}

} // namespace pedal
