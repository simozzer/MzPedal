// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include "Pedal.h"

#include <mutex>
#include <string>
#include <vector>

namespace pedal
{

//
// The pedal, in words: one command a line, each a control and its value, or something to do.
//
//     drive on        drive-gain 70   mod-type phaser     delay-time 420
//     reverb off      bypass toggle   delay               show
//
// An effect's name alone shows all of its controls. A terminal types them; the knobs and
// footswitches will send the same; and the settings are saved as them, one control a line,
// so a saved file is read back by running it.
//
class Commands
{
public:
    explicit Commands(Pedal& p) : pedal(p) {}

    // runs one line, and says what it did - or why it could not. Any thread: one runs at a time,
    // so a knob and a terminal changing two controls at once both get their way.
    std::string run(const std::string& line);

    // one control's value as it is typed - "380", "fuzz", "on" - or empty if there is no such
    std::string get(const std::string& control) const;

    // the words a control takes - "od", "dist", "fuzz" - or none if it takes a number
    static std::vector<std::string> choices(const std::string& control);

    // every control as a line to set it, to save
    std::string save() const;

    // runs each line of saved settings; how many would not run
    int load(const std::string& text);

    static std::string help();

    // THE PRESETS: whole sounds, "preset 3". One sets every effect - all off, but for its own -
    // and leaves the gate, the level, the metronome and the looper as they are: they are the
    // player's guitar and room, not the sound. The sound before the first is kept, for "preset
    // back"; changed after one, it is kept again before the next. Preset 0, "default", is every
    // effect off but the compressor, as it was made: the plain guitar, gated and evened out, to
    // start a sound from, or to loop over. A preset sets its effects as it is, whatever the chain.
    //
    // THE CHAIN: in "chain one", as made, switching an effect on switches the others off - all
    // but the gate and the compressor - so there is one at a time; "chain full", each on its own.
    static constexpr int noPreset = -1;

    // AT START, after load(): the chain's "one", the gate as it was, the compressor and the
    // reverb as made - simple, whatever was playing when it was switched off. The sound that
    // was is kept for "preset back" (the presets' MY SOUND), until a preset is chosen after
    // the start sound has been changed.
    void startSimple();
    static std::vector<std::string> presetNames();   // from preset 1
    int presetPlaying() const;   // the preset playing, unchanged since it was chosen: 0 the default; noPreset, none
    bool presetCanGoBack() const;

private:
    Pedal& pedal;
    mutable std::mutex running;

    Settings before;            // the sound before the presets
    bool haveBefore = false;
    std::string presetSound;    // the effects as the last preset set them
    int presetIndex = noPreset;
    bool fromStart = false;     // the sound is startSimple()'s, unchanged: "before" is the last sound
    bool loading = false;       // in load(): the saved settings set as they were, the chain's "one" aside
};

} // namespace pedal
