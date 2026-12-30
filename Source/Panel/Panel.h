// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include "Pedal/Commands.h"
#include "Pedal/Pedal.h"
#include "Screen.h"

#include <string>

namespace panel
{

using Ms = long long;   // a time, in milliseconds, from any fixed start

//
// The pedal's panel, as it behaves: what each knob, footswitch and turn of the encoder does, and
// what the screen shows. No hardware here - the hardware (Hardware.h, Linux) feeds it what it
// reads and shows what it draws - so it is checked anywhere, with made-up turns and presses.
//
// Everything goes to the pedal as a command, as if typed, so the settings save themselves as
// any command's do. Not thread-safe: the hardware calls it from one thread at a time.
//
//   the knobs       each sets one control, always (Panel::knobs)
//   the encoder     turn for the menu, then push: an effect switches on or off; anything else
//                   is chosen, turned, and pushed again to go back. Left alone, back home.
//                   Held, the modes: the tuner, the metronome, the drums, the looper, the octave
//                   and the presets; held again, back to the pedal.
//   ON              the whole pedal in or out: bypass, and with it the relay
//   DELAY           the delay on or off; in the metronome, a tap of the tempo
//
//   the tuner       the note played, and how far off; the pedal silent. Pushed, back.
//   the metronome   turned, the tempo; pushed, it starts and stops. Its beats and level are in
//                   the menu. Left, it stops.
//   the drums       the metronome as a drum machine. DELAY starts and stops them; pushed, the
//                   next of STYLE, TEMPO and LEVEL; turned, that one. Left, they play on, for the
//                   looper; the metronome's mode stops them, for its click.
//   the looper      DELAY records, plays, overdubs, plays; held, clears. Pushed, it stops and
//                   plays from the top; turned, the loop's level. Left, it stops; the loop is kept.
//                   Empty, it is set up: pushed, the next of COUNT IN, LENGTH, TEMPO, BEATS and
//                   CLICK; turned, that one.
//   the presets     turned, through them; pushed, the one picked plays. MY SOUND, at the top,
//                   is the sound from before them; DEFAULT, next, every effect off. Opened, the
//                   one playing is picked, or DEFAULT.
//
class Panel
{
public:
    struct Knob
    {
        enum Taper { Percent, Level, Time };
        const char* label;     // as printed on the panel
        const char* control;   // the command it sends
        int channel;           // its ADS7830 input, A0-A7
        Taper taper;
    };

    // in the panel's order: the top row left to right, then the bottom row. The channels are
    // as this pedal is wired: each row reversed from the wiring sheet's.
    static const Knob knobs[8];

    Panel(pedal::Pedal& p, pedal::Commands& c) : pedal(p), commands(c) {}

    // what the hardware read; now goes up, in ms
    void knob(int index, int raw, Ms now);   // index into knobs; raw 0-255
    void turn(int detents, Ms now);          // + clockwise
    void push(Ms now);                       // a push and let go
    void hold(Ms now);                       // a push held
    void encoderButton(bool down, Ms now);   // the push switch as it is: tells a push from a hold
    void delayButton(bool down, Ms now);     // DELAY as it is: a press at once, and in the looper a hold
    void onSwitch(Ms now);
    void delaySwitch(Ms now);

    // what it should show
    bool relay() const;      // on: the effects in; off: the true bypass
    bool delayLed() const;
    void draw(Screen&, Ms now);
    bool moving() const;     // a screen that changes by itself - the tuner, the metronome, the looper, the gate meter
                             // - so redrawn often while it shows

    // a knob's value for a reading, as typed: for the checks too
    static std::string knobValue(int index, int raw);

private:
    enum class Mode { Home, Menu, Edit, Modes, Tuner, Metronome, Drums, Looper, Octave, Presets };

    struct Item
    {
        enum Kind { Toggle, Choice, Number };
        const char* label;
        const char* control;
        Kind kind;
        float step;          // a Number's, each click
        const char* unit;
    };
    static const Item items[];
    static const int itemCount;

    void send(const std::string& control, const std::string& value);
    void change(const Item&, int detents, int fast);
    std::string shown(const Item&) const;   // its value with its unit, as the screen shows it

    void drawHome(Screen&);
    void drawMenu(Screen&);
    void drawEdit(Screen&);
    void drawGateMeter(Screen&);   // GATE THRESH: what the gate hears, against where it is set
    void drawModes(Screen&);
    void drawTuner(Screen&, Ms now);
    void drawMetronome(Screen&);
    void drawDrums(Screen&);
    void drawLooper(Screen&);
    void drawPresets(Screen&);
    void drawOctave(Screen&);
    void enter(int modeIndex);     // from the modes' list
    void leave();                  // back to the pedal
    void tap(Ms now);

    pedal::Pedal& pedal;
    pedal::Commands& commands;

    Mode mode = Mode::Home;
    int selected = 0;
    Ms lastInput = 0, lastTurn = -1000;

    struct KnobState { bool seen = false; float smooth = 0.0f; int sent = -1; };
    KnobState knobState[8];
    int knobShown = -1;
    Ms knobUntil = 0;

    std::string message;
    Ms messageUntil = 0;

    // the push switch
    bool buttonDown = false, buttonHeld = false;
    Ms buttonSince = 0;
    bool delayDown = false, delayHeld = false;
    Ms delaySince = 0;

    int modeSelected = 0;
    int loopRow = 0;          // the looper, empty: the row of its setup being turned
    int drumRow = 0;          // the drums: the row being turned, STYLE, TEMPO or LEVEL
    int presetRow = 0;        // the presets: 0, the sound before them; 1, DEFAULT (preset 0); then presets 1 on

    // the tuner's reading, steadied
    int tunerNote = -1;
    float tunerCents = 0.0f, tunerHz = 0.0f;
    Ms tunerHeard = -100000;

    // the metronome's taps, the last few
    Ms taps[5] {};
    int tapCount = 0;
};

//
// The encoder's two switches, sampled often, to whole clicks. Each click on an EC11 is a full
// cycle of the two, from both open (high) back to both open: A falls first turning clockwise.
// A half-cycle and back - a bounce, a click not quite made - counts as nothing.
//
class Quadrature
{
public:
    int feed(bool a, bool b);   // -1, 0 or +1 clicks

private:
    int last = 3, moved = 0;
};

//
// A switch to ground, sampled often: pressed once it has read pressed for `settle` ms, released
// likewise. Returns true once for each press.
//
class Debounce
{
public:
    explicit Debounce(Ms settleMs = 15) : settle(settleMs) {}
    bool feed(bool pressed, Ms now);
    bool down() const { return state; }

private:
    Ms settle;
    bool state = false, reading = false;
    Ms since = 0;
};

} // namespace panel
