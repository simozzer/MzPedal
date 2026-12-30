# The next MzPedal: the plan

The first MzPedal works, but it has a background whine, and it was hard to build. This plan is
for the next one, with two aims: **a quieter sound**, and **an easier build**. The reasons
behind each change are in [next-version.md](next-version.md), and what went wrong last time is
in [build-log.md](build-log.md).

## The decisions

### 1. A better audio card (the biggest change for a quieter sound)

**Swap the Codec Zero for a HiFiBerry DAC+ ADC**: not the Pro, and not the DAC2 Pro.

- **Why:** the Codec Zero is a phone chip, powered straight from the Pi, and that is how the
  Pi's noise gets into the sound. The DAC+ ADC is made for hi-fi audio in and out, with its own
  clean regulators for the audio. The Pi Hut list its input as 110 dB signal-to-noise (typical),
  with input gain of 0, 12 or 32 dB, set by jumpers.
- **Why not the others:** the DAC2 ADC Pro has a balanced input, but costs about twice as much
  (about £118). The **DAC2 Pro has no input at all**, so it can't take the guitar.
- **What it means for the board:** its input is an ordinary 3.5 mm jack, so the link from the
  buffer is unbalanced. To keep that quiet:
  - the buffer gets **a little gain**, so the guitar is strong before it leaves the board
  - the cable to the card is **short and shielded**
  - the board's **ground layout** keeps the Pi's current out of that cable's ground
- **The catch:** it is the size of a full Pi HAT, bigger than the Pi Zero, so the box layout
  changes. Check its height so the box still closes.
- **Software:** the pedal is told the new card's name (`--device`). The card is switched on in
  `/boot/firmware/config.txt`, probably with `dtoverlay=hifiberry-dacplusadc`; check the name on
  HiFiBerry's page for the card when it arrives.

### 2. Power wired so the Pi's noise stays out of the audio

The same single DC supply, split at one point into a branch for each kind of circuit:

- **The Pi's branch:** the buck converter, then a filter (a 10 µH inductor, then 470 µF and
  100 nF), with a **short, thick ground wire** back from the Pi.
- **The audio branch:** the input buffer fed through its own small filter (100 Ω, then 100 µF).
- **Grounds:** each branch's ground goes back to **one point** on its own wire, the star ground.
- **Room on the board for an isolated converter** for the Pi. That is a later upgrade, if
  measurements show the Pi's noise still gets through.

### 3. The panel stays as it is

The knobs, the encoder, the footswitches and the screen all work, and the software already keeps
them quiet. A separate small computer for the panel would be quieter still, but harder to
build, so it is left out. The one addition: **100 Ω resistors in the SDA and SCL wires**, which
is two parts.

### 4. No drive inside the pedal

As in v0.10.0. For drive sounds, use a drive pedal in front of the MzPedal.

## Making it easier to build

- **Plugs instead of soldered wires** between the boards: pin headers on each board, and
  ready-made jumper leads. A board can then be unplugged to fix it, and nothing pulls on solder
  joints while you work.
- **Stranded wire** for everything else, so nothing snaps when it is bent.
- **Shielded cable** for the audio wires between the boards and the audio card.
- **Board drawings from the component side**, with pin 1 of each chip marked. Last time the board
  was lettered from the copper side and the TL071 went in mirrored. A two-sided version of the
  drawings was saved in `git stash` as "two-sided board diagrams", on the laptop it was made
  on. A stash is not pushed to GitHub, so it is only there.
- **Fewer cuts on the stripboard**, each one on a checklist to tick off.
- **A ready-made circuit board (PCB)** in place of stripboard: no cuts, no links, and quieter,
  thanks to its ground plane. One board holds what the main board and the control hub did. It is
  designed in KiCad: see [pcb/design-spec.md](pcb/design-spec.md).

## Building it

As last time, one stage at a time, testing each before the next:

1. **Power alone:** the supply, the buck and its filter. Measure the 5 V, under load too.
2. **The Pi alone, with the audio card:** check it boots and that the card is found.
3. **Audio:** check the guitar comes through clean. **Then record the noise** (`arecord`, then
   `sox`, as in the build log) before anything else is added, as the baseline.
4. **The panel:** knobs, switches and screen. Record the noise again: it should barely move.
5. **Into the box.** Record once more with the lid on.

Recording at each stage shows straight away which step adds noise, if any does.

## Parts and budget

The budget is **£200 at most**, delivery included. Everything is bought new: the first pedal was
given away. Prices are approximate UK prices (December 2026); check them before ordering.

| Part | About |
|---|---|
| Raspberry Pi Zero 2 WH (with header), microSD card 16 GB+, small heatsink | £25 |
| **HiFiBerry DAC+ ADC** | £54 |
| **The PCB**: 5 boards, delivered | £20 |
| Hammond 1590X box | £18 |
| 8 pots (16 mm, B10K linear) and 8 knobs | £15–£20 |
| Knob board (Adafruit ADS7830) and screen (generic SSD1306, 128 x 64, I2C) | £12 |
| 2 soft-touch footswitches, EC11 encoder and knob, 2 LEDs and bezels | £12 |
| 2 1/4" mono jacks, a plastic 2.1 mm DC jack | £7 |
| 5 V regulator: Pololu S9V11F5S6CMA (already bought), and a short micro-USB lead | £3 |
| TQ2-5V relay, TL071 and socket, resistors, capacitors, diodes, 2N3904, 10 µH filter inductor (2 A+) | £16 |
| Plugs and ready-made leads, stranded and shielded wire, spacers, stacking header | £15 |
| **Total, before delivery** | **about £200–£205** |

Delivery adds about £10–£20. To stay within £200:

- **Buy from two shops**: for example The Pi Hut for the Pi, the card, the knob board and the
  screen, and CPC or Rapid for the rest.
- **Wait for the DAC2 Pro refund** before ordering.
- **Use what you already have:** a 9–12 V power adapter (about £8 if not), wire, spare parts.
- **If it still runs over:** a Codec Zero (about £20) in place of the DAC+ ADC saves about £34.
  It would be quieter than last time thanks to the PCB, but not as quiet as the HiFiBerry.

Nothing needs buying until the PCB is designed and ready to order.

## Next

1. Install KiCad, then the schematic, for checking.
2. The DAC+ ADC's size, holes and I2C addresses, once one is in hand, then the board layout.
3. The box layout and the software changes for the new card.
4. Order the PCB and the parts together.
