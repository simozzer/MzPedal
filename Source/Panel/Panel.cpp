// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Panel.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace panel
{

namespace
{
    constexpr Ms knobShowsFor = 1500;     // a knob's value on the screen after it moves
    constexpr Ms messageShowsFor = 1200;  // a footswitch's
    constexpr Ms backHomeAfter = 10000;   // the menu, left alone
    constexpr Ms fastTurn = 60;           // clicks closer than this move a number further
    constexpr Ms holdFor = 600;           // the encoder held this long is a hold, not a push
    constexpr Ms clearAfter = 1000;       // DELAY held this long in the looper clears it
    constexpr int loopRows = 5;           // the looper's setup: COUNT IN, LENGTH, TEMPO, BEATS, CLICK
    constexpr Ms tapsApart = 2000;        // a tap longer than this after the last starts again
    constexpr Ms tunerKeeps = 400;        // a note still shown this long after it was last heard

    // the modes the encoder's hold reaches
    const char* const modeNames[] = { "TUNER", "METRONOME", "DRUMS", "LOOPER", "OCTAVE", "PRESETS" };
    enum ModeIndex { TunerAt, MetronomeAt, DrumsAt, LooperAt, OctaveAt, PresetsAt };
    constexpr int drumRows = 3;           // the drums: STYLE, TEMPO, LEVEL
    constexpr int modeCount = (int) (sizeof modeNames / sizeof modeNames[0]);

    const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

    std::string number(float v)
    {
        char text[32];
        std::snprintf(text, sizeof text, "%g", std::round(v * 100.0f) / 100.0f);
        return text;
    }

    std::string upper(std::string s)
    {
        for (auto& c : s) c = (char) std::toupper((unsigned char) c);
        return s;
    }
}

const Panel::Knob Panel::knobs[8] = {
    { "GAIN",    "drive-gain", 3, Knob::Percent },
    { "TONE",    "drive-tone", 2, Knob::Percent },
    { "MOD",     "mod-depth",  1, Knob::Percent },
    { "LEVEL",   "level",      0, Knob::Level },
    { "TIME",    "delay-time", 7, Knob::Time },
    { "REPEATS", "delay-fdbk", 6, Knob::Percent },
    { "DELAY",   "delay-mix",  5, Knob::Percent },
    { "REVERB",  "reverb-mix", 4, Knob::Percent },
};

// what the encoder reaches: everything the knobs do not
const Panel::Item Panel::items[] = {
    { "CHAIN",        "chain",        Item::Choice, 0,     "" },   // one effect at a time, or the full chain
    { "WAH",          "wah",          Item::Toggle, 0,     "" },
    { "WAH SENS",     "wah-sens",     Item::Number, 1,     "%" },
    { "WAH RANGE",    "wah-range",    Item::Number, 1,     "%" },
    { "WAH RES",      "wah-res",      Item::Number, 1,     "%" },
    { "DRIVE",        "drive",        Item::Toggle, 0,     "" },
    { "DRIVE TYPE",   "drive-type",   Item::Choice, 0,     "" },
    { "DRIVE LEVEL",  "drive-level",  Item::Number, 0.5f,  "DB" },
    { "CRUSH",        "crush",        Item::Toggle, 0,     "" },
    { "CRUSH BITS",   "crush-bits",   Item::Number, 1,     "" },
    { "CRUSH RATE",   "crush-rate",   Item::Number, 0.5f,  "KHZ" },
    { "CRUSH MIX",    "crush-mix",    Item::Number, 1,     "%" },
    { "MOD",          "mod",          Item::Toggle, 0,     "" },
    { "MOD TYPE",     "mod-type",     Item::Choice, 0,     "" },
    { "MOD RATE",     "mod-rate",     Item::Number, 0.05f, "HZ" },
    { "MOD FDBK",     "mod-fdbk",     Item::Number, 1,     "%" },
    { "MOD MIX",      "mod-mix",      Item::Number, 1,     "%" },
    { "DELAY",        "delay",        Item::Toggle, 0,     "" },
    { "DELAY TONE",   "delay-tone",   Item::Number, 1,     "%" },
    { "DELAY WOBBLE", "delay-wobble", Item::Number, 1,     "%" },
    { "REVERB",       "reverb",       Item::Toggle, 0,     "" },
    { "REVERB DECAY", "reverb-decay", Item::Number, 1,     "%" },
    { "REVERB TONE",  "reverb-tone",  Item::Number, 1,     "%" },
    { "REVERB PRE",   "reverb-pre",   Item::Number, 1,     "MS" },
    { "SHIMMER",      "reverb-shimmer", Item::Number, 1,   "%" },
    { "GATE",         "gate",         Item::Toggle, 0,     "" },
    { "GATE THRESH",  "gate-thresh",  Item::Number, 1,     "DB" },
    { "GATE RELEASE", "gate-release", Item::Number, 10,    "MS" },
    { "COMP",         "comp",         Item::Toggle, 0,     "" },
    { "COMP SUSTAIN", "comp-sustain", Item::Number, 1,     "%" },
    { "COMP ATTACK",  "comp-attack",  Item::Choice, 0,     "" },
    { "COMP LEVEL",   "comp-level",   Item::Number, 0.5f,  "DB" },
    { "CLICK BEATS",  "metro-beats",  Item::Number, 1,     "" },
    { "CLICK LEVEL",  "metro-level",  Item::Number, 1,     "DB" },
};
const int Panel::itemCount = (int) (sizeof items / sizeof items[0]);

std::string Panel::knobValue(int index, int raw)
{
    const float x = std::clamp(raw, 0, 255) / 255.0f;
    switch (knobs[index].taper)
    {
        case Knob::Level: return number(std::round((-24.0f + 36.0f * x) * 2.0f) / 2.0f);    // -24 to +12 dB, by halves
        case Knob::Time:  return number(std::round(20.0f * std::pow(100.0f, x)));           // 20 ms to 2 s, evenly by ear
        case Knob::Percent: break;
    }
    return number(std::round(x * 100.0f));
}

void Panel::send(const std::string& control, const std::string& value)
{
    commands.run(control + " " + value);
}

//============================================================================== what comes in

void Panel::knob(int index, int raw, Ms now)
{
    if (index < 0 || index >= 8) return;
    auto& k = knobState[index];
    raw = std::clamp(raw, 0, 255);

    // the first reading sets it, quietly: the knobs are where they are, whatever was saved
    if (! k.seen)
    {
        k.seen = true;
        k.smooth = (float) raw;
        k.sent = raw;
        send(knobs[index].control, knobValue(index, raw));
        return;
    }

    // smoothed, and sent only for a real move - a reading a count either way is noise - or for
    // reaching either end, so each end is always reached
    k.smooth += ((float) raw - k.smooth) * 0.35f;
    const int r = (int) std::lround(k.smooth);
    const bool atEnd = (r == 0 || r == 255) && r != k.sent;
    if (std::abs(r - k.sent) < 2 && ! atEnd) return;

    k.sent = r;
    send(knobs[index].control, knobValue(index, r));
    knobShown = index;
    knobUntil = now + knobShowsFor;
}

void Panel::turn(int detents, Ms now)
{
    if (detents == 0) return;
    const int fast = now - lastTurn < fastTurn ? 4 : 1;
    lastTurn = now;
    lastInput = now;
    knobUntil = 0;
    messageUntil = 0;

    switch (mode)
    {
        case Mode::Home: mode = Mode::Menu; break;   // the first turn shows the menu where it was left
        case Mode::Menu: selected = ((selected + detents) % itemCount + itemCount) % itemCount; break;
        case Mode::Edit: change(items[selected], detents, fast); break;
        case Mode::Modes: modeSelected = std::clamp(modeSelected + detents, 0, modeCount - 1); break;
        case Mode::Tuner: break;
        case Mode::Metronome:
        {
            const float bpm = std::strtof(commands.get("metro-bpm").c_str(), nullptr);
            send("metro-bpm", number(std::round(bpm) + (float) (detents * fast)));
            break;
        }
        case Mode::Drums:
        {
            if (drumRow == 0)   // the styles, the click not among them
            {
                const auto styles = commands.choices("metro-style");
                const auto at = std::find(styles.begin(), styles.end(), commands.get("metro-style"));
                const int i = at == styles.end() ? 1 : (int) (at - styles.begin());
                const int n = (int) styles.size() - 1;
                send("metro-style", styles[(size_t) (1 + ((i - 1 + detents) % n + n) % n)]);
            }
            else
            {
                const char* control = drumRow == 1 ? "metro-bpm" : "metro-level";
                const float v = std::strtof(commands.get(control).c_str(), nullptr);
                send(control, number(std::round(v) + (float) (drumRow == 1 ? detents * fast : detents)));
            }
            break;
        }
        case Mode::Looper:
        {
            if (pedal.loop().state() != pedal::Looper::Empty)
            {
                const float db = std::strtof(commands.get("loop-level").c_str(), nullptr);
                send("loop-level", number(std::round(db) + (float) detents));
                break;
            }
            // empty, its setup: the row being turned
            auto bump = [&] (const char* control, int by)
            {
                const float v = std::strtof(commands.get(control).c_str(), nullptr);
                send(control, number(std::round(v) + (float) by));   // the pedal holds it to its range
            };
            switch (loopRow)
            {
                case 0: bump("loop-count", detents); break;
                case 1: bump("loop-bars", detents); break;
                case 2: bump("metro-bpm", detents * fast); break;
                case 3: bump("metro-beats", detents); break;
                default: send("loop-click", detents > 0 ? "always" : "count"); break;
            }
            break;
        }
        case Mode::Octave:   // -2, -1, +1, +2: clockwise up
        {
            const auto shifts = commands.choices("octave-shift");
            const auto at = std::find(shifts.begin(), shifts.end(), commands.get("octave-shift"));
            const int i = at == shifts.end() ? 1 : (int) (at - shifts.begin());
            send("octave-shift", shifts[(size_t) std::clamp(i + detents, 0, (int) shifts.size() - 1)]);
            break;
        }
        case Mode::Presets:
            presetRow = std::clamp(presetRow + detents, 0, (int) pedal::Commands::presetNames().size() + 1);
            break;
    }
}

void Panel::push(Ms now)
{
    lastInput = now;
    knobUntil = 0;
    messageUntil = 0;

    switch (mode)
    {
        case Mode::Home: mode = Mode::Menu; break;
        case Mode::Menu:
            if (items[selected].kind == Item::Toggle) send(items[selected].control, "toggle");
            else mode = Mode::Edit;
            break;
        case Mode::Edit: mode = Mode::Menu; break;
        case Mode::Modes: enter(modeSelected); break;
        case Mode::Tuner: leave(); break;
        case Mode::Metronome: send("metro", "toggle"); break;
        case Mode::Drums: drumRow = (drumRow + 1) % drumRows; break;
        case Mode::Looper:   // empty, the next row of its setup; else stop, or play from the top
            if (pedal.loop().state() == pedal::Looper::Empty) loopRow = (loopRow + 1) % loopRows;
            else pedal.loopStopOrPlay();
            break;
        case Mode::Octave:   // the octave alone - a bass, going down - or with the guitar
            send("octave-mix", std::atoi(commands.get("octave-mix").c_str()) >= 75 ? "50" : "100");
            break;
        case Mode::Presets:   // the one picked, all at once; or the sound before them
        {
            // the rows: MY SOUND, DEFAULT (preset 0), then presets 1 on
            if (presetRow > 0) commands.run("preset " + std::to_string(presetRow - 1));
            else if (commands.presetCanGoBack()) commands.run("preset back");
            else break;
            message = presetRow == 0 ? std::string("MY SOUND")
                    : presetRow == 1 ? std::string("DEFAULT")
                    : upper(pedal::Commands::presetNames()[(size_t) presetRow - 2]);
            messageUntil = now + messageShowsFor;
            break;
        }
    }
}

void Panel::hold(Ms now)
{
    lastInput = now;
    knobUntil = 0;
    messageUntil = 0;

    switch (mode)
    {
        case Mode::Home:
        case Mode::Menu:
        case Mode::Edit: mode = Mode::Modes; break;
        case Mode::Modes:
        case Mode::Tuner:
        case Mode::Metronome:
        case Mode::Drums:
        case Mode::Looper:
        case Mode::Octave:
        case Mode::Presets: leave(); break;
    }
}

void Panel::encoderButton(bool down, Ms now)
{
    if (down && ! buttonDown) { buttonSince = now; buttonHeld = false; }
    if (down && ! buttonHeld && now - buttonSince >= holdFor) { buttonHeld = true; hold(now); }
    if (! down && buttonDown && ! buttonHeld) push(now);
    buttonDown = down;
}

void Panel::delayButton(bool down, Ms now)
{
    if (down && ! delayDown) { delaySince = now; delayHeld = false; delaySwitch(now); }   // at once: a looper must be on time
    if (down && ! delayHeld && now - delaySince >= clearAfter && mode == Mode::Looper)
    {
        delayHeld = true;
        pedal.loopClear();
        message = "CLEARED";
        messageUntil = now + messageShowsFor;
    }
    delayDown = down;
}

void Panel::enter(int index)
{
    if (index == TunerAt)
    {
        pedal.setTuning(true);
        tunerNote = -1;
        tunerHeard = -100000;
        mode = Mode::Tuner;
    }
    else if (index == MetronomeAt)
    {
        tapCount = 0;
        if (commands.get("metro-style") != "click")   // the drums were playing: now the click, stopped
        {
            send("metro", "off");
            send("metro-style", "click");
        }
        mode = Mode::Metronome;
    }
    else if (index == DrumsAt)
    {
        drumRow = 0;
        if (commands.get("metro-style") == "click")   // a style, and stopped: DELAY starts it
        {
            send("metro", "off");
            send("metro-style", "rock");
        }
        mode = Mode::Drums;
    }
    else if (index == LooperAt)
    {
        loopRow = 0;
        mode = Mode::Looper;
    }
    else if (index == OctaveAt) mode = Mode::Octave;
    else
    {
        presetRow = commands.presetPlaying() + 1;   // where it was left, or DEFAULT (noPreset is -1)
        if (presetRow < 1) presetRow = 1;
        mode = Mode::Presets;
    }
}

void Panel::leave()
{
    if (mode == Mode::Tuner) pedal.setTuning(false);
    if (mode == Mode::Metronome && commands.get("metro") == "on") send("metro", "off");
    if (mode == Mode::Looper)
    {
        const auto state = pedal.loop().state();
        if (state == pedal::Looper::Recording || state == pedal::Looper::Playing || state == pedal::Looper::Overdubbing
            || state == pedal::Looper::CountingIn)
            pedal.loopStopOrPlay();   // stopped, the loop kept for next time; or a count called off
    }
    mode = Mode::Home;
}

void Panel::onSwitch(Ms now)
{
    commands.run("bypass toggle");
    message = pedal.settings().bypass ? "BYPASS" : "PEDAL ON";
    messageUntil = now + messageShowsFor;
}

void Panel::delaySwitch(Ms now)
{
    if (mode == Mode::Metronome)
    {
        tap(now);
        return;
    }
    if (mode == Mode::Drums)
    {
        lastInput = now;
        send("metro", "toggle");
        return;
    }
    if (mode == Mode::Looper)
    {
        lastInput = now;
        pedal.loopPress();
        return;
    }
    if (mode == Mode::Octave)   // the footswitch for it, so it can come in mid-song
    {
        lastInput = now;
        commands.run("octave toggle");
        return;
    }
    commands.run("delay toggle");
    message = pedal.settings().delay.on ? "DELAY ON" : "DELAY OFF";
    messageUntil = now + messageShowsFor;
}

//
// The tempo from the last few taps, each within two seconds of the one before; and the click
// put on the tap, and started if it was not going.
//
void Panel::tap(Ms now)
{
    lastInput = now;
    if (tapCount > 0 && now - taps[tapCount - 1] > tapsApart) tapCount = 0;
    if (tapCount == 5)
    {
        std::copy(taps + 1, taps + 5, taps);
        tapCount = 4;
    }
    taps[tapCount++] = now;
    if (tapCount < 2) return;

    const double apart = (double) (taps[tapCount - 1] - taps[0]) / (tapCount - 1);
    send("metro-bpm", number((float) std::round(60000.0 / apart)));
    if (commands.get("metro") != "on") send("metro", "on");
    pedal.syncBeat();
}

void Panel::change(const Item& item, int detents, int fast)
{
    switch (item.kind)
    {
        case Item::Toggle:
            send(item.control, "toggle");
            break;

        case Item::Choice:
        {
            const auto words = pedal::Commands::choices(item.control);
            if (words.empty()) break;
            const auto at = std::find(words.begin(), words.end(), commands.get(item.control));
            const int n = (int) words.size(), i = at == words.end() ? 0 : (int) (at - words.begin());
            send(item.control, words[(size_t) (((i + detents) % n + n) % n)]);
            break;
        }

        case Item::Number:
        {
            const float v = std::strtof(commands.get(item.control).c_str(), nullptr);
            send(item.control, number(v + item.step * (float) (detents * fast)));   // the pedal holds it to its range
            break;
        }
    }
}

//============================================================================== what goes out

bool Panel::moving() const
{
    return mode == Mode::Tuner || mode == Mode::Metronome || mode == Mode::Drums || mode == Mode::Looper
        || (mode == Mode::Edit && std::string(items[selected].control) == "gate-thresh");
}

// the relay holds the Pi in while the tuner listens, the metronome clicks or the looper is in use,
// even bypassed: the soft bypass then passes the guitar through clean
bool Panel::relay() const
{
    const auto s = pedal.settings();
    const auto loop = pedal.loop().state();
    const bool looping = loop != pedal::Looper::Empty && loop != pedal::Looper::Stopped;
    return ! s.bypass || mode == Mode::Tuner || s.metro.on || looping;
}

bool Panel::delayLed() const
{
    if (mode == Mode::Metronome || mode == Mode::Drums) return pedal.clicked();   // in the metronome and the drums it flashes the beat
    if (mode == Mode::Looper)                                // in the looper, lit while it records
    {
        const auto state = pedal.loop().state();
        if (state == pedal::Looper::CountingIn) return pedal.loop().clicked();   // counting in, it flashes the beat
        return state == pedal::Looper::Recording || state == pedal::Looper::Overdubbing;
    }
    if (mode == Mode::Octave) return pedal.settings().octave.on;   // in the octave, lit while it is on
    return pedal.settings().delay.on;
}

std::string Panel::shown(const Item& item) const
{
    return upper(commands.get(item.control)) + item.unit;
}

void Panel::draw(Screen& s, Ms now)
{
    s.clear();

    if (now < messageUntil)
    {
        s.centred(24, message, 2);
        return;
    }

    if (knobShown >= 0 && now < knobUntil)
    {
        const auto& k = knobs[knobShown];
        const char* unit = k.taper == Knob::Level ? "DB" : k.taper == Knob::Time ? "MS" : "%";
        s.centred(2, k.label, 2);
        s.centred(22, upper(commands.get(k.control)) + unit, 2);
        s.frame(0, 46, 128, 14);
        s.fill(2, 48, (int) std::lround(124.0f * (float) knobState[knobShown].sent / 255.0f), 10);
        return;
    }

    // the menus, left alone, go home; the modes stay until they are left
    const bool menu = mode == Mode::Menu || mode == Mode::Edit || mode == Mode::Modes;
    if (menu && now - lastInput > backHomeAfter) mode = Mode::Home;

    switch (mode)
    {
        case Mode::Home: drawHome(s); break;
        case Mode::Menu: drawMenu(s); break;
        case Mode::Edit: drawEdit(s); break;
        case Mode::Modes: drawModes(s); break;
        case Mode::Tuner: drawTuner(s, now); break;
        case Mode::Metronome: drawMetronome(s); break;
        case Mode::Drums: drawDrums(s); break;
        case Mode::Looper: drawLooper(s); break;
        case Mode::Octave: drawOctave(s); break;
        case Mode::Presets: drawPresets(s); break;
    }
}

void Panel::drawHome(Screen& s)
{
    s.text(0, 0, "MZPEDAL");
    if (commands.get("octave") == "on") s.text(50, 0, "OCT" + commands.get("octave-shift"));   // left on after its mode
    s.right(0, commands.get("bypass") == "on" ? "BYPASS" : "ON");
    s.fill(0, 10, 128, 1);

    struct Row { const char* label; std::string detail; const char* effect; };
    const Row rows[] = {
        { "DRIVE",  upper(commands.get("drive-type")),            "drive" },
        { "MOD",    upper(commands.get("mod-type")),              "mod" },
        { "DELAY",  commands.get("delay-time") + "MS",            "delay" },
        { "REVERB", "MIX " + commands.get("reverb-mix") + "%",    "reverb" },
    };
    int y = 16;
    for (const auto& r : rows)
    {
        s.text(0, y, r.label);
        s.text(42, y, r.detail);
        s.right(y, commands.get(r.effect) == "on" ? "ON" : "OFF");
        y += 12;
    }
}

void Panel::drawMenu(Screen& s)
{
    s.text(0, 0, "MENU");
    s.right(0, std::to_string(selected + 1) + "/" + std::to_string(itemCount));
    s.fill(0, 10, 128, 1);

    constexpr int rows = 5;
    const int first = std::clamp(selected - rows / 2, 0, itemCount - rows);
    for (int r = 0; r < rows; ++r)
    {
        const int i = first + r;
        const int y = 13 + r * 10;
        const bool here = i == selected;
        if (here) s.fill(0, y, 128, 10);
        s.text(2, y + 1, items[i].label, 1, ! here);
        const std::string v = shown(items[i]);
        s.text(126 - Screen::textWidth(v), y + 1, v, 1, ! here);
    }
}

void Panel::drawEdit(Screen& s)
{
    const Item& item = items[selected];
    s.text(0, 0, item.label);
    s.fill(0, 10, 128, 1);
    if (std::string(item.control) == "gate-thresh")
    {
        drawGateMeter(s);
        return;
    }
    s.centred(26, shown(item), 2);
    s.centred(56, "PUSH: BACK");
}

//
// The gate's threshold is set by ear and by eye: the screen shows what the gate hears, live, with
// the threshold marked across it. Set it just over where the bar sits with the guitar silent.
//
void Panel::drawGateMeter(Screen& s)
{
    s.centred(14, shown(items[selected]), 2);

    // -90 dB to 0 dB across the bar
    auto at = [] (float db) { return 2 + (int) std::lround(124.0f * std::clamp((db + 90.0f) / 90.0f, 0.0f, 1.0f)); };
    const float heard = pedal.inputLevel();
    s.frame(0, 32, 128, 10);
    s.fill(2, 34, at(heard) - 2, 6);
    const int mark = at(pedal.settings().gate.threshold);
    for (int y = 30; y < 44; ++y) s.set(mark, y, y <= 32 || y >= 41 || ! s.get(mark, y));   // inverted across the bar

    s.text(0, 46, "IN " + std::to_string((int) std::lround(std::max(heard, -99.0f))) + "DB");
    s.right(46, ! pedal.settings().gate.on ? "OFF" : pedal.gateOpen() ? "OPEN" : "SHUT");
    s.centred(56, "PUSH: BACK");
}

//============================================================================== the modes

void Panel::drawModes(Screen& s)
{
    s.text(0, 0, "MODES");
    s.fill(0, 10, 128, 1);
    constexpr int rows = 4;   // the rest scrolled to
    const int first = std::clamp(modeSelected - 1, 0, std::max(0, modeCount - rows));
    for (int i = first; i < std::min(modeCount, first + rows); ++i)
    {
        const int y = 14 + (i - first) * 10;
        const bool here = i == modeSelected;
        if (here) s.fill(0, y - 1, 128, 10);
        s.text(2, y, modeNames[i], 1, ! here);
    }
    s.centred(56, "PUSH: GO  HOLD: BACK");
}

//
// The note nearest what is played, with how far off it is: a needle, in cents, against the
// middle. Steadied over a few readings, and still shown a moment after the note has gone.
//
void Panel::drawTuner(Screen& s, Ms now)
{
    s.text(0, 0, "TUNER");
    s.right(0, "A440");
    s.fill(0, 10, 128, 1);

    const auto p = pedal.pitch();
    if (p.found)
    {
        const float midi = 69.0f + 12.0f * std::log2(p.hz / 440.0f);
        const int note = (int) std::lround(midi);
        const float cents = (midi - (float) note) * 100.0f;
        if (note != tunerNote || now - tunerHeard > tunerKeeps) { tunerNote = note; tunerCents = cents; tunerHz = p.hz; }
        else { tunerCents += (cents - tunerCents) * 0.3f; tunerHz += (p.hz - tunerHz) * 0.3f; }
        tunerHeard = now;
    }

    // the scale: -50 to +50 cents, the middle marked tall
    const int y = 44;
    s.fill(4, y, 121, 1);
    for (int c = -50; c <= 50; c += 25)
    {
        const int x = 64 + c * 6 / 5;
        if (c == 0) s.fill(x, y - 6, 1, 13);
        else s.fill(x, y - 2, 1, 5);
    }

    if (tunerNote < 0 || now - tunerHeard > tunerKeeps)
    {
        s.centred(14, "-", 3);
        s.centred(56, "PLAY A NOTE");
        return;
    }

    s.centred(14, std::string(noteNames[((tunerNote % 12) + 12) % 12]) + std::to_string(tunerNote / 12 - 1), 3);
    const int x = 64 + (int) std::lround(std::clamp(tunerCents, -50.0f, 50.0f) * 1.2f);
    s.fill(x - 1, y - 5, 3, 11);

    const int off = (int) std::lround(tunerCents);
    if (std::abs(off) <= 2) s.centred(56, "IN TUNE");
    else
    {
        char text[32];
        std::snprintf(text, sizeof text, "%+dC", off);
        s.text(0, 56, text);
        std::snprintf(text, sizeof text, "%.1fHZ", tunerHz);
        s.right(56, text);
    }
}

void Panel::drawMetronome(Screen& s)
{
    const bool on = commands.get("metro") == "on";
    s.text(0, 0, "METRONOME");
    s.right(0, on ? "ON" : "OFF");
    s.fill(0, 10, 128, 1);

    // the tempo, large
    const std::string bpm = commands.get("metro-bpm");
    const int w = Screen::textWidth(bpm, 3);
    const int x = (128 - w - 4 - Screen::textWidth("BPM")) / 2;
    s.text(x, 14, bpm, 3);
    s.text(x + w + 4, 28, "BPM");

    // a box for each beat of the bar, the one playing filled
    const int beats = std::clamp(std::atoi(commands.get("metro-beats").c_str()), 1, 12);
    const int bw = std::min(14, (124 - (beats - 1) * 2) / beats);
    const int left = (128 - (beats * bw + (beats - 1) * 2)) / 2;
    for (int i = 0; i < beats; ++i)
    {
        const int bx = left + i * (bw + 2);
        if (on && i == pedal.beat() % beats) s.fill(bx, 40, bw, 9);
        else s.frame(bx, 40, bw, 9);
    }

    s.text(0, 56, on ? "PUSH:STOP" : "PUSH:START");
    s.right(56, "TAP:DELAY");
}

//
// The drums: the style, the tempo and the level, the one being turned lit; a box for each beat
// of the bar, the one playing filled; and what DELAY and a push do.
//
void Panel::drawDrums(Screen& s)
{
    const bool on = commands.get("metro") == "on";
    s.text(0, 0, "DRUMS");
    s.right(0, on ? "ON" : "OFF");
    s.fill(0, 10, 128, 1);

    const std::string rows[drumRows][2] = {
        { "STYLE", upper(commands.get("metro-style")) },
        { "TEMPO", commands.get("metro-bpm") + " BPM" },
        { "LEVEL", commands.get("metro-level") + "DB" },
    };
    for (int i = 0; i < drumRows; ++i)
    {
        const int y = 14 + i * 9;
        const bool here = i == drumRow;
        if (here) s.fill(0, y - 1, 128, 9);
        s.text(2, y, rows[i][0], 1, ! here);
        s.text(126 - Screen::textWidth(rows[i][1]), y, rows[i][1], 1, ! here);
    }

    const int beats = pedal::beatsInBar(pedal.settings().metro);
    const int bw = std::min(14, (124 - (beats - 1) * 2) / beats);
    const int left = (128 - (beats * bw + (beats - 1) * 2)) / 2;
    for (int i = 0; i < beats; ++i)
    {
        const int bx = left + i * (bw + 2);
        if (on && i == pedal.beat() % beats) s.fill(bx, 43, bw, 7);
        else s.frame(bx, 43, bw, 7);
    }

    s.text(0, 56, on ? "DELAY:STOP" : "DELAY:START");
    s.right(56, "PUSH:NEXT");
}

//
// The looper. Empty, its setup: how it counts in, how long the first recording is, the tempo
// and beats those are in, and whether the click carries on through the loop. Counting in, the
// beats to go, large. Else what it is doing, large; where it is in the loop, as a bar; how long
// the loop is, or the bar it is in; and what DELAY does next.
//
void Panel::drawLooper(Screen& s)
{
    using L = pedal::Looper;
    const auto& loop = pedal.loop();
    const L::State state = loop.state();
    static const char* const big[] = { "EMPTY", "RECORDING", "PLAYING", "OVERDUB", "STOPPED", "" };
    static const char* const next[] = { "DELAY:RECORD", "DELAY:PLAY", "DELAY:DUB", "DELAY:PLAY", "DELAY:PLAY", "" };
    auto bars = [] (int n, const char* none) { return n <= 0 ? std::string(none) : std::to_string(n) + (n == 1 ? " BAR" : " BARS"); };
    const int barsWanted = std::atoi(commands.get("loop-bars").c_str());

    s.text(0, 0, "LOOPER");
    s.right(0, state == L::CountingIn ? "COUNT IN" : commands.get("loop-level") + "DB");
    s.fill(0, 10, 128, 1);

    if (state == L::Empty)
    {
        const std::string rows[loopRows][2] = {
            { "COUNT IN", bars(std::atoi(commands.get("loop-count").c_str()), "OFF") },
            { "LENGTH", bars(barsWanted, "FREE") },
            { "TEMPO", commands.get("metro-bpm") + " BPM" },
            { "BEATS", std::to_string(pedal::beatsInBar(pedal.settings().metro)) + " A BAR" },
            { "CLICK", commands.get("loop-click") == "always" ? "ALWAYS" : "COUNT ONLY" },
        };
        for (int i = 0; i < loopRows; ++i)
        {
            const int y = 13 + i * 9;
            const bool here = i == loopRow;
            if (here) s.fill(0, y - 1, 128, 9);
            s.text(2, y, rows[i][0], 1, ! here);
            s.text(126 - Screen::textWidth(rows[i][1]), y, rows[i][1], 1, ! here);
        }
        s.text(0, 57, "DELAY:RECORD");
        s.right(57, "PUSH:NEXT");
        return;
    }

    if (state == L::CountingIn)
    {
        s.centred(14, std::to_string(std::max(1, loop.beatsLeft())), 3);
        s.centred(40, "THEN " + bars(barsWanted, "FREE"));
        s.centred(56, "DELAY OR PUSH:CANCEL");
        return;
    }

    s.centred(16, big[state], 2);

    // the bar: how far round; recording so many bars, how far to the end; recording free, how
    // much of the two minutes is used
    s.frame(0, 34, 128, 10);
    const bool free = loop.bars() == 0;
    const double filled = state == L::Recording && free ? loop.seconds() / L::longest : loop.through();
    s.fill(2, 36, (int) std::lround(124.0 * std::clamp(filled, 0.0, 1.0)), 6);

    char text[32];
    if (free) std::snprintf(text, sizeof text, "%.1fS", loop.seconds());
    else std::snprintf(text, sizeof text, "BAR %d/%d", std::min(loop.bar(), loop.bars()), loop.bars());
    s.text(0, 47, text);
    const bool ending = state == L::Recording && ! free;   // so many bars: it ends by itself
    s.right(47, ending ? (loop.thenDubs() ? "THEN DUB" : "THEN PLAY") : "HOLD:CLEAR");
    s.text(0, 56, ending ? (loop.thenDubs() ? "DELAY:PLAY" : "DELAY:DUB") : next[state]);
    s.right(56, state == L::Stopped ? "PUSH:PLAY" : "PUSH:STOP");
}

//
// The presets: the list, the one picked lit and the one playing marked. MY SOUND, at the top, is
// the sound from before them - marked while it is what plays. DEFAULT, next, is every effect off.
//
void Panel::drawPresets(Screen& s)
{
    const auto names = pedal::Commands::presetNames();
    const int count = (int) names.size() + 2;
    const int playing = commands.presetPlaying();
    const bool mine = ! commands.presetCanGoBack() && playing == pedal::Commands::noPreset;

    s.text(0, 0, "PRESETS");
    s.right(0, "PUSH:LOAD");
    s.fill(0, 10, 128, 1);

    constexpr int rows = 5;
    const int first = std::clamp(presetRow - rows / 2, 0, count - rows);
    for (int r = 0; r < rows; ++r)
    {
        const int i = first + r;
        const int y = 13 + r * 10;
        const bool here = i == presetRow;
        if (here) s.fill(0, y, 128, 10);
        s.text(2, y + 1, i == 0 ? std::string("MY SOUND")
                         : i == 1 ? std::string("DEFAULT")
                         : std::to_string(i - 1) + " " + upper(names[(size_t) i - 2]), 1, ! here);
        if (i == 0 ? mine : i - 1 == playing) s.text(126 - Screen::textWidth("ON"), y + 1, "ON", 1, ! here);
    }
}

//
// The octave: which, large; whether it is alone or with the guitar; and what the controls do.
// It stays as it is when the mode is left, so it can be set here and played with everything else.
//
void Panel::drawOctave(Screen& s)
{
    const bool on = commands.get("octave") == "on";
    s.text(0, 0, "OCTAVE");
    s.right(0, on ? "ON" : "OFF");
    s.fill(0, 10, 128, 1);

    s.centred(15, commands.get("octave-shift") + " OCT", 3);
    const bool alone = std::atoi(commands.get("octave-mix").c_str()) >= 100;
    const bool down = commands.get("octave-shift")[0] == '-';
    s.centred(42, alone ? (down ? "OCTAVE ONLY: A BASS" : "OCTAVE ONLY") : "WITH THE GUITAR");

    s.text(0, 56, "PUSH:MIX");
    s.right(56, on ? "DELAY:OFF" : "DELAY:ON");
}

//============================================================================== the encoder and the switches

int Quadrature::feed(bool a, bool b)
{
    // where each state comes in a clockwise cycle: both open (3), A closed (1), both (0), B (2)
    static const int place[4] = { 2, 1, 3, 0 };
    const int now = (a ? 2 : 0) | (b ? 1 : 0);
    if (now == last) return 0;

    const int step = (place[now] - place[last] + 4) % 4;
    if (step == 1) ++moved;
    else if (step == 3) --moved;   // and 2, a state missed, is no telling which way: ignored
    last = now;

    if (now != 3) return 0;
    const int click = moved >= 2 ? 1 : moved <= -2 ? -1 : 0;
    moved = 0;
    return click;
}

bool Debounce::feed(bool pressed, Ms now)
{
    if (pressed != reading) { reading = pressed; since = now; }
    if (reading == state || now - since < settle) return false;
    state = reading;
    return state;
}

} // namespace panel
