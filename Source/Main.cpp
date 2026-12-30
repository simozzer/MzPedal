// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// The pedal's program: no window, the sound card's input through the effects and out again.
// It is driven by commands, one a line,
// typed at it - or, on the pedal, sent by its knobs and footswitches - and keeps its settings
// itself, so it comes back as it was however the power goes.
//
//     mzpedal --list                     the sound cards
//     mzpedal [--device <part of its name>] [--rate 48000] [--buffer 64] [--input 1]
//                 [--settings <file>] [--control <pipe>]
//

#include <juce_audio_devices/juce_audio_devices.h>

#include "Pedal/Commands.h"
#include "Pedal/Pedal.h"
#include "Pedal/Store.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <csignal>
#include <fstream>
#include <iostream>
#include <mutex>
#include <thread>

#if JUCE_LINUX
 #include "Panel/Hardware.h"
 #include <pthread.h>
 #include <sched.h>
 #include <sys/mman.h>
 #include <sys/stat.h>
 #include <unistd.h>
#endif

namespace
{
std::atomic<bool> quitWanted { false };
void onSignal(int) { quitWanted = true; }

std::mutex printing;
void say(const juce::String& s)
{
    const std::lock_guard<std::mutex> hold(printing);
    std::cout << s << std::endl;
}

struct Options
{
    juce::String device, type, control;   // control: a named pipe to take commands from
    double rate = 48000.0;
    int buffer = 64;
    int periods = 0;   // the blocks the sound card holds; 0, its own way (JUCE: 4)
    int input = 0;   // which input the guitar is on, from 0
    bool list = false, help = false, panel = true;
    juce::File settings = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                              .getChildFile("MzPedal").getChildFile("settings.txt");
};

Options parse(int argc, char* argv[])
{
    Options o;
    for (int i = 1; i < argc; ++i)
    {
        const juce::String a(argv[i]);
        const bool more = i + 1 < argc;
        if (a == "--list") o.list = true;
        else if (a == "--help" || a == "-h") o.help = true;
        else if (a == "--device" && more) o.device = argv[++i];
        else if (a == "--type" && more) o.type = argv[++i];
        else if (a == "--rate" && more) o.rate = juce::String(argv[++i]).getDoubleValue();
        else if (a == "--buffer" && more) o.buffer = juce::String(argv[++i]).getIntValue();
        else if (a == "--periods" && more) o.periods = juce::jlimit(2, 8, juce::String(argv[++i]).getIntValue());
        else if (a == "--input" && more) o.input = juce::jmax(0, juce::String(argv[++i]).getIntValue() - 1);
        else if (a == "--control" && more) o.control = argv[++i];
        else if (a == "--no-panel") o.panel = false;
        else if (a == "--settings" && more) o.settings = juce::File::getCurrentWorkingDirectory().getChildFile(argv[++i]);
        else { say("not understood: " + a + " (--help says what is)"); o.help = true; }
    }
    return o;
}

const char* usage =
    "MzPedal: a guitar multi-effect - drive, modulation, delay and reverb.\n"
    "\n"
    "  --list               the sound cards, then stop\n"
    "  --device <name>      the sound card, by any part of its name (default: the system's)\n"
    "  --type <name>        its kind: ALSA on Linux, Windows Audio or ASIO on Windows\n"
    "  --rate <hz>          the sample rate (48000)\n"
    "  --buffer <samples>   the block size: smaller is less delay, if the Pi keeps up (64)\n"
    "  --periods <n>        Linux: the blocks the sound card holds, 2 to 8 (4): fewer is less delay,\n"
    "                       with less time to spare\n"
    "  --input <n>          which input the guitar is on, from 1 (1)\n"
    "  --settings <file>    where the settings are kept: as <file>-1 and -2, the newer whole one read\n"
    "  --control <pipe>     Linux: commands from a named pipe too, for the service\n"
    "  --no-panel           Linux: leave the Pi's knobs, footswitches, relay and screen alone\n"
    "\n"
    "Then type commands, one a line; help lists them.";

//
// The sound card's callback: the guitar in, the pedal, and the same out of every output.
//
class Audio final : public juce::AudioIODeviceCallback
{
public:
    Audio(pedal::Pedal& p, int in) : pedal(p), input(in) {}

    std::atomic<int> realtime { -1 };   // whether the audio thread got real-time priority: -1 not yet asked

    void audioDeviceAboutToStart(juce::AudioIODevice* d) override
    {
        const int block = juce::jmax(d->getCurrentBufferSizeSamples(), 64);
        silence.assign((size_t) juce::jmax(block, 4096), 0.0f);
        pedal.prepare(d->getCurrentSampleRate(), block);
        asked = false;
    }

    void audioDeviceStopped() override {}

    void audioDeviceIOCallbackWithContext(const float* const* in, int numIn, float* const* out, int numOut,
                                          int n, const juce::AudioIODeviceCallbackContext&) override
    {
        if (! asked) raisePriority();
        if (numOut < 1 || out[0] == nullptr) return;

        const float* guitar = input < numIn && in[input] != nullptr ? in[input] : nullptr;
        if (guitar == nullptr || (size_t) n > silence.size())
        {
            for (int c = 0; c < numOut; ++c)
                if (out[c] != nullptr) juce::FloatVectorOperations::clear(out[c], n);
            if (guitar == nullptr && (size_t) n <= silence.size()) guitar = silence.data();
            else return;
        }

        pedal.process(guitar, out[0], n);
        for (int c = 1; c < numOut; ++c)
            if (out[c] != nullptr) juce::FloatVectorOperations::copy(out[c], out[0], n);
    }

private:
    // On Linux, the audio thread to real-time - JUCE asks only for high. Done once, from the
    // thread itself. It needs the right to (LimitRTPRIO in the service, or rtprio in limits.conf).
    void raisePriority()
    {
        asked = true;
       #if JUCE_LINUX
        sched_param p {};
        p.sched_priority = 80;
        realtime = pthread_setschedparam(pthread_self(), SCHED_FIFO, &p) == 0 ? 1 : 0;
       #else
        realtime = 1;   // left to the system's own audio
       #endif
    }

    pedal::Pedal& pedal;
    int input;
    bool asked = false;
    std::vector<float> silence;
};

//
// The message thread's chores, a few times a second: stopping when asked, saving the settings
// once they have stopped changing, and the status line kept up to date.
//
class Chores final : public juce::Timer
{
public:
    Chores(pedal::Pedal& p, pedal::Commands& c, juce::AudioDeviceManager& d, Audio& a, pedal::Store& s, juce::File f)
        : pedal(p), commands(c), devices(d), audio(a), store(s), file(std::move(f)), saved(p.revision())
    {
        updateStatus();
        startTimer(250);
    }

    juce::String status() const
    {
        const std::lock_guard<std::mutex> hold(statusLock);
        return statusLine;
    }

    // to the card, as two copies (Store); `always`, even if nothing has changed
    void saveNow(bool always = true)
    {
        if (! always && pedal.revision() == saved) return;
        file.getParentDirectory().createDirectory();
        const bool ok = store.write(commands.save());
        if (! ok && ! failedBefore) say("could not save the settings beside " + file.getFullPathName());
        failedBefore = ! ok;
        saved = pedal.revision();
    }

    void timerCallback() override
    {
        if (quitWanted.load())
        {
            juce::MessageManager::getInstance()->stopDispatchLoop();
            return;
        }

        // saved five seconds after the last change - a knob, a menu setting, a footswitch - so
        // turning a knob is one write to the card, not a stream of them
        const unsigned now = pedal.revision();
        if (now != lastSeen) { lastSeen = now; quietFor = 0; }
        else if (now != saved && ++quietFor >= saveAfter) saveNow();

        updateStatus();
    }

private:
    void updateStatus()
    {
        juce::String s;
        if (auto* d = devices.getCurrentAudioDevice())
        {
            const double rate = d->getCurrentSampleRate();
            const int through = d->getInputLatencyInSamples() + d->getOutputLatencyInSamples() + pedal::Pedal::latency();
            s << d->getTypeName() << ": " << d->getName() << ", " << juce::String(rate / 1000.0, 1) << " kHz, "
              << d->getCurrentBufferSizeSamples() << " samples a block\n"
              << "delay through it about " << juce::String(1000.0 * through / rate, 1) << " ms; "
              << "CPU " << juce::String(devices.getCpuUsage() * 100.0, 1) << "%; "
              << "dropouts " << juce::String(juce::jmax(0, d->getXRunCount())) << "; "
              << "real-time " << (audio.realtime.load() > 0 ? "yes" : audio.realtime.load() == 0 ? "NO (see the README)" : "-");
        }
        else s = "no sound card open";

        const std::lock_guard<std::mutex> hold(statusLock);
        statusLine = s;
    }

    pedal::Pedal& pedal;
    pedal::Commands& commands;
    juce::AudioDeviceManager& devices;
    Audio& audio;
    pedal::Store& store;
    juce::File file;
    unsigned saved, lastSeen = 0;
    int quietFor = 0;
    bool failedBefore = false;   // a failure said once, not every five seconds
    static constexpr int saveAfter = 20;   // timer ticks of a quarter of a second: five seconds
    mutable std::mutex statusLock;
    juce::String statusLine;
};

void list(juce::AudioDeviceManager& devices)
{
    for (auto* type : devices.getAvailableDeviceTypes())
    {
        type->scanForDevices();
        say(type->getTypeName() + ":");
        for (const auto& n : type->getDeviceNames(true))  say("  in   " + n);
        for (const auto& n : type->getDeviceNames(false)) say("  out  " + n);
    }
}
} // namespace

int main(int argc, char* argv[])
{
    const Options o = parse(argc, argv);
    if (o.help) { say(usage); return 0; }

    juce::MessageManager::getInstance();
    juce::AudioDeviceManager devices;

    if (o.list)
    {
        list(devices);
        juce::MessageManager::deleteInstance();
        return 0;
    }

   #if JUCE_LINUX
    // kept in memory, so a page coming back from the card never holds up the sound
    if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0) say("could not lock the program into memory (LimitMEMLOCK)");
   #endif

    pedal::Pedal pedal;
    pedal::Commands commands(pedal);
    // the settings, if any whole ones can be found; if not, the defaults, and it starts anyway
    pedal::Store store(o.settings.getFullPathName().toStdString());
    {
        std::string text, said;
        if (store.read(text, said))
        {
            const int failed = commands.load(text);
            if (failed > 0) said += " (" + std::to_string(failed) + " lines not understood)";
            commands.startSimple();
            said += "; started simple - MY SOUND in the presets (preset back) puts the last sound back";
        }
        say(juce::String(said));
    }

    if (o.type.isNotEmpty()) devices.setCurrentAudioDeviceType(o.type, false);

    // the sound card by any part of its name - ALSA's are long - the first that has it; its
    // inputs and outputs found apart, as Windows names them apart
    juce::String inName = o.device, outName = o.device;
    if (o.device.isNotEmpty())
    {
        if (devices.getCurrentDeviceTypeObject() == nullptr && ! devices.getAvailableDeviceTypes().isEmpty())
            devices.setCurrentAudioDeviceType(devices.getAvailableDeviceTypes()[0]->getTypeName(), false);
        if (auto* type = devices.getCurrentDeviceTypeObject())
        {
            type->scanForDevices();
            auto match = [&o] (const juce::StringArray& names)
            {
                if (names.contains(o.device)) return o.device;
                for (const auto& n : names)
                    if (n.containsIgnoreCase(o.device)) return n;
                return o.device;
            };
            inName = match(type->getDeviceNames(true));
            outName = match(type->getDeviceNames(false));
        }
    }

    // JUCE asks ALSA for four blocks; the build patches it to ask for this many instead (see
    // .github/workflows/linux.yml), which is most of the delay through the pedal
   #if JUCE_LINUX
    if (o.periods > 0) setenv("MZPEDAL_ALSA_PERIODS", std::to_string(o.periods).c_str(), 1);
   #endif

    juce::AudioDeviceManager::AudioDeviceSetup want;
    want.inputDeviceName = inName;
    want.outputDeviceName = outName;
    want.sampleRate = o.rate;
    want.bufferSize = o.buffer;
    want.useDefaultInputChannels = false;
    want.inputChannels.setBit(o.input);
    want.useDefaultOutputChannels = true;

    const auto error = devices.initialise(o.input + 1, 2, nullptr, true, outName, &want);
    if (error.isNotEmpty())
    {
        say("no sound card: " + error);
        juce::MessageManager::deleteInstance();
        return 1;
    }

    Audio audio(pedal, o.input);
    devices.addAudioCallback(&audio);

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    {
        Chores chores(pedal, commands, devices, audio, store, o.settings);

        if (auto* d = devices.getCurrentAudioDevice())
            say("MzPedal on " + d->getName() + " - type help for the commands");

        // a command, from wherever it came; false once it is quit
        auto handle = [&commands, &chores] (const std::string& line)
        {
            const auto w = juce::String(line).trim().toLowerCase();
            if (w == "quit" || w == "exit") { quitWanted = true; return false; }
            if (w == "status") say(chores.status());
            else if (w == "save")
            {
                juce::MessageManager::callAsync([&chores] { chores.saveNow(); });
                say("saved");
            }
            else if (const auto reply = commands.run(line); ! reply.empty()) say(reply);
            return true;
        };

        // from whoever is at the terminal; under the service there is nobody, and this simply ends
        std::thread([handle]
        {
            for (std::string line; std::getline(std::cin, line);)
                if (! handle(line)) return;
        }).detach();

       #if JUCE_LINUX
        // and from a named pipe, for the pedal running as a service: echo drive 100 > it. Each
        // writer's lines are run, then it waits for the next; the replies go to the journal.
        if (o.control.isNotEmpty())
        {
            const auto path = o.control.toStdString();
            ::unlink(path.c_str());
            if (::mkfifo(path.c_str(), 0660) != 0) say("could not make the control pipe " + o.control);
            else
            {
                say("commands also from " + o.control);
                std::thread([handle, path]
                {
                    for (;;)
                    {
                        std::ifstream pipe(path);   // waits here for a writer
                        for (std::string line; std::getline(pipe, line);)
                            if (! handle(line)) return;
                    }
                }).detach();
            }
        }
       #endif

       #if JUCE_LINUX
        // the Pi's panel: the knobs, footswitches, encoder, relay and screen, as many as are there
        panel::Hardware hardware(pedal, commands);
        if (o.panel)
        {
            std::string found;
            const bool any = hardware.start(found);
            say(juce::String(any ? "panel: " : "no panel: ") + juce::String(found));
        }
       #endif

        juce::MessageManager::getInstance()->runDispatchLoop();

        devices.removeAudioCallback(&audio);
        chores.saveNow(false);   // only if there is something not yet saved
    }

    devices.closeAudioDevice();
    juce::MessageManager::deleteInstance();
    std::_Exit(0);   // the terminal's thread may still be waiting on a line that will never come
}
