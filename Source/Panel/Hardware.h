// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.

#pragma once

#include "Panel.h"

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace panel
{

//
// The panel's hardware on the Raspberry Pi, Linux only, and the threads that run it:
//
//   the encoder, its push and the footswitches   GPIO inputs, pulled up: woken by their edges, then sampled every ms
//   the relay and the DELAY LED                  GPIO outputs
//   the knobs                                    an ADS7830 at 0x48, on I2C bus 1
//   the screen                                   an SSD1306 at 0x3C or 0x3D, on the same bus
//
// The GPIO through the kernel's character device, the I2C through /dev/i2c-1: nothing to
// install. Whatever is missing is said, and the rest carries on - a Pi with only a sound card
// still plays.
//
// Stopped, it lets go of the relay - the true bypass - and blanks the screen.
//
class Hardware
{
public:
    Hardware(pedal::Pedal&, pedal::Commands&);
    ~Hardware();

    // what it found, a line for the journal; false if it found none of it
    bool start(std::string& found);
    void stop();

private:
    void inputs();   // the encoder, switches and knobs: one thread
    void screen();   // the screen, slow over I2C: its own

    struct Gpio;
    struct I2c;
    std::unique_ptr<Gpio> gpio;
    std::unique_ptr<I2c> knobBoard, display;

    std::mutex lock;   // the panel, between the two threads
    std::condition_variable screenWake;   // the screen thread, woken when the panel is touched
    Ms touched = -100000;                 // when it last was, under the lock
    Panel panel;
    std::atomic<bool> running { false };
    std::thread inputThread, screenThread;
};

} // namespace panel
