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

            [&toggle] {
                auto c = toggle("metro", "the metronome: on, off or toggle (it always starts off)", [] (S& s) -> bool& { return s.metro.on; });
                c.saved = false;
                return c;
            }(),
            plain("metro-bpm", "its tempo, 30 to 300 beats a minute", 30, 300, [] (S& s) -> float& { return s.metro.bpm; }),
            { "metro-beats", "beats in a bar, 1 to 12: the first is accented (1, none)", 1, 12, {},
              [] (const S& s) { return s.metro.beats; },
              [] (S& s, float v) { s.metro.beats = (float) std::lround(v); } },
            plain("metro-level", "how loud it clicks, -40 to 0 dB", -40, 0, [] (S& s) -> float& { return s.metro.level; }),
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

    if (what == "bypass")
    {
        if (value == "on") s.bypass = true;
        else if (value == "off") s.bypass = false;
        else if (value.empty() || value == "toggle") s.bypass = ! s.bypass;
        else return "bypass: on, off or toggle";
        pedal.setSettings(s);
        return std::string("bypass ") + (s.bypass ? "on" : "off");
    }

    for (const auto& c : controls())
    {
        if (what != c.name) continue;
        if (value.empty()) return isEffect(c) ? group(c.name, s) : std::string(c.name) + " " + valueOf(c, s);

        if (! c.choices.empty())
        {
            float v = -1.0f;
            for (size_t i = 0; i < c.choices.size(); ++i)
                if (value == c.choices[i]) v = (float) i;
            if (v < 0.0f && value == "toggle" && isEffect(c)) v = c.get(s) > 0.5f ? 0.0f : 1.0f;
            if (v < 0.0f) return std::string(c.name) + ": " + c.help;
            c.set(s, v);
        }
        else
        {
            char* end = nullptr;
            const float v = std::strtof(value.c_str(), &end);
            if (end == value.c_str() || *end != '\0' || ! std::isfinite(v))
                return std::string(c.name) + ": " + c.help;
            c.set(s, std::clamp(v, c.lo, c.hi));
        }

        pedal.setSettings(s);
        return std::string(c.name) + " " + valueOf(c, s);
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
           "  bypass        on, off or toggle\n"
           "And:\n"
           "  show          everything\n"
           "  status        the sound card, the CPU it takes and any dropouts\n"
           "  save          save the settings now (they save themselves too)\n"
           "  quit";
    return out;
}

} // namespace pedal
