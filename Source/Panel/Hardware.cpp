// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#include "Hardware.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

#include <fcntl.h>
#include <linux/gpio.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace panel
{

namespace
{
    // the Pi's pins, by BCM number
    constexpr unsigned encoderA = 5, encoderB = 6, encoderPush = 17, delaySwitchPin = 16, onSwitchPin = 26;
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
        0xDA, 0x12, 0x81, 0xCF,   // how its rows are wired; contrast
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
        gpio_v2_line_request in {};
        const unsigned inPins[] = { encoderA, encoderB, encoderPush, delaySwitchPin, onSwitchPin };
        for (unsigned i = 0; i < 5; ++i) in.offsets[i] = inPins[i];
        in.num_lines = 5;
        std::strncpy(in.consumer, "mzpedal", sizeof in.consumer - 1);
        in.config.flags = GPIO_V2_LINE_FLAG_INPUT | GPIO_V2_LINE_FLAG_BIAS_PULL_UP;
        if (ioctl(chipFd, GPIO_V2_GET_LINE_IOCTL, &in) != 0) return false;
        inputsFd = in.fd;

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
        bits = (unsigned) v.bits;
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
    running = false;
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
    int nextKnob = 0;
    unsigned tick = 0;
    int relayWas = -1, ledWas = -1;
    auto wake = std::chrono::steady_clock::now();

    while (running)
    {
        const Ms now = nowMs();

        unsigned bits = 0x1F;   // all open, as the pull-ups hold them
        if (gpio && ! gpio->read(bits)) bits = 0x1F;
        const int clicks = encoder.feed(bits & 1, bits & 2);
        pushed.feed(! (bits & 4), now);
        delayPressed.feed(! (bits & 8), now);
        const bool onSw = onPressed.feed(! (bits & 16), now);

        // a knob every other ms: all eight sixty times a second, and the bus left free half the time
        int raw = -1;
        const bool knobTime = (++tick & 1) == 0;
        if (knobBoard && knobTime) raw = knobBoard->knob(Panel::knobs[nextKnob].channel);

        bool relay = false, led = false;
        {
            const std::lock_guard<std::mutex> hold(lock);
            if (clicks != 0) panel.turn(clicks, now);
            panel.encoderButton(pushed.down(), now);   // a push on letting go, or a hold
            panel.delayButton(delayPressed.down(), now);   // a press at once; in the looper, a hold clears
            if (onSw) panel.onSwitch(now);
            if (raw >= 0) panel.knob(nextKnob, raw, now);
            relay = panel.relay();
            led = panel.delayLed();
        }
        if (knobTime) nextKnob = (nextKnob + 1) % 8;

        if (gpio && ((int) relay != relayWas || (int) led != ledWas))
        {
            gpio->write(relay, led);
            relayWas = relay;
            ledWas = led;
        }

        wake += std::chrono::milliseconds(1);
        const auto t = std::chrono::steady_clock::now();
        if (wake < t - std::chrono::milliseconds(20)) wake = t;   // fallen far behind: start again from now
        std::this_thread::sleep_until(wake);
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
    int refresh = 0;   // the page sent again whether it changed or not, one each frame

    // a page in one write: where it goes, each command byte marked as one (0x80), then its pixels
    std::vector<uint8_t> data = { 0x80, 0x21, 0x80, 0, 0x80, Screen::width - 1, 0x80, 0x22, 0x80, 0, 0x80, 0, 0x40 };
    const size_t header = data.size();
    data.resize(header + Screen::width);

    while (running)
    {
        {
            const std::lock_guard<std::mutex> hold(lock);
            panel.draw(frame, nowMs());
        }

        // the pages that changed - a whole screen takes a tenth of a second at 100 kHz - and one
        // more each time round whatever, so a page that went wrong is put right within a second
        for (int p = 0; p < Screen::pages && running; ++p)
        {
            uint8_t* was = sent + p * Screen::width;
            if (any && p != refresh && std::memcmp(was, frame.page(p), Screen::width) == 0) continue;
            data[9] = data[11] = (uint8_t) p;
            std::memcpy(data.data() + header, frame.page(p), Screen::width);
            if (display->write(data)) std::memcpy(was, frame.page(p), Screen::width);
            else std::memset(was, 0xAA, Screen::width);   // not sent: send it again next time
        }
        any = true;
        refresh = (refresh + 1) % Screen::pages;

        std::this_thread::sleep_for(std::chrono::milliseconds(40));
    }
}

} // namespace panel
