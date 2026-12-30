// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Effects.h"

#include <algorithm>
#include <cmath>

namespace pedal
{

namespace
{
    constexpr double twoPi = 6.28318530717958647692;
    constexpr double ln2 = 0.69314718055994530942;

    float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }

    // a one-pole low-pass's coefficient, for a corner at hz
    float lowPass(double hz, double fs) { return (float) (1.0 - std::exp(-twoPi * hz / fs)); }

    // the gentle limit the delay's repeats are held under, so turned right up they run away
    // only as far as full scale
    float saturate(float x) { return std::tanh(x); }

    // the mixes of the delay and the reverb: the guitar at full until halfway, then fading;
    // the effect coming up to full by halfway
    float dryOf(float mix) { return std::min(1.0f, 2.0f * (1.0f - mix)); }
    float wetOf(float mix) { return std::min(1.0f, 2.0f * mix); }
}

namespace dsp
{
    void Glide::prepare(double fs, double seconds)
    {
        k = (float) (1.0 - std::exp(-1.0 / (seconds * fs)));
    }

    void Line::prepare(int longest)
    {
        unsigned size = 16;
        while (size < (unsigned) longest + 4) size <<= 1;
        buffer.assign(size, 0.0f);
        mask = size - 1;
        at = 0;
    }

    void Line::clear()
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        at = 0;
    }

    float Line::read(float d) const
    {
        const int i = (int) d;
        const float f = d - (float) i;
        const float ym1 = tap(i - 1), y0 = tap(i), y1 = tap(i + 1), y2 = tap(i + 2);
        const float c1 = 0.5f * (y1 - ym1);
        const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
        const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
        return ((c3 * f + c2) * f + c1) * f + y0;
    }
}

//============================================================================== Gate

void Gate::prepare(double sampleRate, const GateSettings& s)
{
    fs = sampleRate;
    keyA = lowPass(2000.0, fs);
    key1 = key2 = env = 0.0f;
    envFall = (float) std::exp(-1.0 / (0.03 * fs));    // the peak falls away over 30 ms
    holdFor = (int) (0.05 * fs);                       // and the gate stays open 50 ms after it
    hold = 0;
    isOpen = true;
    gain = 1.0f;
    attackK = (float) (1.0 - std::exp(-1.0 / (0.0005 * fs)));   // opens in about a millisecond
    through.prepare(fs, 0.01);
    through.reset(s.on ? 1.0f : 0.0f);
}

void Gate::process(float* x, int n, const GateSettings& s)
{
    const float opens = dbToGain(std::clamp(s.threshold, -100.0f, 0.0f));
    const float closes = opens * 0.5f;   // 6 dB under: a note dying past it does not chatter
    // closed to -40 dB in the release time
    const float releaseK = (float) (1.0 - std::exp(-4.6 / (std::max(1.0f, s.release) * 0.001 * fs)));
    through.set(s.on ? 1.0f : 0.0f);

    for (int i = 0; i < n; ++i)
    {
        key1 += (x[i] - key1) * keyA;
        key2 += (key1 - key2) * keyA;
        const float a = std::fabs(key2);
        env = a > env ? a : env * envFall;

        if (env >= opens) { isOpen = true; hold = holdFor; }
        else if (env < closes) { if (hold > 0) --hold; else isOpen = false; }

        const float target = isOpen ? 1.0f : 0.0f;
        gain += (target - gain) * (target > gain ? attackK : releaseK);
        x[i] *= 1.0f + through.next() * (gain - 1.0f);
    }
}

float Gate::level() const
{
    return 20.0f * std::log10(std::max(env, 1e-5f));
}

//============================================================================== Comp

void Comp::prepare(double sampleRate, const CompSettings& s)
{
    fs = sampleRate;
    env = 0.0f;
    cut = 0.0f;
    fastK = (float) (1.0 - std::exp(-1.0 / (0.002 * fs)));     // clamps down in about 2 ms
    slowK = (float) (1.0 - std::exp(-1.0 / (0.025 * fs)));     // or 25, letting the pick through
    releaseK = (float) (1.0 - std::exp(-1.0 / (0.2 * fs)));    // and lets go over about 200 ms
    through.prepare(fs, 0.01);
    through.reset(s.on ? 1.0f : 0.0f);
    makeup.prepare(fs, 0.02);
    makeup.reset(1.0f);
}

void Comp::process(float* x, int n, const CompSettings& s)
{
    const float sustain = std::clamp(s.sustain, 0.0f, 1.0f);
    const float threshold = -10.0f - 40.0f * sustain;           // dB of full scale
    const float slope = 1.0f - 1.0f / (2.0f + 8.0f * sustain);  // 2:1 to 10:1
    constexpr float knee = 6.0f;                                // dB, soft: it eases in
    // made up by half of what a note at full scale is turned down, so it is about as loud on as off
    makeup.set(dbToGain(0.5f * -threshold * slope + std::clamp(s.level, -12.0f, 12.0f)));
    through.set(s.on ? 1.0f : 0.0f);
    const float attackK = s.slow ? slowK : fastK;

    for (int i = 0; i < n; ++i)
    {
        const float a = std::fabs(x[i]);
        env += (a - env) * (a > env ? attackK : releaseK);
        const float over = 20.0f * std::log10(std::max(env, 1e-6f)) - threshold;
        float down = 0.0f;
        if (over >= knee * 0.5f) down = slope * over;
        else if (over > -knee * 0.5f) down = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
        cut = down;
        const float squashed = x[i] * dbToGain(-down) * makeup.next();
        x[i] += through.next() * (squashed - x[i]);
    }
}

//============================================================================== Octave

float Octave::ratio(int which)
{
    static const float ratios[4] = { 0.25f, 0.5f, 2.0f, 4.0f };
    return ratios[std::clamp(which, 0, 3)];
}

void Octave::prepare(double sampleRate, const OctaveSettings& s)
{
    fs = sampleRate;
    line.prepare((int) (0.12 * fs));   // the furthest any octave's head goes, and some
    const size_t most = (size_t) (0.05 * fs);   // the most any octave searches and compares
    now.assign(most, 0.0f);
    then.assign(2 * most, 0.0f);
    loudness.assign(2 * most + 1, 0.0);
    amount.prepare(fs, 0.01);
    amount.reset(s.on ? std::clamp(s.mix, 0.0f, 1.0f) : 0.0f);
    dipStep = (float) (1.0 / (0.005 * fs));   // the dip: 5 ms down, 5 ms up
    dip = 1.0f;
    in1 = in2 = out1 = out2 = 0.0f;
    use(std::clamp(s.shift, 0, 3));
}

void Octave::use(int which)
{
    shift = which;
    r = ratio(which);
    const double ms = fs / 1000.0;

    // the crossfade, and the stretch of what was played each head will cross in it - the part
    // to compare. Going up, the head crosses more than it plays.
    fadeFor = (int) ((r < 1.0f ? 10.0 : 3.5) * ms);
    match = std::max((int) (0.0025 * fs), (int) std::lround(r * (float) fadeFor));

    // a landing is looked for within 15 ms - a low E's cycle is 12 - and the head then drifts
    // for a while before it must jump again: long enough that jumps are few, short enough that
    // the octave is not late (it is 5 to 35 ms behind the guitar, a little more two octaves up)
    search = (int) (15.0 * ms);
    const float drift = (float) ((which == 3 ? 40.0 : 12.5) * ms);
    nearest = (float) (match + 8);
    furthest = nearest + (float) search + drift;

    head = r < 1.0f ? nearest : furthest;
    fadeAt = -1;

    // before, going up: under a quarter of the sample rate once doubled, and as far as a guitar
    // reaches; after, going down: darker, as a bass is
    inA = r > 1.0f ? lowPass(9000.0 / r, fs) : 1.0f;
    outA = r < 1.0f ? lowPass(6000.0 * r, fs) : 1.0f;
}

//
// Where to jump: of the places `search` long at the other end of the head's range, the one where
// what was played best matches what the head is about to cross - the most alike, for the
// loudness of each. Looked at every other sample first, then each sample around the best.
//
float Octave::landing()
{
    const int from = r < 1.0f ? (int) nearest : (int) furthest - search;
    const int at = (int) head;
    const int last = from + search;   // the furthest behind a landing may be

    // copied out of the ring, in the order they were played, so the sums below run straight
    // through memory: then[o + k] is the sample a landing `last - o` behind would cross k-th
    for (int k = 0; k < match; ++k) now[(size_t) k] = line.tap(at - k);
    const int span = search + match;
    loudness[0] = 0.0;
    for (int j = 0; j < span; ++j)
    {
        const float v = line.tap(last - j);
        then[(size_t) j] = v;
        loudness[(size_t) j + 1] = loudness[(size_t) j] + (double) v * v;
    }

    const float* a = now.data();
    const float* b = then.data();
    auto likeness = [&] (int o, int step)
    {
        float ab = 0.0f;
        for (int k = 0; k < match; k += step) ab += a[k] * b[o + k];
        const double bb = loudness[(size_t) (o + match)] - loudness[(size_t) o];
        return (double) ab * step / std::sqrt(bb + 1e-12);
    };

    int best = 0;
    double bestLike = -1e30;
    for (int o = 0; o <= search; o += 3)
    {
        const double l = likeness(o, 3);
        if (l > bestLike) { bestLike = l; best = o; }
    }
    const int coarse = best;
    bestLike = -1e30;
    for (int o = std::max(0, coarse - 3); o <= std::min(search, coarse + 3); ++o)
    {
        const double l = likeness(o, 1);
        if (l > bestLike) { bestLike = l; best = o; }
    }
    return (float) (last - best) + (head - (float) at);   // the head's fraction of a sample kept
}

float Octave::shifted(float in)
{
    // into the line: darkened first, if it is going up
    in1 += inA * (in - in1);
    in2 += inA * (in1 - in2);
    line.push(in2);

    // the head, and, while it jumps, the head it is fading to
    const float drift = 1.0f - r;   // the head's drift a sample: further behind going down
    head += drift;
    float wet = line.read(head);
    if (fadeAt >= 0)
    {
        next += drift;
        const float t = (float) fadeAt / (float) fadeFor;
        const float g = 0.5f - 0.5f * std::cos(3.14159265f * t);
        wet += g * (line.read(next) - wet);
        if (++fadeAt >= fadeFor) { head = next; fadeAt = -1; }
    }
    else if (r < 1.0f ? head >= furthest : head <= nearest)
    {
        next = landing();
        fadeAt = 0;
    }

    // darkened after, if it went down
    out1 += outA * (wet - out1);
    out2 += outA * (out1 - out2);
    return out2;
}

void Octave::process(float* x, int n, const OctaveSettings& s)
{
    const int want = std::clamp(s.shift, 0, 3);
    amount.set(s.on ? std::clamp(s.mix, 0.0f, 1.0f) : 0.0f);

    // off, and faded out: the line only kept up, so it is ready to come in, and the guitar left be
    if (! s.on && amount.get() < 1.0e-6f)
    {
        if (want != shift) { use(want); dip = 1.0f; }
        for (int i = 0; i < n; ++i)
        {
            in1 += inA * (x[i] - in1);
            in2 += inA * (in1 - in2);
            line.push(in2);
        }
        return;
    }

    for (int i = 0; i < n; ++i)
    {
        const float dry = x[i];
        const float wet = shifted(dry);

        // another octave chosen: dipped, changed at the bottom of the dip, and brought back
        if (want != shift)
        {
            dip -= dipStep;
            if (dip <= 0.0f) { dip = 0.0f; use(want); }
        }
        else if (dip < 1.0f) dip = std::min(1.0f, dip + dipStep);

        const float m = amount.next();
        x[i] = dry + m * (dip * wet - dry);
    }
}

//============================================================================== Wah

void Wah::prepare(double sampleRate, const WahSettings& s)
{
    fs = sampleRate;
    attackK = (float) (1.0 - std::exp(-1.0 / (0.004 * fs)));    // it opens in a few ms, with the pick
    releaseK = (float) (1.0 - std::exp(-1.0 / (0.15 * fs)));    // and closes as the note dies
    env = s1 = s2 = 0.0f;
    for (auto* g : { &sens, &range, &res }) g->prepare(fs, 0.02);
    through.prepare(fs, 0.01);
    sens.reset(s.sens);
    range.reset(s.range);
    res.reset(s.res);
    through.reset(s.on ? 1.0f : 0.0f);
}

void Wah::process(float* x, int n, const WahSettings& s)
{
    through.set(s.on ? 1.0f : 0.0f);
    sens.set(std::clamp(s.sens, 0.0f, 1.0f));
    range.set(std::clamp(s.range, 0.0f, 1.0f));
    res.set(std::clamp(s.res, 0.0f, 1.0f));
    if (! s.on && through.get() < 1.0e-6f) { env = 0.0f; return; }   // off and faded: the guitar left be

    const float pi = 3.14159265f;
    const float highest = 0.45f * (float) fs;
    for (int i = 0; i < n; ++i)
    {
        const float dry = x[i];

        // how open: the guitar's level, turned up by SENS (0 to +36 dB) and eased into 0 to 1
        const float rect = std::fabs(dry);
        env += (rect > env ? attackK : releaseK) * (rect - env);
        const float boost = 4.0f * std::exp2(5.98f * sens.next());   // 10^(1.8 sens)
        const float open = 1.0f - std::exp(-env * boost);

        // where the peak is: from 200 Hz up as many as five octaves, as RANGE allows
        const float hz = std::min(highest, 200.0f * std::exp2(5.0f * range.next() * open));
        const float q = 0.7f + 9.3f * res.next();

        // a state-variable filter (trapezoidal, so it sweeps without zipper or blow-up): its
        // low-pass, resonant at the peak, with its band-pass over it for the wah's vowel
        const float g = std::tan(pi * hz / (float) fs), k = 1.0f / q;
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = dry - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        const float wet = (v2 + 2.0f * k * v1) / (1.0f + 0.15f * q);   // about as loud whatever RES is

        x[i] = dry + through.next() * (wet - dry);
    }
}

//============================================================================== Crush

void Crush::prepare(double sampleRate, const CrushSettings& s)
{
    fs = sampleRate;
    phase = 1.0f;   // a sample taken at once
    held = 0.0f;
    through.prepare(fs, 0.01);
    mix.prepare(fs, 0.02);
    through.reset(s.on ? 1.0f : 0.0f);
    mix.reset(std::clamp(s.mix, 0.0f, 1.0f));
}

void Crush::process(float* x, int n, const CrushSettings& s)
{
    through.set(s.on ? 1.0f : 0.0f);
    mix.set(std::clamp(s.mix, 0.0f, 1.0f));
    if (! s.on && through.get() < 1.0e-6f) return;

    // the steps: 2^(bits - 1) each side of nothing; and how often a sample is taken
    const float steps = std::exp2(std::clamp(s.bits, 2.0f, 16.0f) - 1.0f);
    const float take = std::min(1.0f, std::clamp(s.rate, 0.5f, 48.0f) * 1000.0f / (float) fs);

    for (int i = 0; i < n; ++i)
    {
        const float dry = x[i];
        phase += take;
        if (phase >= 1.0f)
        {
            phase -= std::floor(phase);
            held = std::clamp(std::round(dry * steps) / steps, -1.0f, 1.0f);
        }
        const float m = through.next() * mix.next();
        x[i] = dry * (1.0f - m) + held * m;   // at full mix, exactly what was held
    }
}

//============================================================================== Drive
//
// The guitar high-passed - how much of its low end reaches the clipping is most of what tells
// one kind of drive from another - turned up, clipped, and a low-pass for the tone.
//
//   OVERDRIVE    a Tube Screamer's way: lows kept out of the clipping, a soft clip, and the
//                guitar itself mixed back under it, so it keeps its low end and its attack
//   DISTORTION   more of the lows in, more gain, and a hard clip
//   FUZZ         nearly all of them, the most gain, and a clip lopsided as a transistor's
//
// The clip is antialiased (its antiderivative, differenced), so turned right up it does not
// fizz with the aliases a plain clip folds back from far above the guitar.
//
namespace
{
    enum class Clip { Soft, Hard, Lopsided };

    struct Voice
    {
        float preHz, lowDb, highDb, clean, out;
        Clip clip;
    };

    Voice voiceOf(DriveType t)
    {
        switch (t)
        {
            case DriveType::Distortion: return { 120.0f, 12.0f, 54.0f, 0.0f, 0.5f, Clip::Hard };
            case DriveType::Fuzz:       return { 60.0f, 20.0f, 60.0f, 0.0f, 0.45f, Clip::Lopsided };
            case DriveType::Overdrive:  break;
        }
        return { 720.0f, 6.0f, 42.0f, 1.0f, 0.5f, Clip::Soft };
    }

    constexpr double bias = 0.4;   // the fuzz's

    double logCosh(double v)
    {
        const double a = std::fabs(v);
        return a + std::log1p(std::exp(-2.0 * a)) - ln2;
    }

    double clipOf(Clip c, double v)
    {
        switch (c)
        {
            case Clip::Hard:     return std::clamp(v, -1.0, 1.0);
            case Clip::Lopsided: return std::tanh(v + bias) - std::tanh(bias);
            case Clip::Soft:     break;
        }
        return std::tanh(v);
    }

    // its antiderivative
    double areaOf(Clip c, double v)
    {
        switch (c)
        {
            case Clip::Hard:     return std::fabs(v) <= 1.0 ? 0.5 * v * v : std::fabs(v) - 0.5;
            case Clip::Lopsided: return logCosh(v + bias) - std::tanh(bias) * v;
            case Clip::Soft:     break;
        }
        return logCosh(v);
    }

    float driveGain(const DriveSettings& s)
    {
        const Voice v = voiceOf(s.type);
        return dbToGain(v.lowDb + (v.highDb - v.lowDb) * std::clamp(s.gain, 0.0f, 1.0f));
    }

    float driveTone(const DriveSettings& s, double fs)
    {
        return lowPass(500.0 * std::pow(20.0, (double) std::clamp(s.tone, 0.0f, 1.0f)), fs);   // 500 Hz to 10 kHz
    }

    float driveLevel(const DriveSettings& s) { return dbToGain(s.level) * voiceOf(s.type).out; }
}

void Drive::prepare(double sampleRate, const DriveSettings& s)
{
    fs = sampleRate;
    for (auto* g : { &gain, &toneA, &level, &clean }) g->prepare(fs, 0.02);
    through.prepare(fs, 0.01);

    gain.reset(driveGain(s));
    toneA.reset(driveTone(s, fs));
    level.reset(driveLevel(s));
    clean.reset(voiceOf(s.type).clean);
    through.reset(s.on ? 1.0f : 0.0f);

    preX = preY = toneY = fizzY = dcX = dcY = 0.0f;
    last = 0.0;
    dcA = (float) std::exp(-twoPi * 10.0 / fs);
    fizzA = lowPass(9000.0, fs);
}

void Drive::process(float* x, int n, const DriveSettings& s)
{
    const Voice v = voiceOf(s.type);
    preA = (float) std::exp(-twoPi * v.preHz / fs);
    gain.set(driveGain(s));
    toneA.set(driveTone(s, fs));
    level.set(driveLevel(s));
    clean.set(v.clean);
    through.set(s.on ? 1.0f : 0.0f);

    for (int i = 0; i < n; ++i)
    {
        const float in = x[i];

        preY = preA * (preY + in - preX);
        preX = in;

        const double u = (double) (preY * gain.next());
        const double du = u - last;
        const double clipped = std::fabs(du) > 1e-6 ? (areaOf(v.clip, u) - areaOf(v.clip, last)) / du
                                                    : clipOf(v.clip, 0.5 * (u + last));
        last = u;

        float y = clean.next() * in + (float) clipped;
        dcY = dcA * (dcY + y - dcX);
        dcX = y;
        toneY += toneA.next() * (dcY - toneY);
        fizzY += fizzA * (toneY - fizzY);
        y = fizzY * level.next();

        x[i] = in + (y - in) * through.next();
    }
}

//============================================================================== Modulation
//
// A short delay, swept by a slow sine, and the guitar under it:
//
//   CHORUS    12 ms, swept up to 5 ms either way, mixed with the guitar
//   FLANGER   a quarter of a millisecond to 4 ms, fed back on itself
//   VIBRATO   6 ms, swept up to 4 ms either way, alone: the pitch wavers
//   PHASER    not a delay but six all-passes, their corner swept from 200 Hz up, fed back
//
namespace
{
    float modMix(const ModSettings& s) { return s.type == ModType::Vibrato ? 1.0f : std::clamp(s.mix, 0.0f, 1.0f); }
}

void Modulation::prepare(double sampleRate, const ModSettings& s)
{
    fs = sampleRate;
    line.prepare((int) (0.025 * fs));
    for (auto* g : { &depth, &feedback, &mix }) g->prepare(fs, 0.05);
    through.prepare(fs, 0.01);

    depth.reset(s.depth);
    feedback.reset(s.feedback);
    mix.reset(modMix(s));
    through.reset(s.on ? 1.0f : 0.0f);

    phase = 0.0;
    fed = 0.0f;
    std::fill(std::begin(apX), std::end(apX), 0.0f);
    std::fill(std::begin(apY), std::end(apY), 0.0f);
}

void Modulation::process(float* x, int n, const ModSettings& s)
{
    depth.set(std::clamp(s.depth, 0.0f, 1.0f));
    feedback.set(std::clamp(s.feedback, 0.0f, 1.0f));
    mix.set(modMix(s));
    through.set(s.on ? 1.0f : 0.0f);
    const double step = std::clamp((double) s.rate, 0.01, 20.0) / fs;
    const float ms = (float) (fs / 1000.0);

    for (int i = 0; i < n; ++i)
    {
        const float in = x[i];
        const float lfo = (float) std::sin(twoPi * phase);
        phase += step;
        if (phase >= 1.0) phase -= 1.0;

        const float d = depth.next(), fb = feedback.next(), m = mix.next();
        float wet;

        switch (s.type)
        {
            case ModType::Flanger:
                wet = line.read(std::max(2.0f, (0.25f + 4.0f * d * (0.5f + 0.5f * lfo)) * ms));
                line.push(in + 0.9f * fb * wet);
                break;

            case ModType::Vibrato:
                wet = line.read((6.0f + 4.0f * d * lfo) * ms);
                line.push(in);
                break;

            case ModType::Phaser:
            {
                const double hz = 200.0 * std::pow(1.0 + 15.0 * (double) d, 0.5 + 0.5 * (double) lfo);
                const float t = (float) std::tan(twoPi * 0.5 * hz / fs);
                const float a = (t - 1.0f) / (t + 1.0f);
                float v = in + 0.7f * fb * fed;
                for (int k = 0; k < 6; ++k)
                {
                    const float y = a * v + apX[k] - a * apY[k];
                    apX[k] = v;
                    apY[k] = y;
                    v = y;
                }
                fed = v;
                wet = v;
                line.push(in);
                break;
            }

            case ModType::Chorus:
            default:
                wet = line.read((12.0f + 5.0f * d * lfo) * ms);
                line.push(in);
                break;
        }

        const float out = in + (wet - in) * m;
        x[i] = in + (out - in) * through.next();
    }
}

//============================================================================== Delay
//
// Echoes, each darker than the last, and high-passed so they never muddy the low end. Turned,
// the time glides there as a tape's does, the pitch bending on the way; WOBBLE is a tape's
// wow. Turned right up the repeats run away, but no further than full scale.
//
namespace
{
    constexpr double longest = 2.0;   // seconds

    float delayTone(const DelaySettings& s, double fs)
    {
        return lowPass(800.0 * std::pow(15.0, (double) std::clamp(s.tone, 0.0f, 1.0f)), fs);   // 800 Hz to 12 kHz
    }

    float delaySamples(const DelaySettings& s, double fs)
    {
        return (float) (std::clamp((double) s.time, 20.0, longest * 1000.0) * fs / 1000.0);
    }
}

void Delay::prepare(double sampleRate, const DelaySettings& s)
{
    fs = sampleRate;
    line.prepare((int) ((longest + 0.01) * fs));
    for (auto* g : { &dry, &wet, &feedback, &toneA, &wobble }) g->prepare(fs, 0.02);
    send.prepare(fs, 0.01);

    send.reset(s.on ? 1.0f : 0.0f);
    dry.reset(dryOf(s.mix));
    wet.reset(wetOf(s.mix));
    feedback.reset(1.1f * s.feedback);
    toneA.reset(delayTone(s, fs));
    wobble.reset(s.wobble);

    delay = delaySamples(s, fs);
    glideK = (float) (1.0 - std::exp(-1.0 / (0.12 * fs)));
    highA = (float) std::exp(-twoPi * 90.0 / fs);
    phase = 0.0;
    lowY = highX = highY = 0.0f;
}

void Delay::process(float* x, int n, const DelaySettings& s)
{
    send.set(s.on ? 1.0f : 0.0f);
    const float mix = std::clamp(s.mix, 0.0f, 1.0f);
    dry.set(dryOf(mix));
    wet.set(wetOf(mix));
    feedback.set(1.1f * std::clamp(s.feedback, 0.0f, 1.0f));
    toneA.set(delayTone(s, fs));
    wobble.set(std::clamp(s.wobble, 0.0f, 1.0f));
    const float target = delaySamples(s, fs);
    const float wowDepth = (float) (0.002 * fs);   // 2 ms either way, at full
    const double wowStep = 0.6 / fs;

    for (int i = 0; i < n; ++i)
    {
        const float in = x[i];

        delay += (target - delay) * glideK;
        const float wow = wobble.next() * wowDepth * (float) std::sin(twoPi * phase);
        phase += wowStep;
        if (phase >= 1.0) phase -= 1.0;

        const float r = line.read(std::max(2.0f, delay + wow));
        lowY += toneA.next() * (r - lowY);
        highY = highA * (highY + lowY - highX);
        highX = lowY;
        const float echo = highY;

        const float sent = send.next();
        line.push(saturate(in * sent + feedback.next() * echo));

        x[i] = in * (1.0f + sent * (dry.next() - 1.0f)) + echo * wet.next();
    }
}

//============================================================================== Reverb
//
// A feedback delay network: the guitar, after a predelay, smeared by four all-passes and fed
// into eight delay lines of unrelated lengths, each line's output mixed into all the others'
// inputs (a Householder matrix, which loses nothing) and turned down by just enough that the
// whole decays by 60 dB in the time DECAY sets. A low-pass in each line darkens the tail as
// it goes, as a room's air and walls do.
//
namespace
{
    constexpr double diffuserMs[Reverb::diffusers] = { 4.77, 3.59, 12.73, 9.30 };
    constexpr double lineMs[Reverb::lines] = { 31.71, 37.11, 41.13, 43.69, 53.33, 59.93, 67.73, 73.17 };
    constexpr float diffusion = 0.6f;
    constexpr double longestPredelay = 0.1;   // seconds

    double decaySeconds(float decay) { return 0.3 * std::pow(10.0 / 0.3, (double) std::clamp(decay, 0.0f, 1.0f)); }

    float reverbTone(const ReverbSettings& s, double fs)
    {
        return lowPass(1500.0 * std::pow(8.0, (double) std::clamp(s.tone, 0.0f, 1.0f)), fs);   // 1.5 kHz to 12 kHz
    }
}

void Reverb::prepare(double sampleRate, const ReverbSettings& s)
{
    fs = sampleRate;
    pre.prepare((int) (longestPredelay * fs) + 2);
    for (int k = 0; k < diffusers; ++k)
    {
        diffuserLength[k] = std::max(1, (int) std::lround(diffuserMs[k] * fs / 1000.0));
        diffuser[k].prepare(diffuserLength[k]);
    }
    for (int i = 0; i < lines; ++i)
    {
        length[i] = std::max(1, (int) std::lround(lineMs[i] * fs / 1000.0));
        line[i].prepare(length[i]);
        damp[i] = 0.0f;
    }

    for (auto* g : { &dry, &wet, &dampA }) g->prepare(fs, 0.02);
    send.prepare(fs, 0.01);
    send.reset(s.on ? 1.0f : 0.0f);
    dry.reset(dryOf(s.mix));
    wet.reset(wetOf(s.mix));
    dampA.reset(reverbTone(s, fs));
    lastDecay = -1.0f;

    OctaveSettings oneUp;
    oneUp.on = true;
    oneUp.shift = 2;
    up.prepare(fs, oneUp);
    shimmer.prepare(fs, 0.05);
    shimmer.reset(std::clamp(s.shimmer, 0.0f, 1.0f));
    shimmerLow = fed = 0.0f;
    shimmerLowA = lowPass(400.0, fs);
}

void Reverb::process(float* x, int n, const ReverbSettings& s)
{
    send.set(s.on ? 1.0f : 0.0f);
    const float mix = std::clamp(s.mix, 0.0f, 1.0f);
    dry.set(dryOf(mix));
    wet.set(wetOf(mix));
    dampA.set(reverbTone(s, fs));
    shimmer.set(std::clamp(s.shimmer, 0.0f, 1.0f));

    if (s.decay != lastDecay)
    {
        const double seconds = decaySeconds(s.decay);
        for (int i = 0; i < lines; ++i) loss[i] = (float) std::pow(10.0, -3.0 * length[i] / (seconds * fs));
        lastDecay = s.decay;
    }
    const int predelay = std::clamp((int) std::lround((double) s.predelay * fs / 1000.0), 1, (int) (longestPredelay * fs));

    for (int i = 0; i < n; ++i)
    {
        const float in = x[i];
        const float sent = send.next();

        pre.push(in);
        float v = pre.tap(predelay) * sent + fed;   // and the shimmer: the tail, an octave up
        for (int k = 0; k < diffusers; ++k)
        {
            const float delayed = diffuser[k].tap(diffuserLength[k]);
            const float u = v + diffusion * delayed;
            diffuser[k].push(u);
            v = delayed - diffusion * u;
        }

        const float a = dampA.next();
        float out[lines], sum = 0.0f, heard = 0.0f;
        for (int j = 0; j < lines; ++j)
        {
            const float o = line[j].tap(length[j]);
            damp[j] += a * (o - damp[j]);
            out[j] = damp[j] * loss[j];
            sum += out[j];
            heard += (j & 2) ? -o : o;
        }
        const float spread = sum * (2.0f / lines);
        for (int j = 0; j < lines; ++j) line[j].push(out[j] - spread + ((j & 1) ? -v : v));

        // the shimmer, for the next sample: what is heard of the tail, an octave up, its lows
        // taken out, held under full scale, and fed back in - so each time round it climbs
        // another octave, and darkens and fades as it goes
        const float sh = shimmer.next();
        if (sh > 1.0e-4f)
        {
            float u = up.shifted(0.3f * heard);
            shimmerLow += shimmerLowA * (u - shimmerLow);
            u -= shimmerLow;
            fed = std::tanh(0.4f * sh * u);
        }
        else fed = 0.0f;

        x[i] = in * (1.0f + sent * (dry.next() - 1.0f)) + 0.3f * heard * wet.next();
    }
}

} // namespace pedal
