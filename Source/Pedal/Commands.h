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
    // effect off: the plain guitar, to start a sound from, or to loop over.
    static constexpr int noPreset = -1;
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
};

} // namespace pedal
