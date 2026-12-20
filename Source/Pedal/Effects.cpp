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
}

void Reverb::process(float* x, int n, const ReverbSettings& s)
{
    send.set(s.on ? 1.0f : 0.0f);
    const float mix = std::clamp(s.mix, 0.0f, 1.0f);
    dry.set(dryOf(mix));
    wet.set(wetOf(mix));
    dampA.set(reverbTone(s, fs));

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
        float v = pre.tap(predelay) * sent;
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

        x[i] = in * (1.0f + sent * (dry.next() - 1.0f)) + 0.3f * heard * wet.next();
    }
}

} // namespace pedal
