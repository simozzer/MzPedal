// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Commands.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <sstream>
#include <vector>

namespace pedal
{

namespace
{
    //
    // A control: its name, its range in the units it is typed in, and how those map to the
    // settings. One with choices takes a word, not a number.
    //
    struct Control
    {
        const char* name;
        const char* help;
        float lo, hi;
        std::vector<const char*> choices;   // none: a number
        std::function<float(const Settings&)> get;
        std::function<void(Settings&, float)> set;
        bool saved = true;                  // false: the pedal always starts with it as it was made
    };

    const std::vector<const char*> offOn = { "off", "on" };

    const std::vector<Control>& controls()
    {
        using S = Settings;

        // a percentage, kept as a fraction
        auto percent = [] (const char* name, const char* help, auto field)
        {
            return Control { name, help, 0, 100, {},
                             [field] (const S& s) { return field(const_cast<S&>(s)) * 100.0f; },
                             [field] (S& s, float v) { field(s) = v / 100.0f; } };
        };

        // a number kept as it is typed: ms, Hz or dB
        auto plain = [] (const char* name, const char* help, float lo, float hi, auto field)
        {
            return Control { name, help, lo, hi, {},
                             [field] (const S& s) { return field(const_cast<S&>(s)); },
                             [field] (S& s, float v) { field(s) = v; } };
        };

        // a switch: an effect on or off
        auto toggle = [] (const char* name, const char* help, auto field)
        {
            return Control { name, help, 0, 1, offOn,
                             [field] (const S& s) { return field(const_cast<S&>(s)) ? 1.0f : 0.0f; },
                             [field] (S& s, float v) { field(s) = v > 0.5f; } };
        };

        static const std::vector<Control> table = {
            toggle("gate", "the noise gate: on, off or toggle", [] (S& s) -> bool& { return s.gate.on; }),
            plain("gate-thresh", "the guitar quieter than this is shut out, -90 to -20 dB", -90, -20, [] (S& s) -> float& { return s.gate.threshold; }),
            plain("gate-release", "how long it takes to close, 20 to 1000 ms", 20, 1000, [] (S& s) -> float& { return s.gate.release; }),

            toggle("comp", "the compressor: on, off or toggle", [] (S& s) -> bool& { return s.comp.on; }),
            percent("comp-sustain", "how hard it squashes, 0 to 100: more evens the playing out further and holds notes longer", [] (S& s) -> float& { return s.comp.sustain; }),
            { "comp-attack", "fast, or slow: lets each pick's attack through before it clamps down", 0, 1, { "fast", "slow" },
              [] (const S& s) { return s.comp.slow ? 1.0f : 0.0f; },
              [] (S& s, float v) { s.comp.slow = v > 0.5f; } },
            plain("comp-level", "its output, to match it on and off, -12 to +12 dB", -12, 12, [] (S& s) -> float& { return s.comp.level; }),

            toggle("octave", "the octave: on, off or toggle", [] (S& s) -> bool& { return s.octave.on; }),
            { "octave-shift", "-2, -1, +1 or +2 octaves", 0, 3, { "-2", "-1", "+1", "+2" },
              [] (const S& s) { return (float) s.octave.shift; },
              [] (S& s, float v) { s.octave.shift = (int) std::lround(v); } },
            percent("octave-mix", "the guitar to all octave, 0 to 100: at 100, with -1, a bass", [] (S& s) -> float& { return s.octave.mix; }),

            toggle("wah", "the auto-wah: on, off or toggle", [] (S& s) -> bool& { return s.wah.on; }),
            percent("wah-sens", "how hard the playing must be to open it, 0 to 100: higher opens it sooner", [] (S& s) -> float& { return s.wah.sens; }),
            percent("wah-range", "how far up it sweeps, 0 to 100", [] (S& s) -> float& { return s.wah.range; }),
            percent("wah-res", "how sharp its peak is - how much it quacks - 0 to 100", [] (S& s) -> float& { return s.wah.res; }),

            toggle("drive", "the drive: on, off or toggle", [] (S& s) -> bool& { return s.drive.on; }),
            { "drive-type", "od, dist or fuzz: an overdrive, a distortion or a fuzz", 0, 2, { "od", "dist", "fuzz" },
              [] (const S& s) { return (float) s.drive.type; },
              [] (S& s, float v) { s.drive.type = (DriveType) std::lround(v); } },
            percent("drive-gain", "how hard it is driven, 0 to 100", [] (S& s) -> float& { return s.drive.gain; }),
            percent("drive-tone", "dark to bright, 0 to 100", [] (S& s) -> float& { return s.drive.tone; }),
            plain("drive-level", "its output, -24 to +12 dB", -24, 12, [] (S& s) -> float& { return s.drive.level; }),

            toggle("crush", "the bit crusher: on, off or toggle", [] (S& s) -> bool& { return s.crush.on; }),
            { "crush-bits", "2 to 16: fewer is grittier", 2, 16, {},
              [] (const S& s) { return s.crush.bits; },
              [] (S& s, float v) { s.crush.bits = (float) std::lround(v); } },
            plain("crush-rate", "the sample rate it is held down to, 0.5 to 48 kHz", 0.5f, 48, [] (S& s) -> float& { return s.crush.rate; }),
            percent("crush-mix", "the guitar to all crushed, 0 to 100", [] (S& s) -> float& { return s.crush.mix; }),

            toggle("mod", "the modulation: on, off or toggle", [] (S& s) -> bool& { return s.mod.on; }),
            { "mod-type", "chorus, flanger, vibrato or phaser", 0, 3, { "chorus", "flanger", "vibrato", "phaser" },
              [] (const S& s) { return (float) s.mod.type; },
              [] (S& s, float v) { s.mod.type = (ModType) std::lround(v); } },
            plain("mod-rate", "how fast it sweeps, 0.05 to 10 Hz", 0.05f, 10, [] (S& s) -> float& { return s.mod.rate; }),
            percent("mod-depth", "how far it sweeps, 0 to 100", [] (S& s) -> float& { return s.mod.depth; }),
            percent("mod-fdbk", "the flanger's and the phaser's feedback, 0 to 100", [] (S& s) -> float& { return s.mod.feedback; }),
            percent("mod-mix", "the guitar to all modulated, 0 to 100 (the vibrato is always all)", [] (S& s) -> float& { return s.mod.mix; }),

            toggle("delay", "the delay: on, off or toggle", [] (S& s) -> bool& { return s.delay.on; }),
            plain("delay-time", "20 to 2000 ms", 20, 2000, [] (S& s) -> float& { return s.delay.time; }),
            percent("delay-fdbk", "how many repeats, 0 to 100: at 100 they run away", [] (S& s) -> float& { return s.delay.feedback; }),
            percent("delay-tone", "the repeats, dark to bright, 0 to 100", [] (S& s) -> float& { return s.delay.tone; }),
            percent("delay-mix", "the guitar to all repeats, 0 to 100", [] (S& s) -> float& { return s.delay.mix; }),
            percent("delay-wobble", "a tape's wow, 0 to 100", [] (S& s) -> float& { return s.delay.wobble; }),

            toggle("reverb", "the reverb: on, off or toggle", [] (S& s) -> bool& { return s.reverb.on; }),
            percent("reverb-decay", "how long it rings, 0 (0.3 s) to 100 (10 s)", [] (S& s) -> float& { return s.reverb.decay; }),
            percent("reverb-tone", "dark to bright, 0 to 100", [] (S& s) -> float& { return s.reverb.tone; }),
            percent("reverb-mix", "the guitar to all reverb, 0 to 100", [] (S& s) -> float& { return s.reverb.mix; }),
            plain("reverb-pre", "the gap before it, 0 to 100 ms", 0, 100, [] (S& s) -> float& { return s.reverb.predelay; }),
            percent("reverb-shimmer", "its tail fed back an octave up, rising and glowing, 0 to 100", [] (S& s) -> float& { return s.reverb.shimmer; }),

            plain("level", "the pedal's output, -24 to +12 dB", -24, 12, [] (S& s) -> float& { return s.level; }),

            { "chain", "one: switching an effect on switches the others off (the gate and the compressor stay); full: every effect on its own", 0, 1, { "one", "full" },
              [] (const S& s) { return s.fullChain ? 1.0f : 0.0f; },
              [] (S& s, float v) { s.fullChain = v > 0.5f; } },

            [&toggle] {
                auto c = toggle("metro", "the metronome: on, off or toggle (it always starts off)", [] (S& s) -> bool& { return s.metro.on; });
                c.saved = false;
                return c;
            }(),
            plain("metro-bpm", "its tempo, 30 to 300 beats a minute", 30, 300, [] (S& s) -> float& { return s.metro.bpm; }),
            { "metro-beats", "beats in a bar, 1 to 12: the first is accented (1, none)", 1, 12, {},
              [] (const S& s) { return s.metro.beats; },
              [] (S& s, float v) { s.metro.beats = (float) std::lround(v); } },
            plain("metro-level", "how loud it clicks, or the drums play, -40 to 0 dB", -40, 0, [] (S& s) -> float& { return s.metro.level; }),
            [] {
                std::vector<const char*> names;
                for (const auto& d : drumStyles()) names.push_back(d.name);
                return Control { "metro-style", "what it plays: the click, or a drum machine style (each sets its own beats)", 0,
                                 (float) names.size() - 1, names,
                                 [] (const S& s) { return s.metro.style; },
                                 [] (S& s, float v) { s.metro.style = (float) std::lround(v); } };
            }(),
            plain("loop-level", "the looper's loop against the guitar, -24 to +6 dB", -24, 6, [] (S& s) -> float& { return s.loop.level; }),
            { "loop-count", "bars of clicks before the first recording, to start in time: 0 (none) to 4", 0, 4, {},
              [] (const S& s) { return s.loop.countIn; },
              [] (S& s, float v) { s.loop.countIn = (float) std::lround(v); } },
            { "loop-bars", "the first recording's length in bars, at the metronome's tempo and beats: 0 (free: DELAY ends it) to 16", 0, 16, {},
              [] (const S& s) { return s.loop.bars; },
              [] (S& s, float v) { s.loop.bars = (float) std::lround(v); } },
            { "loop-click", "the looper's click: only to count in, or always, through the loop too (it is never recorded)", 0, 1, { "count", "always" },
              [] (const S& s) { return s.loop.clickAlways ? 1.0f : 0.0f; },
              [] (S& s, float v) { s.loop.clickAlways = v > 0.5f; } },
        };
        return table;
    }

    std::string number(float v)
    {
        char text[32];
        std::snprintf(text, sizeof text, "%g", std::round(v * 100.0f) / 100.0f);
        return text;
    }

    std::string valueOf(const Control& c, const Settings& s)
    {
        const float v = c.get(s);
        if (c.choices.empty()) return number(v);
        const size_t i = (size_t) std::clamp((long) std::lround(v), 0L, (long) c.choices.size() - 1);
        return c.choices[i];
    }

    std::vector<std::string> words(const std::string& line)
    {
        std::vector<std::string> w;
        std::istringstream in(line.substr(0, line.find('#')));   // # starts a comment
        for (std::string s; in >> s;)
        {
            std::transform(s.begin(), s.end(), s.begin(), [] (unsigned char c) { return (char) std::tolower(c); });
            w.push_back(s);
        }
        return w;
    }

    // the looper as it is: "loop playing, 4.2 s"
    std::string loopShown(const Pedal& p)
    {
        static const char* const names[] = { "empty", "recording", "playing", "overdubbing", "stopped", "counting in" };
        const auto& l = p.loop();
        char text[64];
        std::snprintf(text, sizeof text, "loop %s, %.1f s", names[l.state()], l.seconds());
        return text;
    }

    bool isEffect(const Control& c) { return c.choices == offOn; }

    // an effect and all its controls, on one line: "delay on, time 380, fdbk 35, ..."
    std::string group(const std::string& effect, const Settings& s)
    {
        std::string out;
        const std::string prefix = effect + "-";
        for (const auto& c : controls())
        {
            const std::string name = c.name;
            if (name == effect) out = effect + " " + valueOf(c, s);
            else if (name.rfind(prefix, 0) == 0) out += ", " + name.substr(prefix.size()) + " " + valueOf(c, s);
        }
        return out;
    }
}

namespace
{
    // one control set from its typed value, held to its range: empty if it was set, else why not
    std::string setControl(const Control& c, Settings& s, const std::string& value)
    {
        if (! c.choices.empty())
        {
            float v = -1.0f;
            for (size_t i = 0; i < c.choices.size(); ++i)
                if (value == c.choices[i]) v = (float) i;
            if (v < 0.0f && value == "toggle" && isEffect(c)) v = c.get(s) > 0.5f ? 0.0f : 1.0f;
            if (v < 0.0f) return std::string(c.name) + ": " + c.help;
            c.set(s, v);
            return {};
        }
        char* end = nullptr;
        const float v = std::strtof(value.c_str(), &end);
        if (end == value.c_str() || *end != '\0' || ! std::isfinite(v))
            return std::string(c.name) + ": " + c.help;
        c.set(s, std::clamp(v, c.lo, c.hi));
        return {};
    }

    // what a preset sets: the effects, and nothing else
    bool presetSets(const std::string& name)
    {
        for (const std::string e : { "comp", "octave", "wah", "drive", "crush", "mod", "delay", "reverb" })
            if (name == e || name.rfind(e + "-", 0) == 0) return true;
        return false;
    }

    std::string effectsOf(const Settings& s)
    {
        std::string out;
        for (const auto& c : controls())
            if (presetSets(c.name)) out += valueOf(c, s) + " ";
        return out;
    }

    // the effects one at a time, in the chain's "one": all but the gate and the compressor
    const char* const oneAtATime[] = { "octave", "wah", "drive", "crush", "mod", "delay", "reverb" };

    bool isOneAtATime(const std::string& name)
    {
        for (const std::string e : oneAtATime)
            if (name == e) return true;
        return false;
    }

    // the others off, but for the one just switched on
    void othersOff(Settings& s, const std::string& kept)
    {
        for (const auto& c : controls())
            if (isOneAtATime(c.name) && c.name != kept) c.set(s, 0.0f);
    }

    // the compressor and every effect as they were made - the compressor on, the rest off
    void effectsOff(Settings& s)
    {
        const Settings made;
        s.comp = made.comp;
        s.octave = made.octave;
        s.wah = made.wah;
        s.drive = made.drive;
        s.crush = made.crush;
        s.mod = made.mod;
        s.delay = made.delay;
        s.reverb = made.reverb;
        s.octave.on = s.wah.on = s.drive.on = s.crush.on = s.mod.on = s.delay.on = s.reverb.on = false;
    }

    //
    // The presets, as the manual's "Twelve sounds to start from": each the commands that make it,
    // over every effect off.
    //
    struct Preset { const char* name; const char* lines; };

    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> list = {
            { "bass guitar", "octave on|octave-shift -1|octave-mix 100" },
            { "synth bass", "octave on|octave-shift -1|octave-mix 100|wah on|wah-sens 65|wah-range 50|wah-res 70|"
                            "drive on|drive-type od|drive-gain 20|drive-tone 40|drive-level 3" },
            { "12-string", "octave on|octave-shift +1|octave-mix 40|drive on|drive-type od|drive-gain 5|drive-tone 65|drive-level 5|mod on|mod-type chorus|mod-depth 30|mod-rate 0.6|mod-mix 35|"
                           "reverb on|reverb-mix 30|reverb-decay 40" },
            { "rock lead", "drive on|drive-type od|drive-gain 65|drive-tone 55|drive-level -6|"
                           "delay on|delay-time 380|delay-fdbk 30|delay-mix 25|delay-tone 50|reverb on|reverb-mix 20|reverb-decay 40" },
            { "slap-back", "comp on|comp-sustain 55|comp-attack slow|comp-level -6|drive on|drive-type od|drive-gain 20|drive-tone 60|"
                           "delay on|delay-time 110|delay-fdbk 10|delay-mix 40|delay-wobble 30|reverb on|reverb-mix 15|reverb-decay 20" },
            { "shimmer pad", "mod on|mod-type chorus|mod-depth 40|mod-rate 0.3|mod-mix 40|"
                             "delay on|delay-time 450|delay-fdbk 45|delay-mix 25|delay-tone 35|"
                             "reverb on|reverb-mix 35|reverb-decay 85|reverb-pre 30|reverb-shimmer 50" },
            { "octave fuzz", "octave on|octave-shift +1|octave-mix 50|drive on|drive-type fuzz|drive-gain 70|drive-tone 45|drive-level -11|"
                             "reverb on|reverb-mix 20" },
            { "funk wah", "comp on|comp-sustain 45|comp-attack fast|wah on|wah-sens 55|wah-range 70|wah-res 60|drive on|drive-type od|drive-gain 10|drive-tone 60|drive-level 6|"
                          "mod on|mod-type phaser|mod-depth 30|mod-rate 0.4|mod-fdbk 20|mod-mix 30|reverb on|reverb-mix 10" },
            { "eight-bit", "drive on|drive-type fuzz|drive-gain 60|drive-tone 60|drive-level -11|crush on|crush-bits 4|crush-rate 8|crush-mix 100|"
                           "delay on|delay-time 150|delay-fdbk 25|delay-mix 25" },
            { "broken radio", "crush on|crush-bits 6|crush-rate 3|crush-mix 70|drive on|drive-type od|drive-gain 30|drive-tone 80|"
                              "mod on|mod-type vibrato|mod-depth 25|mod-rate 5" },
            { "jet flanger", "drive on|drive-type dist|drive-gain 55|drive-tone 50|drive-level -5|"
                             "mod on|mod-type flanger|mod-depth 80|mod-rate 0.15|mod-fdbk 70|mod-mix 50|reverb on|reverb-mix 15" },
            { "runaway echo", "delay on|delay-time 300|delay-fdbk 90|delay-mix 25|delay-tone 40|delay-wobble 40|"
                              "reverb on|reverb-mix 30|reverb-decay 60" },
        };
        return list;
    }
}

std::vector<std::string> Commands::presetNames()
{
    std::vector<std::string> names;
    for (const auto& p : presets()) names.push_back(p.name);
    return names;
}

int Commands::presetPlaying() const
{
    const std::lock_guard<std::mutex> hold(running);
    return presetIndex != noPreset && effectsOf(pedal.settings()) == presetSound ? presetIndex : noPreset;
}

void Commands::startSimple()
{
    const std::lock_guard<std::mutex> hold(running);
    Settings s = pedal.settings();
    before = s;                 // the last sound, for MY SOUND ("preset back")
    haveBefore = true;
    effectsOff(s);              // the gate as it was, the compressor as made, the rest off ...
    s.reverb.on = true;         // ... but the reverb: the sound the pedal is made with
    s.fullChain = false;
    pedal.setSettings(s);
    presetIndex = noPreset;
    presetSound = effectsOf(s); // kept as the last sound until it is changed, like a preset's
    fromStart = true;
}

bool Commands::presetCanGoBack() const
{
    const std::lock_guard<std::mutex> hold(running);
    return haveBefore;
}

std::string Commands::run(const std::string& line)
{
    const auto w = words(line);
    if (w.empty()) return {};
    const std::lock_guard<std::mutex> hold(running);
    const std::string& what = w[0];
    const std::string value = w.size() > 1 ? w[1] : std::string();

    if (what == "help") return help();

    Settings s = pedal.settings();

    if (what == "show")
    {
        std::string out;
        for (const auto& c : controls())
            if (isEffect(c)) out += group(c.name, s) + "\n";
        out += "level " + number(s.level) + "\n";
        out += std::string("chain ") + (s.fullChain ? "full" : "one") + "\n";
        out += loopShown(pedal) + "\n";
        out += std::string("bypass ") + (s.bypass ? "on" : "off");
        return out;
    }

    if (what == "loop")
    {
        if (value == "press") pedal.loopPress();
        else if (value == "stop" || value == "play") pedal.loopStopOrPlay();
        else if (value == "clear") pedal.loopClear();
        else if (! value.empty()) return "loop: press (record, play, overdub, play), stop, play or clear";
        return value.empty() ? loopShown(pedal) : "loop " + value;   // done at the top of the next block
    }

    if (what == "drums")   // the metronome, as the drum machine: drums rock, drums off
    {
        const auto& styles = drumStyles();
        if (value == "off" || value == "stop") s.metro.on = false;
        else if (value.empty()) {}
        else
        {
            int found = -1;
            for (size_t i = 1; i < styles.size(); ++i)
                if (value == styles[i].name) found = (int) i;
            if (found < 0 && value != "on" && value != "start")
            {
                std::string out = "drums: on, off, or a style -";
                for (size_t i = 1; i < styles.size(); ++i) out += std::string(" ") + styles[i].name;
                return out;
            }
            if (found > 0) s.metro.style = (float) found;
            else if (std::lround(s.metro.style) == 0) s.metro.style = 1.0f;   // on, from the click: the first style
            s.metro.on = true;
        }
        pedal.setSettings(s);
        const int style = std::clamp((int) std::lround(s.metro.style), 0, (int) styles.size() - 1);
        return std::string("drums ") + (s.metro.on && style > 0 ? styles[(size_t) style].name : "off")
               + ", " + number(s.metro.bpm) + " bpm";
    }

    if (what == "bypass")
    {
        if (value == "on") s.bypass = true;
        else if (value == "off") s.bypass = false;
        else if (value.empty() || value == "toggle") s.bypass = ! s.bypass;
        else return "bypass: on, off or toggle";
        pedal.setSettings(s);
        return std::string("bypass ") + (s.bypass ? "on" : "off");
    }

    if (what == "preset")
    {
        const auto& list = presets();
        if (value.empty())
        {
            std::string out = "presets: 0 default (every effect off but the gate and compressor),";
            for (size_t i = 0; i < list.size(); ++i) out += " " + std::to_string(i + 1) + " " + list[i].name + ",";
            return out + " and back, to the sound before them";
        }
        if (value == "back")
        {
            if (! haveBefore) return "preset back: no preset has been chosen";
            const Settings& was = before;
            s.fullChain = was.fullChain;
            s.comp = was.comp; s.octave = was.octave; s.wah = was.wah; s.drive = was.drive; s.crush = was.crush;
            s.mod = was.mod; s.delay = was.delay; s.reverb = was.reverb;
            pedal.setSettings(s);
            haveBefore = false;
            fromStart = false;
            presetIndex = noPreset;
            return "preset back: the sound before the presets";
        }
        char* end = nullptr;
        const bool byName = value == "default";
        const long n = byName ? 0 : std::strtol(value.c_str(), &end, 10);
        if (! byName && (end == value.c_str() || *end != '\0' || n < 0 || n > (long) list.size()))
            return "preset: 0 or default (the gate and compressor only), 1 to " + std::to_string(list.size())
                   + ", or back (preset alone lists them)";

        // the sound as it is, kept to go back to - unless it is a preset's, as that set it
        if (! haveBefore || (presetIndex == noPreset && ! fromStart) || effectsOf(s) != presetSound)
        {
            before = s;
            haveBefore = true;
        }
        effectsOff(s);
        const std::string rest = n > 0 ? list[(size_t) n - 1].lines : "";   // the default: nothing more
        int bad = 0;
        for (size_t at = 0; ! rest.empty() && at <= rest.size();)
        {
            const size_t bar = std::min(rest.find('|', at), rest.size());
            const auto w = words(rest.substr(at, bar - at));
            at = bar + 1;
            bool set = false;
            if (w.size() == 2)
                for (const auto& c : controls())
                    if (w[0] == c.name) set = setControl(c, s, w[1]).empty();
            if (! set) ++bad;
        }
        pedal.setSettings(s);   // all at once
        presetSound = effectsOf(s);
        presetIndex = (int) n;
        fromStart = false;
        return "preset " + std::to_string(n) + ": " + (n > 0 ? std::string(list[(size_t) n - 1].name) : "default")
               + (bad > 0 ? " (" + std::to_string(bad) + " of its lines would not set)" : std::string());
    }

    for (const auto& c : controls())
    {
        if (what != c.name) continue;
        if (value.empty()) return isEffect(c) ? group(c.name, s) : std::string(c.name) + " " + valueOf(c, s);
        const bool wasOn = c.get(s) > 0.5f;
        const std::string wrong = setControl(c, s, value);
        if (! wrong.empty()) return wrong;
        std::string also;
        if (! s.fullChain && ! loading && isOneAtATime(c.name) && ! wasOn && c.get(s) > 0.5f)
        {
            for (const std::string e : oneAtATime)
                if (e != c.name)
                    for (const auto& o : controls())
                        if (o.name == e && o.get(s) > 0.5f) also += (also.empty() ? " (" : ", ") + e + " off";
            othersOff(s, c.name);
            if (! also.empty()) also += ": the chain is one at a time)";
        }
        pedal.setSettings(s);
        return std::string(c.name) + " " + valueOf(c, s) + also;
    }

    return "no such command: " + what + " (help lists them)";
}

std::string Commands::get(const std::string& control) const
{
    const Settings s = pedal.settings();
    if (control == "bypass") return s.bypass ? "on" : "off";
    for (const auto& c : controls())
        if (control == c.name) return valueOf(c, s);
    return {};
}

std::vector<std::string> Commands::choices(const std::string& control)
{
    for (const auto& c : controls())
        if (control == c.name) return { c.choices.begin(), c.choices.end() };
    return {};
}

std::string Commands::save() const
{
    const Settings s = pedal.settings();
    std::string out = "# MzPedal's settings: each line a command, as typed at the pedal\n";
    for (const auto& c : controls())
        if (c.saved) out += std::string(c.name) + " " + valueOf(c, s) + "\n";
    out += std::string("bypass ") + (s.bypass ? "on" : "off") + "\n";
    return out;
}

int Commands::load(const std::string& text)
{
    // the settings as they were saved, every effect that was on: the chain's "one" is for switching
    loading = true;
    struct Done { bool& b; ~Done() { b = false; } } done { loading };
    int failed = 0;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);)
    {
        const auto w = words(line);
        if (w.empty()) continue;
        const std::string reply = run(line);
        if (reply.rfind("no such", 0) == 0 || reply.find(": ") != std::string::npos) ++failed;
    }
    return failed;
}

std::string Commands::help()
{
    std::string out = "Each control, then a value - or alone, to show it (an effect's name shows all of it):\n";
    for (const auto& c : controls())
    {
        char line[200];
        std::snprintf(line, sizeof line, "  %-13s %s\n", c.name, c.help);
        out += line;
    }
    out += "  loop          press (record, play, overdub, play), stop, play or clear\n"
           "  preset        1 to 12: a whole sound, every effect set (alone, it lists them); 0 or default,\n"
           "                every effect off but the gate and compressor; back, to the sound before\n"
           "  bypass        on, off or toggle\n"
           "  drums         a style (rock, disco, funk, shuffle, swing, reggae, bossa, rhumba, samba,\n"
           "                waltz, slow-rock, country), on or off: the metronome as a drum machine\n"
           "And:\n"
           "  show          everything\n"
           "  status        the sound card, the CPU it takes and any dropouts\n"
           "  save          save the settings now (they save themselves too)\n"
           "  quit";
    return out;
}

} // namespace pedal
