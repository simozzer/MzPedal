# Build log: where the build is up to

Progress through [wiring-sheet.md](wiring-sheet.md), what has been fixed, and what is open.

## Stages passed

- **1. Power.** U+ 5.1 V, VREF 5.86 V (12 V supply).
- **2. The Pi alone.** `get_throttled` 0x0 after 5 minutes of load; 66 °C at most.
  Again after the U1 fix: 0x0, U+ 5.11 V under load, about 40 °C.
- **3. Audio (December 2026).** With the drive off the guitar sounds like plain guitar, at
  about its own level, with no whine: the whine and the low level came from the mirrored U1,
  not a ground loop. The drive works. See below for how it was found.

## Fixed so far

- **The supply was centre-positive.** D1 blocked it, which is what D1 is for. Now a centre-negative supply.
- **The buck's 5V wire (J2c) was in A7**, a spare strip. It is now in **A8**. Row 8 to GND was checked: OL from A8 to A22.
- **A jack wire was on the wrong lug.** The jacks now beep tip to J3/J4 and sleeve to GND.
- **A stray cut at E4** broke row 4 (the bypass line). It is bridged on the copper side, D4 to F4.
- **The Pi lost its Wi-Fi settings**, probably from the power being pulled while it was running. Set up again. From now on: `sudo poweroff` before unplugging.
- **The Codec Zero set up for AUX IN and AUX OUT:**
  `sudo alsactl restore -f Pi-Codec/Codec_Zero_AUXIN_record_and_HP_playback.state`, then
  `sudo alsactl store`. The "use case configuration" errors it prints are harmless.
- **A bridge on the hub joined the ON footswitch line to the relay line** (A9/A10, X9/X10):
  the switch test read the relay output back as presses. Cut; both footswitches now give one
  clean press and release each (`~/switchtest.sh`, a loop on `pinctrl` that toggles the LEDs).
- **The knobs are wired in a different order** from the wiring sheet, and it is to be dealt
  with in software, not by rewiring. Seen from the front, the top row is A3 A2 A1 A0 and the
  bottom row A7 A6 A5 A4 (the sheet has A0..A3 and A4..A7, left to right). The knob code must
  read them in that order. All eight read the full range (`~/knobtest.py`).
- **The footswitches are wired the other way round** from the wiring sheet: the switch under
  the DELAY LED is on BCM 26 (P37) and the one under the ON LED on BCM 16 (P36). Dealt with in
  software (v0.6.0, `Hardware.cpp`), not by rewiring.
- **The panel software is written** (`Source/Panel/`, December 2026): checked on the Pi with
  `PedalCheck`, and its hardware found there (GPIO, the knobs at 0x48, the screen at 0x3D).
  To install: a GitHub build, then the release's package on the Pi.
- **The screen is at 0x3D**, not 0x3C. I2C was switched on with `raspi-config nonint do_i2c 0`.
- **The block size raised from 32 to 128** in `/etc/default/mzpedal`.

The wiring is solid-core wire, so the joints are glued and the boards are moved on a card.

## Stage 3, audio: where it stands

- **Hardware bypass works:** links in K1 at D4–D5 and G4–G5 give clean guitar.
- **The effects path, with links at D5–D6 and G5–G6, gives:**
  - the guitar, but **far quieter** than the guitar straight into the amp
  - a **high-pitched whine** whose pitch follows the block size (higher at 32, lower at 128)
  - a **slow low tone** when the amp is turned up
- **The whine stops when the program stops**, and is quieter with `level -24`, so it is
  in the audio the Codec Zero takes in. It is still there with the program's own bypass on
  (`echo bypass on`), so it comes in on AUX IN.
- **The program is fine:** 0 dropouts, CPU 9.4%, real-time yes.
- **The Codec Zero mixer is right:** Aux 0 dB, Mixin PGA +6 dB, ADC and DAC 0 dB, the mics off,
  Mixout from the DAC only, Headphone (the AUX OUT) −8 dB.

The guess: the whine is the Pi's current pulses, one each block, coming back through the
Codec Zero's ground wires (a ground loop through the micro-USB lead and the buck). The low
level and the slow tone: maybe a cracked joint, or the TL071 not sitting at VREF.

Commands to the program go through sudo: `echo <command> | sudo tee /run/mzpedal/control`.
Check that the level was put back to `level 0` after the −24 test.

## Found: the main board was built mirrored (December 2026)

The low level, and the buffer's output stuck near 11 V, came from **U1 sitting mirror-image in
its socket**. The board had been lettered from the copper side, where the columns run
backwards; every part went in by hole name, so every connection was right, except the TL071's
pins: with its notch at the top, pin 1 landed in Z14 instead of W14. The chip then had the 9 V on
an input and no ground, so it stayed cold and its output read near the supply.

On the way, these turned out **not** to be the cause: the TL071 itself (several read the same),
the socket, C6 (ceramic is fine), the latch-up theory, and the strip check (all passed).
Learned too: flux residue near pin 3 (rows 14-21) can leak enough to shift it: clean with IPA.
Never solder with the power on: one chip may have been damaged that way; it is set aside.

On this mirrored board the relay K1's two contact sets swap places, which works, but its coil is
reversed: check on the bench whether the TQ2-5V clicks with 5 V on pin 10 and 0 V on pin 1.

**Deciding between:**
- **Rebuild the main board** on new stripboard, lettered from the component side (column A on
  the left there), and checked against the drawing before each step.
- **Keep this board, with U1 on a small adapter board** wired by pin number: pin 2 to W15,
  3 to W16, 4 to W17, 6 to Z16, 7 to Z15; pins 1, 5 and 8 not connected. The same for K1 if
  its coil cares which way round it is.

**Done for now: kept this board, with U1's legs bent back** so the chip sits mirrored to suit
it. On the bare board (DC jack only) VREF reads 5.88 V and Z16 5.9 V. On the way, R1 turned out
to be 100k, not 10k, which had put VREF at 1 V; it is now 10k. K1's coil polarity is still to
check.

**The effects path works** (bent-leg U1, links D5–D6 and G5–G6): the guitar goes silent when
the service stops, and the fuzz is obvious. It had sounded clean because `bypass on`, from the
whine tests, was saved in the settings; `bypass off` fixed it. At `drive-gain 100` the guitar
squeals (the pickups hear the amp) and there is some low hum with the input unplugged.

A two-sided version of the board diagrams (component side and copper side, pin 1 marked) is
kept in `git stash` as "two-sided board diagrams", if wanted later.

The meter (Schneider IMT23112): diode and beep are one setting, "1" means open, a diode shows
its drop in mV; on volts its input is about 1 MOhm, so pin 3 (fed through 2M2) reads low.

## The SD card is read-only (December 2026)

Since v0.4.0 the Pi runs with Raspberry Pi OS's **overlay file system**, so pulling the power
cannot corrupt the card: the card (`/dev/mmcblk0p2`) is mounted read-only under
`/media/root-ro`, and everything written after boot goes to RAM and is lost at power-off. The
boot partition is read-only too. Set up with `sudo raspi-config nonint do_overlayfs 0`, which
installed `overlayroot` and put `overlayroot=tmpfs` at the front of `/boot/firmware/cmdline.txt`.

What that means:
- **The pedal's settings** go to a partition of their own, which the overlay does not cover
  (since v0.5.0; before it, they lasted only until the power went). See below.
- The system's logs start again at each boot.
- The Wi-Fi networks, the home one and the phone's hotspot (WP20), were saved before, so they
  stay.

**To check:** `findmnt /` shows `overlayroot`; `sudo raspi-config nonint get_overlay_now` says 0.

**To install a new release, or change anything for good:**
1. `sudo raspi-config nonint do_overlayfs 1`, then `sudo reboot`: the card is writable again.
   (Running it again once rebooted also makes the boot partition writable, which an `apt
   upgrade` of the kernel needs.)
2. Install the release, and set the pedal's settings as they should start.
3. `sudo raspi-config nonint do_overlayfs 0`, then `sudo reboot`: read-only again.

### The settings partition (v0.5.0)

The card had 7 MB unused before the boot partition (sectors 2048 to 16383, all zeros). It is
now partition 3, `/dev/mmcblk0p3` (PARTUUID `9b0aacc9-03`), named in `/etc/default/mzpedal` as
`MZPEDAL_STORE`. At each boot `mzpedal-store.service` checks it with `e2fsck`, repairs it if it
can (from a copy of its superblock if need be), otherwise makes it again, empty, and mounts it
at `/var/lib/mzpedal`. The pedal saves there five seconds after the last change, as two copies
that each check themselves, so a power cut while saving leaves the other whole; with no whole
copy it starts from its defaults. The settings from before (`~/.config/MzPedal/settings.txt`,
on the read-only card) are copied in whenever the partition is new.

Tried on a pretend partition before it went on the card: blank (made), good (kept), its
superblock wiped (repaired from the copy, the settings kept), scrambled (made again), and a
100 MB device (left alone: anything over 64 MB is never touched).

## The whine was the Pi's own wake-ups (December 2026)

With the panel in, a steady high whine was there with nothing plugged in, and scrolling on the
screen broke it up. Recordings of the Codec Zero's input (`arecord`, then `sox ... stats` in
bands), with the program stopped and a guitar plugged in, its strings held:

| on the Pi, nothing else running | 200 Hz-2 kHz | 2-8 kHz | 8-20 kHz |
|---|---|---|---|
| nothing | −59 dB | −72 | −73 |
| waking every 0.5 ms, doing nothing | −59 | −63 | −60 |
| a knob read every 2 ms (the panel, v0.4.0) | −52 | −61 | −63 |
| a knob read every 25 ms | −58 | −69 | −70 |
| a screen page every 40 ms (the panel, v0.4.0) | −58 | −68 | −70 |
| a screen page every second | −59 | −73 | −73 |
| the screen lit or dark | no difference | | |

So every regular wake of the Pi, and every burst on the I2C bus, is a pulse of current that
reaches the Codec Zero (through the shared power and ground, or the bus it sits on), and is
heard as a tone at its rate. It is the same with the guitar plugged in or not, so it is not
picked up at the input jack. The fuzz and the output level then make it loud, and above the
gate's threshold it holds the gate open.

The panel (v0.4.1) now sleeps while nothing is touched: woken by the encoder's and switches'
edges, it reads all eight knobs at once five times a second, redraws the screen four times a
second, and resends an unchanged page once a second. While anything is touched it runs as
before. The panel alone, recorded the same way: v0.4.0 −52 / −61 / −61 dB, v0.4.1 −54 / −70 /
−71, nothing −57 / −71 / −72.

What is left is the audio itself: a burst of work each block (375 a second at 128 samples).
Electrical cures, if it is still heard: a ferrite or 10 µH and 470 µF on the 5 V into the Pi,
with 100 nF by it; the Codec Zero's grounds to the main board by one route only; 100 Ω in
series in SDA and SCL at the Pi, to the hub.

## Blocks and periods: less delay, less whine (v0.9.0, December 2026)

JUCE always asks ALSA for four periods, so at 128 samples the sound card held 512, and the
pedal reported 16 ms through it. Tried by ear, on this pedal:

| Blocks | Periods | Delay reported | Heard |
|---|---|---|---|
| 128 | 4 | 16.0 ms | as it was |
| 64 | 4 | 8.0 ms | more background noise: twice the wake-ups |
| 128 | 2 | 5.3 ms | tight, no dropouts, the noise as it was |
| 256 | 2 | 10.7 ms | **less noise, and the delay not felt: kept** |

The build patches JUCE to ask for `MZPEDAL_ALSA_PERIODS`, which `--periods` sets. CPU barely
moves with the block size (19.4% of one core at 128, 19.8% at 32, everything on), so the
choice is the whine's, not the Pi's. Set in /etc/default/mzpedal: `--buffer 256 --periods 2`.

## Before the screen's capacitors: the noise measured (v0.13.1, 31 December 2026)

The star ground in, v0.13.1 installed (the panel quieter while touched), the I2C bus at
400 kHz (`dtparam=i2c_arm_baudrate=400000` in /boot/firmware/config.txt). What is still heard:
a buzz for about 300 ms after a knob or the selector is touched, gone soon after.

Recorded from the Codec Zero's input, the program stopped (it holds the card), the guitar
plugged in. So the panel was not running: these show the pedal's own floor and the guitar
against it, not the buzz after a touch, which is judged by ear and a phone recording by the amp.

    sudo systemctl stop mzpedal
    arecord -D hw:Zero -f S16_LE -r 48000 -c 2 -d 25 /tmp/x.wav
    sudo systemctl start mzpedal
    sox /tmp/x.wav -n remix 1 sinc 2000-8000 stats      # a band; trim N 1 for a second at a time

| guitar plugged in, not played | level (RMS) |
|---|---|
| all of it | −54 dB |
| below 200 Hz | −56 dB, the most of it: strongest near 50 Hz, so mains hum |
| 200 Hz-2 kHz | −64 dB |
| 2-8 kHz | −68 dB |
| 8-20 kHz | −73 dB, as low as with nothing running on the Pi in the table above |

| strumming chords | level |
|---|---|
| RMS, second by second | −16 to −26 dB, about −20 dB |
| the loudest peak | −2.5 dB: near full scale, so the hardest strums may clip |

So the guitar is about 34 dB over all the noise, and about 53 dB over the high band, where the
digital whine was. What is left is mostly low hum.

Next, to compare against these: a 100 µF electrolytic and a 100 nF across the screen's GND and
VIN holes (and the knob board's), then the same two recordings again. Also to do, for knocks
rather than noise: C6, the input's 100 nF, went in as a ceramic, and is to be a film one.

## Next tests

Stage 4: the relay in K1 in place of the links. It must be a TQ2-5V, not a latching TQ2-L.

1. **The relay's coil, on the bench first:** 5 V on pin 1 and 0 V on pin 10 should make it
   click; then the other way round. If it clicks only one way, its coil cares which way round
   it is, and on this mirrored board a relay sitting notch-up has it backwards: pin 1 must
   reach D3 and pin 10 G3 (bent legs or a small adapter, as for U1).
2. **In the board:** with the Pi running, the relay test from A15 to A8 clicks, and the
   footswitch then swaps between clean guitar and the effects.
