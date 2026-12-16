# Build log: where the build is up to

Progress through [wiring-sheet.md](wiring-sheet.md), what has been fixed, and what is open.

## Stages passed

- **1. Power.** U+ 5.1 V, VREF 5.86 V (12 V supply).
- **2. The Pi alone.** `get_throttled` 0x0 after 5 minutes of load; 66 °C at most.

## Fixed so far

- **The supply was centre-positive.** D1 blocked it, which is what D1 is for. Now a centre-negative supply.
- **The buck's 5V wire (J2c) was in A7**, a spare strip. It is now in **A8**. Row 8 to GND was checked: OL from A8 to A22.
- **A jack wire was on the wrong lug.** The jacks now beep tip to J3/J4 and sleeve to GND.
- **A stray cut at E4** broke row 4 (the bypass line). It is bridged on the copper side, D4 to F4.
- **The Pi lost its Wi-Fi settings**, probably from the power being pulled while it was running. Set up again. From now on: `sudo poweroff` before unplugging.
- **The Codec Zero set up for AUX IN and AUX OUT:**
  `sudo alsactl restore -f Pi-Codec/Codec_Zero_AUXIN_record_and_HP_playback.state`, then
  `sudo alsactl store`. The "use case configuration" errors it prints are harmless.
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

## Next tests

1. **The Codec Zero wires:** power off, continuity, wiggling each wire, probing the pads on
   the Codec Zero itself:
   P1 hole 1 → AF10, P1 hole 3 → AF10, P1 hole 2 → AD22, P2 hole 1 → AF12, P2 hole 2 → AE22.
   P1 holes 1–2 and P2 holes 1–2 must not beep.
2. **The TL071's DC voltages**, from A22: Z16 (pin 6) and W16 (pin 3) about 5.9 V; Z15 (pin 7)
   about 11.7 V.
3. **The level into the Codec Zero:** `sudo systemctl stop mzpedal`, then
   `arecord -D hw:Zero -f S32_LE -r 48000 -c 2 -d 10 -V stereo /dev/null` while strumming
   hard. A few % means the input side is weak; 30% or more means the output side is.
   Then `sudo systemctl start mzpedal`.
4. **The ground loop:** the Pi on a separate USB phone charger instead of the buck, with the
   main board still on 12 V. The whine going away confirms it.
5. **If it all checks out:** raise `Aux Volume` (63 is +15 dB) and `Headphone Volume`
   (63 is +6 dB) in `alsamixer -c Zero`, then `sudo alsactl store`.

Then on to stage 4: the relay in K1 in place of the links (pin 1 at D3). It must be a
TQ2-5V, not a latching TQ2-L.
