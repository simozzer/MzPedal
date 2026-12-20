// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include <cstdint>
#include <string>

namespace panel
{

//
// The pedal's screen, 128 x 64, drawn in memory: a byte for each 8 pixels down, a page of 128
// bytes for each 8 rows, as an SSD1306 takes them. Text in a 5 x 7 font, capitals, numbers and a
// few signs; at scale 2 each pixel is drawn 2 x 2.
//
class Screen
{
public:
    static constexpr int width = 128, height = 64, pages = height / 8;

    void clear();
    void set(int x, int y, bool on = true);
    bool get(int x, int y) const;
    void fill(int x, int y, int w, int h, bool on = true);
    void frame(int x, int y, int w, int h);

    // text from its top left corner; lower case is shown as capitals
    void text(int x, int y, const std::string& s, int scale = 1, bool on = true);
    void centred(int y, const std::string& s, int scale = 1);
    void right(int y, const std::string& s, int scale = 1);
    static int textWidth(const std::string& s, int scale = 1);

    const uint8_t* page(int p) const { return pixels + p * width; }
    int lit() const;   // how many pixels are on: for the checks
    static bool fontIsWhole();   // every character 5 x 7, of # and . only: for the checks

private:
    uint8_t pixels[width * pages] {};
};

} // namespace panel
