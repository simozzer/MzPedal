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

## Next tests

Stage 4: the relay in K1 in place of the links. It must be a TQ2-5V, not a latching TQ2-L.

1. **The relay's coil, on the bench first:** 5 V on pin 1 and 0 V on pin 10 should make it
   click; then the other way round. If it clicks only one way, its coil cares which way round
   it is, and on this mirrored board a relay sitting notch-up has it backwards: pin 1 must
   reach D3 and pin 10 G3 (bent legs or a small adapter, as for U1).
2. **In the board:** with the Pi running, the relay test from A15 to A8 clicks, and the
   footswitch then swaps between clean guitar and the effects.
