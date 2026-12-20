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
    { "DRIVE",        "drive",        Item::Toggle, 0,     "" },
    { "DRIVE TYPE",   "drive-type",   Item::Choice, 0,     "" },
    { "DRIVE LEVEL",  "drive-level",  Item::Number, 0.5f,  "DB" },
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
    { "GATE",         "gate",         Item::Toggle, 0,     "" },
    { "GATE THRESH",  "gate-thresh",  Item::Number, 1,     "DB" },
    { "GATE RELEASE", "gate-release", Item::Number, 10,    "MS" },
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
    }
}

void Panel::onSwitch(Ms now)
{
    commands.run("bypass toggle");
    message = pedal.settings().bypass ? "BYPASS" : "PEDAL ON";
    messageUntil = now + messageShowsFor;
}

void Panel::delaySwitch(Ms now)
{
    commands.run("delay toggle");
    message = pedal.settings().delay.on ? "DELAY ON" : "DELAY OFF";
    messageUntil = now + messageShowsFor;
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

bool Panel::relay() const { return ! pedal.settings().bypass; }
bool Panel::delayLed() const { return pedal.settings().delay.on; }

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

    if (mode != Mode::Home && now - lastInput > backHomeAfter) mode = Mode::Home;

    switch (mode)
    {
        case Mode::Home: drawHome(s); break;
        case Mode::Menu: drawMenu(s); break;
        case Mode::Edit: drawEdit(s); break;
    }
}

void Panel::drawHome(Screen& s)
{
    s.text(0, 0, "MZPEDAL");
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
