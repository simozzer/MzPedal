// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Pedal.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#if defined(__SSE__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP > 0)
 #include <xmmintrin.h>
 #define PEDAL_SSE 1
#endif

namespace pedal
{

namespace
{
    //
    // Numbers too small to matter - a reverb's tail, long after it has died away - flushed to
    // zero while the pedal runs, as some processors take a hundred times longer over them.
    //
    struct NoDenormals
    {
       #if defined(PEDAL_SSE)
        unsigned old = _mm_getcsr();
        NoDenormals() { _mm_setcsr(old | 0x8040); }   // flush-to-zero and denormals-are-zero
        ~NoDenormals() { _mm_setcsr(old); }
       #elif defined(__aarch64__)
        uint64_t old = 0;
        NoDenormals()
        {
            asm volatile("mrs %0, fpcr" : "=r"(old));
            asm volatile("msr fpcr, %0" : : "r"(old | (1ull << 24)));
        }
        ~NoDenormals() { asm volatile("msr fpcr, %0" : : "r"(old)); }
       #endif
    };
}

void Pedal::prepare(double sampleRate, int block)
{
    fs = sampleRate > 0.0 ? sampleRate : 48000.0;
    maxBlock = block > 0 ? block : 512;
    wet.assign((size_t) maxBlock, 0.0f);

    {
        const std::lock_guard<std::mutex> hold(settingsLock);
        current = wanted;
    }

    gate.prepare(fs, current.gate);
    comp.prepare(fs, current.comp);
    octave.prepare(fs, current.octave);
    wah.prepare(fs, current.wah);
    drive.prepare(fs, current.drive);
    crush.prepare(fs, current.crush);
    mod.prepare(fs, current.mod);
    delay.prepare(fs, current.delay);
    reverb.prepare(fs, current.reverb);
    level.prepare(fs, 0.02);
    level.reset(std::pow(10.0f, current.level / 20.0f));
    tuner.prepare(fs);
    metronome.prepare(fs);
    looper.prepare(fs);
    heardAll = tuning ? 0.0f : 1.0f;

    throughStep = (float) (1.0 / (0.005 * fs));
    through = current.bypass ? 0.0f : 1.0f;
    fresh = true;
}

void Pedal::setSettings(const Settings& s)
{
    {
        const std::lock_guard<std::mutex> hold(settingsLock);
        wanted = s;
    }
    fresh = true;
    ++changes;
}

Settings Pedal::settings() const
{
    const std::lock_guard<std::mutex> hold(settingsLock);
    return wanted;
}

void Pedal::process(const float* in, float* out, int n)
{
    const NoDenormals flushed;

    // the settings, if they have changed and nobody is in the middle of changing them
    if (fresh.load() && settingsLock.try_lock())
    {
        current = wanted;
        fresh = false;
        settingsLock.unlock();
    }

    for (int done = 0; done < n;)
    {
        const int len = std::min(n - done, maxBlock);
        std::copy(in + done, in + done + len, wet.begin());
        tuner.feed(wet.data(), len);
        run(wet.data(), len, current);

        // the bypass: the effects faded in or out, the guitar under them
        const float target = current.bypass ? 0.0f : 1.0f;
        for (int i = 0; i < len; ++i)
        {
            const float dry = in[done + i];
            through = target > through ? std::min(target, through + throughStep) : std::max(target, through - throughStep);
            out[done + i] = dry * (1.0f - through) + wet[(size_t) i] * through;   // exact at either end
        }

        // the loop over it, recorded from it; the clicks over that, not recorded; and all of it
        // silenced while tuning
        looper.process(out + done, len, current.loop, current.metro, metronome.toDownbeat());
        metronome.process(out + done, len, current.metro);
        const float all = tuning.load() ? 0.0f : 1.0f;
        for (int i = 0; i < len; ++i)
        {
            heardAll = all > heardAll ? std::min(all, heardAll + throughStep) : std::max(all, heardAll - throughStep);
            out[done + i] *= heardAll;
        }
        done += len;
    }
}

void Pedal::run(float* x, int n, const Settings& s)
{
    gate.process(x, n, s.gate);
    heard = gate.level();
    gateIsOpen = gate.open();

    comp.process(x, n, s.comp);
    octave.process(x, n, s.octave);
    wah.process(x, n, s.wah);
    drive.process(x, n, s.drive);
    crush.process(x, n, s.crush);
    mod.process(x, n, s.mod);
    delay.process(x, n, s.delay);
    reverb.process(x, n, s.reverb);

    level.set(std::pow(10.0f, std::clamp(s.level, -60.0f, 24.0f) / 20.0f));
    for (int i = 0; i < n; ++i) x[i] *= level.next();
}

} // namespace pedal
