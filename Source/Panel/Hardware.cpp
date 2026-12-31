// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Hardware.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include <fcntl.h>
#include <linux/gpio.h>
#include <linux/i2c-dev.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace panel
{

namespace
{
    // the Pi's pins, by BCM number
    // the footswitches as built: the wiring sheet has DELAY on 16 and ON on 26, but on this pedal
    // they went in the other way round (docs/build-log.md), so the switch under each LED is
    // read as that LED's
    constexpr unsigned encoderA = 5, encoderB = 6, encoderPush = 17, delaySwitchPin = 26, onSwitchPin = 16;
    constexpr unsigned inPins[] = { encoderA, encoderB, encoderPush, delaySwitchPin, onSwitchPin };   // a bit each, in this order
    constexpr unsigned relayPin = 25, delayLedPin = 12;

    constexpr int knobBoardAddress = 0x48;

    // ADS7830 commands, A0 to A7: single-ended, the internal reference off, the converter on
    constexpr uint8_t adsCommand[8] = { 0x84, 0xC4, 0x94, 0xD4, 0xA4, 0xE4, 0xB4, 0xF4 };

    // the SSD1306's setup, for a 128 x 64 screen the right way up
    const std::vector<uint8_t> screenSetup = {
        0x00,                     // what follows is commands
        0xAE,                     // off while it is set up
        0xD5, 0x80, 0xA8, 0x3F,   // its clock; 64 rows
        0xD3, 0x00, 0x40,         // no offset; from row 0
        0x8D, 0x14,               // its own charge pump, for the panel's voltage
        0x20, 0x00,               // the pages one after another
        0xA1, 0xC8,               // turned the right way round and up
        0xDA, 0x12, 0x81, 0x7F,   // how its rows are wired; contrast, a little dimmed: less current in each burst
        0xD9, 0xF1, 0xDB, 0x40,   // precharge; the off level
        0xA4, 0xA6, 0xAF,         // what is drawn, not inverted, on
    };

    Ms nowMs()
    {
        using namespace std::chrono;
        return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    }
}

//============================================================================== GPIO

//
// The pins through the kernel's GPIO character device (its v2 interface): the inputs pulled up
// and read all at once, the outputs set all at once.
//
struct Hardware::Gpio
{
    int inputsFd = -1, outputsFd = -1;
    bool edges = false;   // the inputs' edges come as events: see request
    unsigned levels = 0x1F;   // the inputs as the last read or event left them
    std::string chip;

    ~Gpio() { close(); }

    bool open()
    {
        // the Pi's own GPIO: the chip whose label says so - pinctrl-bcm2835, -bcm2711 or -rp1
        for (int n = 0; n < 16; ++n)
        {
            const std::string path = "/dev/gpiochip" + std::to_string(n);
            const int fd = ::open(path.c_str(), O_RDWR | O_CLOEXEC);
            if (fd < 0) continue;

            gpiochip_info info {};
            const bool ours = ioctl(fd, GPIO_GET_CHIPINFO_IOCTL, &info) == 0
                           && std::strncmp(info.label, "pinctrl-", 8) == 0;
            if (ours)
            {
                chip = path;
                const bool ok = request(fd);
                ::close(fd);   // the lines' own descriptors keep them
                return ok;
            }
            ::close(fd);
        }
        return false;
    }

    bool request(int chipFd)
    {
        // the inputs with their edges reported, so the panel can sleep until one moves; without,
        // if this kernel will not, and the panel looks every ms
        gpio_v2_line_request in {};
        for (unsigned i = 0; i < 5; ++i) in.offsets[i] = inPins[i];
        in.num_lines = 5;
        std::strncpy(in.consumer, "mzpedal", sizeof in.consumer - 1);
        in.config.flags = GPIO_V2_LINE_FLAG_INPUT | GPIO_V2_LINE_FLAG_BIAS_PULL_UP
                        | GPIO_V2_LINE_FLAG_EDGE_RISING | GPIO_V2_LINE_FLAG_EDGE_FALLING;
        edges = ioctl(chipFd, GPIO_V2_GET_LINE_IOCTL, &in) == 0;
        if (! edges)
        {
            in.config.flags = GPIO_V2_LINE_FLAG_INPUT | GPIO_V2_LINE_FLAG_BIAS_PULL_UP;
            if (ioctl(chipFd, GPIO_V2_GET_LINE_IOCTL, &in) != 0) return false;
        }
        inputsFd = in.fd;
        if (edges) fcntl(inputsFd, F_SETFL, fcntl(inputsFd, F_GETFL) | O_NONBLOCK);

        gpio_v2_line_request out {};
        out.offsets[0] = relayPin;
        out.offsets[1] = delayLedPin;
        out.num_lines = 2;
        std::strncpy(out.consumer, "mzpedal", sizeof out.consumer - 1);
        out.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
        out.config.num_attrs = 1;
        out.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
        out.config.attrs[0].attr.values = 0;   // both off, until the pedal says
        out.config.attrs[0].mask = 3;
        if (ioctl(chipFd, GPIO_V2_GET_LINE_IOCTL, &out) != 0) return false;
        outputsFd = out.fd;
        return true;
    }

    // the inputs' levels, a bit each in the order requested; false if they could not be read
    bool read(unsigned& bits)
    {
        gpio_v2_line_values v {};
        v.mask = 0x1F;
        if (ioctl(inputsFd, GPIO_V2_LINE_GET_VALUES_IOCTL, &v) != 0) return false;
        bits = levels = (unsigned) v.bits;
        return true;
    }

    // asleep until an input moves or the time is up; true if one moved. Each edge adds to `seen`
    // the inputs' levels just after it, so a quick turn of the encoder - both its lines moving
    // between two looks - still comes in order, without looking every ms
    bool wait(int ms, std::vector<unsigned>& seen)
    {
        pollfd p { inputsFd, POLLIN, 0 };
        if (::poll(&p, 1, ms) <= 0) return false;
        gpio_v2_line_event e[16];
        ssize_t got;
        while ((got = ::read(inputsFd, e, sizeof e)) > 0)
            for (size_t i = 0; i < (size_t) got / sizeof e[0]; ++i)
                for (unsigned line = 0; line < 5; ++line)
                    if (e[i].offset == inPins[line])
                    {
                        const unsigned bit = 1u << line;
                        levels = e[i].id == GPIO_V2_LINE_EVENT_RISING_EDGE ? levels | bit : levels & ~bit;
                        if (seen.size() < 256) seen.push_back(levels);
                    }
        return true;
    }

    void write(bool relay, bool delayLed)
    {
        gpio_v2_line_values v {};
        v.mask = 3;
        v.bits = (relay ? 1u : 0u) | (delayLed ? 2u : 0u);
        ioctl(outputsFd, GPIO_V2_LINE_SET_VALUES_IOCTL, &v);
    }

    // let go: the outputs off, then inputs, so R20 holds the relay off - the true bypass - and
    // whatever runs next finds them as at boot
    void close()
    {
        if (outputsFd >= 0)
        {
            write(false, false);
            gpio_v2_line_config c {};
            c.flags = GPIO_V2_LINE_FLAG_INPUT;
            ioctl(outputsFd, GPIO_V2_LINE_SET_CONFIG_IOCTL, &c);
            ::close(outputsFd);
            outputsFd = -1;
        }
        if (inputsFd >= 0) { ::close(inputsFd); inputsFd = -1; }
    }
};

//============================================================================== I2C

struct Hardware::I2c
{
    int fd = -1;
    int address = 0;

    ~I2c() { if (fd >= 0) ::close(fd); }

    bool open(int addr)
    {
        if (fd < 0) fd = ::open("/dev/i2c-1", O_RDWR | O_CLOEXEC);
        if (fd < 0 || ioctl(fd, I2C_SLAVE, addr) != 0) return false;
        address = addr;
        return true;
    }

    bool write(const uint8_t* data, size_t n) { return ::write(fd, data, n) == (ssize_t) n; }
    bool write(const std::vector<uint8_t>& data) { return write(data.data(), data.size()); }

    // one of the ADS7830's inputs, 0-255; -1 if it did not answer
    int knob(int channel)
    {
        uint8_t value = 0;
        if (! write(&adsCommand[channel], 1) || ::read(fd, &value, 1) != 1) return -1;
        return value;
    }
};

//============================================================================== the panel

Hardware::Hardware(pedal::Pedal& p, pedal::Commands& c) : panel(p, c) {}

Hardware::~Hardware() { stop(); }

bool Hardware::start(std::string& found)
{
    gpio = std::make_unique<Gpio>();
    if (! gpio->open()) gpio.reset();

    knobBoard = std::make_unique<I2c>();
    if (! knobBoard->open(knobBoardAddress) || knobBoard->knob(0) < 0) knobBoard.reset();

    display = std::make_unique<I2c>();
    bool shown = false;
    for (const int a : { 0x3C, 0x3D })
        if (display->open(a) && display->write(screenSetup)) { shown = true; break; }
    if (! shown) display.reset();

    char where[16];
    std::snprintf(where, sizeof where, "0x%02x", display ? display->address : 0);
    found = std::string("the footswitches, encoder and relay ") + (gpio ? "on " + gpio->chip : "NOT found")
          + "; the knobs " + (knobBoard ? "at 0x48" : "NOT found")
          + "; the screen " + (display ? std::string("at ") + where : "NOT found");

    if (! gpio && ! knobBoard && ! display) return false;

    running = true;
    if (gpio || knobBoard) inputThread = std::thread([this] { inputs(); });
    if (display) screenThread = std::thread([this] { screen(); });
    return true;
}

void Hardware::stop()
{
    {
        const std::lock_guard<std::mutex> hold(lock);
        running = false;
    }
    screenWake.notify_all();
    if (inputThread.joinable()) inputThread.join();
    if (screenThread.joinable()) screenThread.join();

    if (display)
    {
        const uint8_t off[] = { 0x00, 0xAE };
        display->write(off, sizeof off);
    }
    gpio.reset();   // the relay let go
    knobBoard.reset();
    display.reset();
}

void Hardware::inputs()
{
    Quadrature encoder;
    Debounce pushed, delayPressed, onPressed;
    int nextKnob = 0, movedKnob = -1;
    bool movedKnobNext = false;
    int lastRaw[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
    std::vector<unsigned> seen;   // the inputs after each edge since the last look
    seen.reserve(256);
    Ms nextKnobAt = 0, knobsMovedAt = -100000, inputMovedAt = 0;
    int relayWas = -1, ledWas = -1;
    bool moving = false;   // the panel's screen changing by itself: the tuner, metronome, looper
    auto wake = std::chrono::steady_clock::now();

    // Every regular wake of the Pi - and every reading over the bus - is a pulse of current that
    // the Codec Zero hears, as a whine at its rate (docs/build-log.md). So while nothing is
    // touched the panel sleeps: woken by an input's edge, or five times a second to read all
    // eight knobs at once, which is soon enough to notice one turning (and every 25 ms in the
    // tuner, metronome and looper, for the DELAY LED). While a knob turns it reads one every
    // 10 ms - the one turning every other time, so every 20 ms, and the rest in turn - and
    // while a hand is on a button or the encoder it looks every 5 ms, for the switches to
    // settle and holds to be timed; the encoder's turns come from the edges in between. Without
    // edges from the kernel, every ms as ever.
    constexpr Ms knobSweep = 200, knobBusy = 10, handOn = 5, tick = 25, stayBusy = 600, inputSettles = 100;

    while (running)
    {
        const Ms now = nowMs();

        // the encoder through each edge since the last look, in order, then as it is now
        int clicks = 0;
        for (const unsigned s : seen) clicks += encoder.feed(s & 1, s & 2);
        seen.clear();
        unsigned bits = 0x1F;   // all open, as the pull-ups hold them
        if (gpio && ! gpio->read(bits)) bits = 0x1F;
        clicks += encoder.feed(bits & 1, bits & 2);
        pushed.feed(! (bits & 4), now);
        delayPressed.feed(! (bits & 8), now);
        const bool onSw = onPressed.feed(! (bits & 16), now);

        // the knobs: one at a time while one turns - that one every other time - all eight, still
        const bool knobsBusy = now - knobsMovedAt < stayBusy;
        int raws[8], which[8], count = 0;
        if (knobBoard && now >= nextKnobAt)
        {
            if (! knobsBusy)
                for (; count < 8; ++count) which[count] = count;
            else if (movedKnob >= 0 && (movedKnobNext = ! movedKnobNext))
                which[count++] = movedKnob;
            else
            {
                if (nextKnob == movedKnob) nextKnob = (nextKnob + 1) % 8;
                which[count++] = nextKnob;
                nextKnob = (nextKnob + 1) % 8;
            }
            for (int i = 0; i < count; ++i)
            {
                const int k = which[i];
                raws[i] = knobBoard->knob(Panel::knobs[k].channel);
                if (raws[i] >= 0 && lastRaw[k] >= 0 && std::abs(raws[i] - lastRaw[k]) >= 3) { knobsMovedAt = now; movedKnob = k; }
                if (raws[i] >= 0) lastRaw[k] = raws[i];
            }
            nextKnobAt = now + (knobsBusy ? knobBusy : knobSweep);
        }

        // anything held, or just moved, or the knobs turning: the panel is being touched
        const bool held = (bits & 0x1C) != 0x1C || pushed.down() || delayPressed.down() || onPressed.down();
        if (clicks != 0) inputMovedAt = now;
        const bool touching = held || now - inputMovedAt < inputSettles || now - knobsMovedAt < stayBusy;

        bool relay = false, led = false;
        {
            const std::lock_guard<std::mutex> hold(lock);
            if (touching)
            {
                if (now - touched > 100) screenWake.notify_one();   // the screen woken from its slow pace
                touched = now;
            }
            if (clicks != 0) panel.turn(clicks, now);
            panel.encoderButton(pushed.down(), now);   // a push on letting go, or a hold
            panel.delayButton(delayPressed.down(), now);   // a press at once; in the looper, a hold clears
            if (onSw) panel.onSwitch(now);
            for (int i = 0; i < count; ++i)
                if (raws[i] >= 0) panel.knob(which[i], raws[i], now);
            relay = panel.relay();
            led = panel.delayLed();
            moving = panel.moving();
        }

        if (gpio && ((int) relay != relayWas || (int) led != ledWas))
        {
            gpio->write(relay, led);
            relayWas = relay;
            ledWas = led;
        }

        // asleep till an edge, or the next look: see the constants above. Without edges from the
        // kernel, every ms as ever
        if (! gpio || ! gpio->edges)
        {
            wake += std::chrono::milliseconds(1);
            const auto t = std::chrono::steady_clock::now();
            if (wake < t - std::chrono::milliseconds(20)) wake = t;   // fallen far behind: start again from now
            std::this_thread::sleep_until(wake);
        }
        else
        {
            const bool hand = held || now - inputMovedAt < inputSettles;
            const Ms longest = hand ? handOn : touching ? knobBusy : moving || ! knobBoard ? tick : knobSweep;
            const int ms = (int) std::clamp<Ms>(knobBoard ? nextKnobAt - nowMs() : longest, 1, longest);
            if (gpio->wait(ms, seen)) inputMovedAt = nowMs();
            wake = std::chrono::steady_clock::now();
        }
    }
}

void Hardware::screen()
{
    // the screen just switched on is given a moment before anything is drawn on it: what is
    // sent too soon can land half-drawn
    std::this_thread::sleep_for(std::chrono::milliseconds(150));

    Screen frame;
    uint8_t sent[Screen::width * Screen::pages] {};
    bool any = false;
    Ms refreshAt = 0;   // a page sent again whether it changed or not: one a second
    int refresh = 0;
    bool live = true;   // redrawn often: see the end of the loop

    // a page in one write: where it goes, each command byte marked as one (0x80), then its pixels
    std::vector<uint8_t> data = { 0x80, 0x21, 0x80, 0, 0x80, Screen::width - 1, 0x80, 0x22, 0x80, 0, 0x80, 0, 0x40 };
    const size_t header = data.size();
    data.resize(header + Screen::width);

    while (running)
    {
        {
            const std::lock_guard<std::mutex> hold(lock);
            panel.draw(frame, nowMs());
            live = panel.moving() || nowMs() - touched < 2000;
        }

        // the pages that changed - a whole screen takes a tenth of a second at 100 kHz - and once a
        // second one more whatever, so a page that went wrong is put right within eight. Not more
        // often: each page sent is a burst on the bus that the Codec Zero hears (docs/build-log.md)
        const Ms now = nowMs();
        const bool refreshing = now >= refreshAt;
        if (refreshing) refreshAt = now + 1000;
        for (int p = 0; p < Screen::pages && running; ++p)
        {
            uint8_t* was = sent + p * Screen::width;
            if (any && ! (refreshing && p == refresh) && std::memcmp(was, frame.page(p), Screen::width) == 0) continue;
            data[9] = data[11] = (uint8_t) p;
            std::memcpy(data.data() + header, frame.page(p), Screen::width);
            if (display->write(data)) std::memcpy(was, frame.page(p), Screen::width);
            else std::memset(was, 0xAA, Screen::width);   // not sent: send it again next time
        }
        any = true;
        if (refreshing) refresh = (refresh + 1) % Screen::pages;

        // 12 frames a second while the panel is touched or the screen moves by itself; else four,
        // till a touch wakes it. Each frame drawn is a wake of the Pi, and so a pulse of current
        // that the Codec Zero hears: at 25 a second it was a buzz while the panel was used
        std::unique_lock<std::mutex> hold(lock);
        if (running) screenWake.wait_for(hold, std::chrono::milliseconds(live ? 80 : 250));
    }
}

} // namespace panel
