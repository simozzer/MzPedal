# MzPedal

**A guitar multi-effect pedal** on a Raspberry Pi Zero 2 W: a **noise gate**, a **compressor**, an **octave**, an
**auto-wah**, a **drive**, a **bit crusher**, a **modulation**, a **delay** and a **reverb** (with a
**shimmer**), in that order - one at a time over the gate and the compressor as it comes, or each on or off on its own in
the full chain - set by its knobs and played; and, to practise with, a **tuner**, a **metronome**, a **drum machine** and a **looper**.

**The user manual**: [to read here, on GitHub](docs/MzPedal-user-manual.md), or [to print, as a PDF](docs/MzPedal-user-manual.pdf) - getting
started, each effect, the practice modes, combining effects and the presets ([its source](docs/manual/)).

**Where it is:** the program runs headless, takes the guitar in from a sound card and puts
the pedal out, and is driven by typed commands. The hardware is designed - a Pi Zero 2 W and a
Codec Zero in a Hammond 1590X, with eight knobs, an encoder and a screen, two footswitches,
true bypass, one input and one output: [docs/hardware.md](docs/hardware.md), with full
schematics, stripboard layouts and a drilling template. The program's side of it - the knobs, the switches, the relay
and the screen - is next, and will send the same commands.

## The effects

- **Noise gate**: first, so the hiss and whine the input picks up between notes are not driven
  up with the guitar. It listens through a low-pass, so a high whine counts for less than a note,
  opens at once, and closes over its release when the guitar falls 6 dB under the threshold.
  The delay and the reverb still ring out after it. Set the threshold on the screen (GATE
  THRESH shows what the gate hears, live): just over where the bar sits with the strings muted.
- **Compressor**: after the gate, so the hiss it shuts out is not brought up. It evens out the
  playing - the quiet notes up, the loud ones down - and a held note sustains as it dies away.
  In the menu: COMP, COMP SUSTAIN (how hard: from a gentle 2:1 over -10 dB to 10:1 over -50 dB,
  with a soft knee and the level made up to match), COMP ATTACK (fast clamps at once; slow lets
  each pick's attack through first) and COMP LEVEL (to match it on and off).
- **Octave**: one or two octaves down or up - one down, on its own, is a bass from a guitar;
  one up, with the guitar, a twelve-string. Chords too. The guitar is read back from a short
  delay line slower or faster than it went in, and each time the read head must jump back it
  lands where the wave matches what it is playing, so a held note stays one steady note. It is
  5 to 35 ms behind the guitar. Set from its mode (below).
- **Auto-wah**: a resonant filter whose peak follows how hard the strings are hit - up with the
  pick, down as the note dies - so each note says "wow". In the menu: WAH, and WAH SENS (how
  much playing opens it), WAH RANGE (how far up it goes) and WAH RES (how sharp, and so how
  vocal, its peak is). With the octave down, a synth bass.
- **Drive**: `od`, an overdrive in a Tube Screamer's way - the lows kept out of the clipping
  and the guitar mixed back under it; `dist`, a harder clip with more of the lows in; `fuzz`,
  the most gain and a lopsided clip. The clip is antialiased, so turned right up it does not
  fizz.
- **Bit crusher**: after the drive, the sound held down to a lower sample rate - so the highs
  fold back as clangy, metallic tones - and to fewer bits, for the grit of an old sampler or a
  game console. In the menu: CRUSH, CRUSH BITS (2 to 16), CRUSH RATE (0.5 to 48 kHz) and CRUSH
  MIX.
- **Modulation**: `chorus`, `flanger`, `vibrato` or `phaser`.
- **Delay**: up to two seconds, each repeat darker than the last. Turned, the time glides
  there as a tape's does; `wobble` is a tape's wow. At full feedback the repeats run away, but
  never past full scale.
- **Reverb**: a feedback delay network, 0.3 s to 10 s. **SHIMMER** in the menu feeds its tail back
  an octave up, so it rises, octave on octave, into a glowing pad as it fades.

Switched off, the drive and the modulation fade out over 10 ms; the delay and the reverb stop
taking the guitar in, and what they hold rings out.

## The tuner, the metronome, the drums, the looper, the octave and the presets

Hold the encoder down for a moment for the modes; push to choose one; hold again to go back
to the pedal.

- **Tuner**: the note played, large, and a needle in cents, A = 440 Hz. The pedal is silent while
  it listens. Push to leave.
- **Metronome**: a click, higher on the first beat of the bar. Turn for the tempo, push to start
  and stop, or tap the tempo on the **DELAY** footswitch: the click starts on the taps, and the
  DELAY LED flashes the beat. Its beats in a bar and its level are in the menu (CLICK BEATS,
  CLICK LEVEL). Leaving it stops it; the tempo is kept.
- **Drums**: the metronome as an 80s keyboard's rhythm section - rock, disco, funk, shuffle,
  swing, reggae, bossa, rhumba, samba, waltz, slow-rock and country, each a bar or two of
  kick, snare, hi-hats, rim, clave, congas, shaker and the rest, made as the drum machines of the
  time made them, from tones and hiss: nothing recorded to load. DELAY starts and stops them;
  push for the next of STYLE, TEMPO and LEVEL, turn to change it. Each style sets its own beats
  in a bar (a waltz three). Left, they play on, for the looper - whose count in then waits for
  their bar and counts in with them - and they are heard, never recorded into a loop. The
  metronome's mode stops them, for its click.
- **Looper**: up to two minutes, held in memory only - never written to the SD card, and gone
  when the pedal is switched off. **DELAY** records; pressed again, the loop plays round; again,
  it overdubs; again, it plays. Hold DELAY for a second to clear it. Push the encoder to stop,
  and again to play from the top; turn it for the loop's level. It records what the pedal
  plays, effects and all, so the loop keeps its sound when they are changed. The DELAY LED is
  lit while it records. Leaving it stops the loop, which is kept until cleared.

  To start and end the first recording in time, set it up while the looper is empty: push the
  encoder to move down the list and turn it to change the line picked. **COUNT IN** is off, or
  one to four bars of clicks before it records, from the downbeat after them; while it counts,
  the screen shows the beats to go, the LED flashes them, and DELAY or a push calls it off.
  **LENGTH** is free (DELAY ends it, as without) or one to sixteen bars: it stops recording by
  itself at the end of the last bar, to the sample, and plays round - or, if DELAY was
  pressed while it recorded, goes straight on to overdub. **TEMPO** and **BEATS** are the metronome's.
  **CLICK** is for the count only, or always: on through the loop, in time with it. The click is
  heard, never recorded.
- **Octave**: turn for which, from two octaves down to two up; push for the octave alone or
  with the guitar; **DELAY** switches it on and off, and its LED is lit while it is on. It stays
  as it is when the mode is left, so it plays with everything else, and the home screen shows
  it (OCT-1).
- **The chain, and the start**: as it comes, CHAIN (the menu's first line) is ONE: switching an
  effect on switches the others off, all but the gate and the compressor, which are on as made -
  one thing at a time, for a beginner. FULL is every effect on or off on its own. The pedal
  always starts simple - the chain at ONE, the gate as it was, the compressor and the reverb -
  and keeps the last sound for MY SOUND in the presets, until the simple one is changed.
- **Presets**: twelve whole sounds, the user manual's "Twelve sounds to start from" - turn to
  pick, push to load. Each sets every effect at once, all off but its own, and leaves the gate,
  LEVEL, the metronome and the looper as they are. MY SOUND, at the top, puts back the sound
  from before them - and, just switched on, the sound from before it was switched off. DEFAULT,
  next to it and where the list opens, is every effect off but the gate and the compressor: the
  plain guitar, to start a sound from or to loop over. Changed after, a preset is the player's
  own sound, kept like any other.
## The commands

One a line, typed at the program, or sent to it while it runs as a service:

    echo "drive-gain 70" > /run/mzpedal/control

A control alone says where it is; an effect's name alone shows all of it:

| | |
|---|---|
| `gate` on, off or toggle; `gate-thresh` -90 to -20 dB, `gate-release` 20-1000 ms | the guitar quieter than the threshold is shut out; how long it takes to close |
| `comp` on, off or toggle; `comp-sustain` 0-100, `comp-attack` fast or slow, `comp-level` -12 to +12 dB | how hard it evens the playing out; whether the pick's attack gets through first; its output |
| `octave` on, off or toggle; `octave-shift` -2, -1, +1 or +2; `octave-mix` 0-100 | which octave; the guitar to all octave (100 with -1: a bass) |
| `wah` on, off or toggle; `wah-sens`, `wah-range`, `wah-res` 0-100 | how much playing opens it; how far up; how sharp its peak |
| `drive` on, off or toggle; `drive-type` od, dist or fuzz | |
| `drive-gain` 0-100, `drive-tone` 0-100, `drive-level` -24-12 dB | how hard; dark to bright; its output |
| `crush` on, off or toggle; `crush-bits` 2-16, `crush-rate` 0.5-48 kHz, `crush-mix` 0-100 | the bits and sample rate it is held down to; how much |
| `mod` on, off or toggle; `mod-type` chorus, flanger, vibrato or phaser | |
| `mod-rate` 0.05-10 Hz, `mod-depth` 0-100 | how fast and how far it sweeps |
| `mod-fdbk` 0-100, `mod-mix` 0-100 | the flanger's and the phaser's feedback; the guitar to all modulated |
| `delay` on, off or toggle; `delay-time` 20-2000 ms | |
| `delay-fdbk` 0-100, `delay-tone` 0-100, `delay-mix` 0-100, `delay-wobble` 0-100 | how many repeats; their tone; how loud; a tape's wow |
| `reverb` on, off or toggle | |
| `reverb-decay` 0-100, `reverb-tone` 0-100, `reverb-mix` 0-100, `reverb-pre` 0-100 ms | 0.3 s to 10 s; dark to bright; how loud; the gap before it |
| `reverb-shimmer` 0-100 | the tail fed back an octave up |
| `level` -24-12 dB | the pedal's output |
| `metro` on, off or toggle; `metro-bpm` 30-300 | the metronome, and its tempo (`metro` itself is never saved) |
| `metro-beats` 1-12, `metro-level` -40-0 dB | beats in a bar, the first accented; how loud it clicks, or the drums play |
| `metro-style` click or a style; `drums` a style, on or off | what the metronome plays: its click, or a drum style (which sets its own beats); drums starts and stops it as the drum machine |
| `loop` press, stop, play or clear; `loop-level` -24-6 dB | the looper: press is DELAY's (record, play, overdub, play); the loop's level |
| `loop-count` 0-4, `loop-bars` 0-16, `loop-click` count or always | bars counted in (0, none); the first recording's bars (0, free); the click for the count only, or through the loop |
| `preset` 0-12, default or back | a whole sound, every effect set (`preset` alone lists them); 0 or default, every effect off but the gate and the compressor; back to the sound before them, or just started, to the last sound |
| `chain` one or full | one effect at a time over the gate and the compressor, or each on its own |
| `bypass` on, off or toggle | a soft bypass: faded over 5 ms, never a click |
| `show`, `status`, `save`, `help`, `quit` | everything; the sound card, CPU and dropouts |

The settings save themselves five seconds after they stop changing, as the same commands, one
a line: see "The settings on a read-only card", below.

## On the Pi

On a Raspberry Pi Zero 2 W (or a 3, 4 or 5) with 64-bit Raspberry Pi OS Lite, Bookworm or
later: download `MzPedal-<version>-linux-arm64.tar.gz`, unpack it, and

    sudo ./install.sh

That installs it as a service that starts at boot, and starts again if it ever stops, with
real-time priority for the audio and the CPU held at full speed. Then:

    mzpedal --list                  the sound cards there are
    sudo nano /etc/default/mzpedal  which one, the block size and how many the card holds
    sudo systemctl restart mzpedal
    journalctl -u mzpedal -f        what it says
    echo status > /run/mzpedal/control

`status` says the CPU it takes, any dropouts, the delay through it, and whether the audio got
real-time priority. **First, on the Pi itself, run `PedalCheck --bench`**: it says how much of
one core the pedal takes, at 32, 64 and 128 samples a block. On a desktop PC it is under 1%.

To try it at a desk without the service, stop that (`sudo systemctl stop mzpedal`) and run
`mzpedal --device <part of the card's name>`, typing the commands.

### The settings on a read-only card

The settings are saved five seconds after the last change, as two copies in
`/var/lib/mzpedal` (`settings-1.txt` and `settings-2.txt`), each ending with a line that
checks it. A save goes over the older copy, so a power cut while saving leaves the other one
whole; at start the newest whole copy is read, and with none the pedal starts from its
defaults.

With the card read-only (Raspberry Pi OS's overlay file system), `/var/lib/mzpedal` would be in
memory and lost at each power-off. So it can be a small partition of its own, which
`mzpedal-store.service` checks with `e2fsck` at each boot, repairs if it can, and otherwise
makes again, empty, before mounting it. A few MB is plenty; a card written by Raspberry Pi
Imager usually has some unused before its first partition (`sudo sfdisk -F /dev/mmcblk0`
lists it). With the overlay off, using that space, here sectors 2048 to 16383:

    sudo dd if=/dev/mmcblk0 of=mbr-backup.bin bs=512 count=1     # the partition table, kept
    echo "2048,14336,83" | sudo sfdisk --append --no-reread /dev/mmcblk0
    sudo partx -a --nr 3 /dev/mmcblk0
    sudo blkid -s PARTUUID -o value /dev/mmcblk0p3              # e.g. 9b0aacc9-03

then in `/etc/default/mzpedal`, `MZPEDAL_STORE=/dev/disk/by-partuuid/<that>`, and
`sudo systemctl restart mzpedal-store mzpedal`: it is made and mounted, and the settings from
before are copied onto it. `journalctl -u mzpedal-store` says what it found at each boot.

## Building

Beside this repository: [JUCE](https://github.com/juce-framework/JUCE) 9.0.2 (`../JUCE`).

    .\build.ps1                 Windows: the checks, then the program, to try at the desk
    .\build.ps1 -Bench          and the benchmark

On Linux, or on the Pi itself (`sudo apt install g++ cmake ninja-build pkg-config libasound2-dev
libfreetype-dev libfontconfig1-dev`; the font libraries are only for JUCE's build helper, which
Raspberry Pi OS Lite lacks):

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2
    ./build/PedalCheck --bench

On a Pi Zero 2 W, first `export CMAKE_BUILD_PARALLEL_LEVEL=1`: JUCE builds a helper,
juceaide, inside the configure step, and without it compiles six files at once, more than
512 MB holds, so it swaps to the SD card and crawls. Then `-j2` (or `-j1` if it is `Killed`)
for the build itself. It takes 30-60 minutes, longer on a slow card.

GitHub builds and checks it for arm64 and x86_64 on every push, and packs the arm64 build as
the download (`.github/workflows/linux.yml`).

## Layout

    Source/Main.cpp        the program: the sound card, the commands, the service's chores
    Source/Pedal/          the pedal - plain C++, no JUCE
      Effects.h/.cpp       the drive, the modulation, the delay and the reverb
      Pedal.h/.cpp         the four in a chain, the level and the bypass
      Commands.h/.cpp      the commands, and the settings saved as them
    Tests/PedalCheck.cpp   the checks, and the benchmark
    linux/                 the service, its settings and install.sh

## Licence

Created by Simon Moscrop. Free software under the GNU AGPL v3; see [LICENSE](LICENSE).

ALG SOFTWARE® is a registered trademark of Simon Moscrop.
