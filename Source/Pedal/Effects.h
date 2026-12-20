// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include <vector>

namespace pedal
{

//
// The pedal's four effects, in the order the guitar goes through them: drive, modulation,
// delay, reverb - with a noise gate before them all. Each is mono, works in place on a block, and takes its settings at the top of
// every block; anything that would click if it jumped - a gain, a mix, a delay time - glides.
//
// Each can be switched on and off on its own, without a click: the drive and the modulation
// fade out over 10 ms; the delay and the reverb stop taking the guitar in, and what they hold
// rings out, as a delay pedal's trails do.
//

struct GateSettings
{
    bool on = true;
    float threshold = -60.0f; // dB of full scale: the guitar quieter than this is shut out
    float release = 150.0f;   // ms: how long it takes to close once the guitar has gone
};

enum class DriveType { Overdrive, Distortion, Fuzz };
enum class ModType { Chorus, Flanger, Vibrato, Phaser };

struct DriveSettings
{
    bool on = true;
    DriveType type = DriveType::Overdrive;
    float gain = 0.35f;     // 0 to 1
    float tone = 0.5f;      // dark to bright, 0 to 1
    float level = 0.0f;     // dB
};

struct ModSettings
{
    bool on = false;
    ModType type = ModType::Chorus;
    float rate = 0.8f;      // Hz
    float depth = 0.5f;     // 0 to 1
    float feedback = 0.3f;  // the flanger's and the phaser's, 0 to 1
    float mix = 0.5f;       // 0 to 1; the vibrato is all wet
};

struct DelaySettings
{
    bool on = true;
    float time = 380.0f;    // ms
    float feedback = 0.35f; // 0 to 1: at 1 it runs away, but never past full scale
    float tone = 0.6f;      // the repeats, dark to bright
    float mix = 0.3f;
    float wobble = 0.2f;    // a tape's wow, 0 to 1
};

struct ReverbSettings
{
    bool on = true;
    float decay = 0.4f;     // 0 to 1: 0.3 s to 10 s
    float tone = 0.5f;      // dark to bright
    float mix = 0.25f;
    float predelay = 10.0f; // ms
};

namespace dsp
{
    // a value that glides to where it is set, over about `seconds`
    class Glide
    {
    public:
        void prepare(double fs, double seconds);
        void reset(float v) { value = target = v; }
        void set(float v) { target = v; }
        float next() { value += (target - value) * k; return value; }
        float get() const { return value; }

    private:
        float value = 0.0f, target = 0.0f, k = 1.0f;
    };

    // a ring of past samples, read back any distance, a fraction of a sample apart
    class Line
    {
    public:
        void prepare(int longest);
        void clear();
        void push(float x) { buffer[at] = x; at = (at + 1) & mask; }
        float tap(int d) const { return buffer[(at - (unsigned) d) & mask]; }   // d >= 1: the sample pushed d ago
        float read(float d) const;                                              // d >= 2, cubic between samples

    private:
        std::vector<float> buffer;
        unsigned mask = 0, at = 0;
    };
}

//
// A NOISE GATE, first, so that the hiss and whine the input picks up between notes are not
// driven up to a scream. It listens to the guitar through a low-pass - the noise is mostly high,
// the notes mostly low - opens at once on a note over the threshold, holds a moment, and closes
// over the release once the guitar falls 6 dB under it. Shut, nothing goes on; what the delay
// and the reverb hold still rings out after it.
//
class Gate
{
public:
    void prepare(double fs, const GateSettings&);
    void process(float* x, int n, const GateSettings&);

    float level() const;            // what it hears, dB of full scale: for a meter
    bool open() const { return isOpen; }

private:
    double fs = 48000.0;
    float keyA = 0.0f, key1 = 0.0f, key2 = 0.0f;   // the low-passes it listens through
    float env = 0.0f, envFall = 0.0f;              // the guitar's peak, falling away
    int hold = 0, holdFor = 0;
    bool isOpen = true;
    float gain = 1.0f, attackK = 0.0f;
    dsp::Glide through;
};

class Drive
{
public:
    void prepare(double fs, const DriveSettings&);
    void process(float* x, int n, const DriveSettings&);

private:
    double fs = 48000.0;
    float preA = 0.0f, preX = 0.0f, preY = 0.0f;   // the high-pass before the clipping
    double last = 0.0;                             // the clipper's last input
    float toneY = 0.0f, fizzY = 0.0f;              // the low-passes after it
    float dcX = 0.0f, dcY = 0.0f, dcA = 0.0f;      // and the DC an asymmetric clip leaves
    float fizzA = 0.0f;
    dsp::Glide gain, toneA, level, clean, through;
};

class Modulation
{
public:
    void prepare(double fs, const ModSettings&);
    void process(float* x, int n, const ModSettings&);

private:
    double fs = 48000.0;
    dsp::Line line;
    double phase = 0.0;
    float fed = 0.0f;                  // the last output, fed back
    float apX[6] {}, apY[6] {};        // the phaser's all-passes
    dsp::Glide depth, feedback, mix, through;
};

class Delay
{
public:
    void prepare(double fs, const DelaySettings&);
    void process(float* x, int n, const DelaySettings&);

private:
    double fs = 48000.0;
    dsp::Line line;
    float delay = 0.0f;                // in samples, gliding to the time set
    float glideK = 0.0f;
    double phase = 0.0;
    float lowY = 0.0f, highX = 0.0f, highY = 0.0f, highA = 0.0f;
    dsp::Glide send, dry, wet, feedback, toneA, wobble;
};

class Reverb
{
public:
    static constexpr int lines = 8, diffusers = 4;

    void prepare(double fs, const ReverbSettings&);
    void process(float* x, int n, const ReverbSettings&);

private:
    double fs = 48000.0;
    dsp::Line pre, diffuser[diffusers], line[lines];
    int diffuserLength[diffusers] {}, length[lines] {};
    float damp[lines] {};
    float lastDecay = -1.0f;
    float loss[lines] {};
    dsp::Glide send, dry, wet, dampA;
};

} // namespace pedal
