// Draws the pedal's screens, with its own code, as SVG for the manual.
#include "Pedal/Pedal.h"
#include "Pedal/Commands.h"
#include "Panel/Panel.h"
#include "Panel/Screen.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace pedal;

static void save(const panel::Screen& s, const std::string& name)
{
    FILE* f = std::fopen(("screens/" + name + ".svg").c_str(), "w");
    std::fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"-4 -4 136 72\" shape-rendering=\"crispEdges\">"
                    "<rect x=\"-4\" y=\"-4\" width=\"136\" height=\"72\" rx=\"3\" fill=\"#0b0f14\"/><g fill=\"#9fe3ff\">");
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 128;)
        {
            if (! s.get(x, y)) { ++x; continue; }
            int w = 0;
            while (x + w < 128 && s.get(x + w, y)) ++w;
            std::fprintf(f, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"1\"/>", x, y, w);
            x += w;
        }
    std::fprintf(f, "</g></svg>\n");
    std::fclose(f);
}

int main()
{
    Pedal p; Commands c(p); panel::Panel ui(p, c);
    Settings st; st.metro.bpm = 96; p.setSettings(st); p.prepare(48000, 64);
    panel::Ms t = 100000;
    std::vector<float> in(64, 0.0f), out(64);
    auto run = [&] (int blocks, double hz = 0, float a = 0) {
        static long long n = 0;
        for (int b = 0; b < blocks; ++b) {
            for (auto& v : in) v = hz > 0 ? a * (float) std::sin(2 * M_PI * hz * (double) (n++) / 48000.0) : 0.0f;
            p.process(in.data(), out.data(), 64);
        }
    };
    auto shot = [&] (const char* name) { panel::Screen s; ui.draw(s, t += 40); save(s, name); };
    auto press = [&] (panel::Ms f) { ui.encoderButton(true, t); for (panel::Ms m = 0; m < f; m += 10) ui.encoderButton(true, t += 10); ui.encoderButton(false, t += 10); t += 200; };
    auto turn = [&] (int d) { ui.turn(d, t += 200); };
    for (int k = 0; k < 8; ++k) ui.knob(k, 100, t);   // the knobs where they are

    run(10); shot("home");
    turn(1); turn(13); shot("menu");                     // MOD TYPE
    turn(5); press(100); shot("edit");                   // DELAY TONE
    press(100);
    turn(8); press(100); run(200, 200.0, 0.0006f); shot("gate");   // GATE THRESH
    press(100); t += 20000;
    ui.knob(4, 140, t += 100); shot("knob");             // TIME
    t += 3000;
    press(700); shot("modes");
    press(100); run(400, 108.0, 0.2f); shot("tuner");   // A, a little flat
    press(100);
    press(700); turn(1); press(100); press(100); run(100); shot("metronome");
    press(100); press(700);
    press(700); turn(1); press(100); turn(6); press(100); turn(14); press(100); turn(4); press(100);   // DRUMS: bossa, 110, -8 dB
    ui.delaySwitch(t += 100); run(40); shot("drums"); ui.delaySwitch(t += 100); run(2);
    press(700);
    press(700); turn(-5); turn(3); press(100);
    c.run("loop-count 1"); c.run("loop-bars 4"); press(100); shot("looper-setup");
    p.loopPress(); run(300); shot("looper-count");
    run(2600 + 2600); shot("looper-recording");
    run(6000); shot("looper-playing");
    p.loopClear(); run(2); press(700);
    press(700); turn(-5); turn(4); press(100); c.run("octave-shift -1"); c.run("octave on"); c.run("octave-mix 100"); shot("octave");
    press(700);
    press(700); turn(1); press(100); turn(2); press(100); t += 2000; shot("presets");   // opens at DEFAULT: two down, preset 2
    press(700);
    ui.onSwitch(t += 100); shot("bypass");
    return 0;
}
