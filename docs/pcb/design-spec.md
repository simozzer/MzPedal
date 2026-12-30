# The combined board: design spec

One PCB in place of the main board and the control hub, for the next MzPedal, with a HiFiBerry
DAC+ ADC in place of the Codec Zero. This is what the KiCad design will be drawn from. See
[../next-build-plan.md](../next-build-plan.md) for why.

## What is on it

```
DC jack ─ D1 ─ STAR POINT (220 µF) ─┬─ buck module ─ 10 µH ─ 470 µF + 100 nF ─► Pi 5 V (plug)
                                    ├─ 100 Ω ─ 100 µF + 100 nF ─► input buffer (TL071)
                                    └─ relay coil supply (from the filtered 5 V, 47 µF)
every branch's ground back to the star point on its own track; ground plane under the audio
```

| Section | Parts | Notes |
|---|---|---|
| Power in | DC jack plug, D1 (1N5817), 220 µF | 9–12 V, centre negative, as before |
| Regulator | Pololu S9V11F5S6CMA, 5 V 1.5 A, 2–16 V in, 15.2 x 12.7 mm | on a 5-pin header; EN, PG and SEL unconnected; no reverse protection of its own, so D1 stays; the right-angle header that comes with it, so it lies flat, parts facing up (pins OUT, GND, IN, EN, PG down its right edge); check it gives 5 V from 9 V before fitting, and adjust its cutoff trimmer (the beige 104 block) only if not |
| Pi supply filter | 10 µH (2 A+), 470 µF, 100 nF | between the buck and the Pi's 5 V plug |
| Audio supply filter | 100 Ω, 100 µF, 100 nF | between the 9 V and the TL071 |
| VREF | 10k + 10k, 47 µF | half the supply, for the buffer, as before (R1 **10k**) |
| Input buffer | TL071 in a socket, 2M2 bias, 100 nF in | gain of 2 (6 dB): 10k and 10k, changeable; see "The link to the card" |
| To the card | buffer out through 10 µF and 100 Ω, to a 3.5 mm plug lead | see "The link to the card" |
| From the card | the card's line out L, through 10 µF and 470 Ω, 100k to ground | into the relay's FX side, as before |
| Bypass relay | TQ2-5V, 2N3904, 1k, 10k, 1N4148 | as before; **pin 1 marked on the silkscreen** |
| ON LED | 1k, from the relay's own current | as before |
| DELAY LED | 470 Ω | as on the old hub |
| I2C | 100 Ω in SDA and in SCL | softens the knob and screen bursts |
| Connectors | one plug per cable, each labelled | see "The plugs" |

## The link to the card (the important part for noise)

The DAC+ ADC's input is an ordinary unbalanced 3.5 mm jack: it measures the signal against its own
ground, which is the Pi's ground. So the aim is to keep noise off that ground, and to send the
guitar strong enough that what is left doesn't matter:

- **Gain on the board:** the buffer gives a gain of 2 (6 dB), then the card's jumpers add
  12 dB. A guitar's loudest peaks, about 1 V, become about 2 V, within the card's limit
  (2.1 Vrms, about 3 V at peaks) and within the buffer's swing on 9 V. The two gain resistors
  are easy to change if it needs more or less.
- **One ground route** between the board and the Pi and card: the Pi's power return goes on the
  PI POWER plug's thick wire, and the audio cable's shield is the only other ground link,
  joined to the board's ground at the buffer, nowhere else.
- **A short shielded cable**, made up with a 3.5 mm stereo plug (tip only used), 15 cm or less.
- **Or balanced, if the card allows it:** besides its jack, the card has a 5-pin input header,
  P6: 1 right +, 2 −, 3 GND, 4 −, 5 left +. CARD IN has three pins for this: 1 signal, to left +;
  2 reference, tracked from the buffer's own ground, to left −; 3 shield, to GND. The card then
  hears the difference between signal and reference, and noise on the ground between the boards
  cancels out. To be tried once the card is in hand: whether the input is truly differential,
  and what (if anything) has to be set for it.
- **The Pi's current never crosses the audio ground:** the PI POWER return goes straight to the
  star point on its own wide track, not through the buffer's ground.

If the noise is still there, the next step is an isolated DC-DC converter for the Pi, which
breaks that one remaining ground route. The board keeps room for one.

## The plugs

Every cable plugs in, so a board can come out without unsoldering. Each plug is labelled on the
silkscreen in words.

| Plug | To | Wires |
|---|---|---|
| DC IN | the DC jack | 2 |
| INPUT, OUTPUT | the jacks | 2 + 2 |
| PI POWER | the Pi's 5 V (micro-USB pigtail, or header pins 4 and 6) | 2, thick |
| CARD IN | the card's 3.5 mm input (pins 1 and 3), or its P6 header, balanced (all three) | 3 (signal, reference, shield) |
| CARD OUT | the card's P5 header: **pin 6 (L) and pin 3 or 4 (GND) only**; pins 1 and 5 are +5 V | 2 (L, ground) |
| PI GPIO | the Pi's pins 1, 3, 5, 6, 11, 22, 29, 31, 32, 36, 37 (as the old hub) | 11 |
| KNOBS | the ADS7830 board | 4 |
| ENCODER | the encoder | 5 |
| ON, DELAY | the footswitches | 2 + 2 |
| ON LED, DELAY LED | the LEDs | 2 + 2 |

## To check before the layout

1. **The card's size and holes:** a standard HAT, 65 x 56.5 mm, M2.5 holes 3.5 mm in from each
   corner (58 x 49 mm apart), on the 12 mm spacers it comes with. On a Pi Zero it overhangs by
   about 26 mm. HiFiBerry's 3D model, for checking the box:
   https://www.hifiberry.com/wp-content/uploads/2019/07/hifiberry-dac-plus-adc-1.2.step.zip
2. **How the board reaches the Pi's pins with the card on top**: a stacking header through the
   card, or wires to the pins underneath the Pi, as before.
3. **Which GPIO pins the card uses** (I2S is BCM 18–21; anything else?), so the panel's pins
   (BCM 5, 6, 12, 16, 17, 25, 26) stay clear of them.
4. **I2C addresses**: the card's converters, the ADS7830 (0x48) and the screen (0x3D) must all
   differ. Check with `i2cdetect -y 1` once the card is fitted.
5. **The gain jumpers (J1):** which ones give 12 dB, read from the card itself; the datasheet's
   table is unclear.
6. **The regulator** is settled: the Pololu S9V11F5S6CMA.

## Sources

- HiFiBerry DAC+ ADC datasheet: https://www.hifiberry.com/docs/data-sheets/datasheet-dac-adc/
  (input gain 0/12/32 dB by jumpers J1; max input 2.1 Vrms; ADC SNR 110 dB typical; P5 and P6
  headers; `dtoverlay=hifiberry-dacplusadc`; under 0.3 W from the Pi)
- The HAT size: the Raspberry Pi HAT specification.
