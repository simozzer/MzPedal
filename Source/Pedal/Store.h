// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include <string>

namespace pedal
{

//
// The settings on the card, so that no power cut can lose them all.
//
// Kept as two copies beside the file they are named for - settings.txt as settings-1.txt and
// settings-2.txt - each ending with a line that numbers it and checks it:
//
//     # saved 41 9a3c0f12
//
// A save goes to the older copy: written beside it, flushed to the card, then moved over it.
// So whatever moment the power goes, the other copy is still whole. Reading takes the newest
// copy whose check is right; failing both, the file itself, as saved before there were copies;
// failing that, nothing, and the pedal starts from its defaults.
//
class Store
{
public:
    explicit Store(std::string file);

    // the settings, and what was found, for the journal; false if there were none to be had
    bool read(std::string& text, std::string& said);

    // false if it could not be written
    bool write(const std::string& text);

    // the check line's: the CRC-32 of the text before it
    static unsigned crc(const std::string& text);

private:
    std::string file, copy[2];
    unsigned number = 0;   // the newest copy's
    int newest = -1;       // which copy that is; -1 for none
};

} // namespace pedal
