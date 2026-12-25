# MzPedal: the hardware, USB-powered

A Raspberry Pi Zero 2 W with Raspberry Pi's own **Codec Zero** sound board on it, in a Hammond
1590X, with eight knobs, a push-encoder and a small screen, two footswitches, true bypass,
one input and one output.

**This is the USB-powered version** of [the 9 V design](../hardware.md), for playing at home
from a USB-C charger instead of a pedalboard supply. It differs in four ways:

- a **USB-C power socket** on the rear, where the 9 V DC jack was;
- **no buck converter** and no reverse-polarity diode: the socket's 5 V goes straight to the Pi
  and the relay, and through a small filter (R3, C1, C2) to the buffers;
- **MCP6021** op-amps in place of the TL071s: they are rail-to-rail and run on 5 V, which a
  TL071 can't do;
- the buffers' reference is **2.5 V** instead of 4.5 V.

Everything else is the same: the control hub, the controls, the knobs and the screen, and
the software.

- **INPUT:** guitar or bass, passive or active.
- **OUTPUT:** to an amp, or a line input.
- **No service sockets:** the Pi is set up and upgraded over its own Wi-Fi.

No fine soldering: every small chip comes on a ready-made board, or plugs into a socket. The
soldering is wires to big lugs, and parts with legs into stripboard at 2.54 mm. On the Pi
itself, the only soldering is 11 short wires to its header's pins, from underneath (see
[The Pi's pins](#the-pis-pins)); everything else on it plugs in.

## The diagrams

All in [diagrams/](diagrams/), drawn from [src/](src/) - the stripboard layouts are checked
against their circuits as they are drawn (see the end). The control hub and the controls sheet
are the same as the 9 V design's; they are here too, so this folder is complete.

| | |
|---|---|
| [box-layout.svg](diagrams/box-layout.svg) | where everything goes inside the box: the boards in two levels, on spacers, checked for room |
| [wiring-overview.svg](diagrams/wiring-overview.svg) | what goes where in the box: the boards, the modules, the panel, and the wires between |
| [schematic-main.svg](diagrams/schematic-main.svg) | USB power, the true bypass, the input buffer, the Codec Zero, the relay driver |
| [board-main.svg](diagrams/board-main.svg) | the main board, on stripboard: parts, cuts, links and every wire off it |
| [pi-solder.svg](diagrams/pi-solder.svg) | **what gets soldered to the Pi:** its header from underneath, the 11 pins to wire, and what only plugs in |
| [codec-solder.svg](diagrams/codec-solder.svg) | **the Codec Zero's audio wires:** its P1 and P2 holes, to the main board's J5 and J6 |
| [schematic-controls.svg](diagrams/schematic-controls.svg) | the Pi's pins, the knobs, the screen, the encoder, the footswitches |
| [board-hub.svg](diagrams/board-hub.svg) | the control hub, on stripboard: the Pi's wires to the panel's |
| [drill-template.svg](drill-template.svg) | the box's holes, at 1:1 |

## Check before buying or drilling

1. **The relay's pins.** The layout uses the Panasonic TQ2-5V's: coil on 1 and 10, NC 2 and 9,
   common 3 and 8, NO 4 and 7, rows 7.62 mm apart. Check the datasheet of the one you buy -
   and the relay itself with a meter before soldering (the main board's notes say how).
2. **The screen's window.** The template's 24 x 13 mm is for a 0.96" OLED's visible area; check
   it against your module before cutting.
5. **The USB-C socket.** Get a power-only panel socket with its **5.1k CC resistors** fitted:
   a socket without them gets nothing from a USB-C charger over a C-to-C lead. With the
   socket wired up and nothing else connected, a charger plugged in should give 5 V between
   its two wires. Drill to fit the socket you have.

## The controls

The knobs each do one thing, always, as printed on the panel; the encoder and the screen reach
everything else.

| | | |
|---|---|---|
| **RATE** | **DECAY** | the modulation's rate, and how long the reverb rings (GAIN and TONE, on a panel lettered before v0.10) |
| **MOD** | | how much modulation: its depth |
| **LEVEL** | | the pedal's output |
| **TIME** | **REPEATS** | the delay's time, and how many repeats |
| **DELAY** | **REVERB** | how loud each is |
| encoder and screen | | each effect on or off; the wah's and the crusher's settings; the modulation's type, feedback and mix; the delay's tone and wobble; the reverb's tone, predelay and shimmer |
| **ON** footswitch, LED | | the whole pedal in or out: the relay's true bypass |
| **DELAY** footswitch, LED | | the delay on or off; switched off, its repeats ring out |

## The box

**Hammond 1590X**: 145 x 121 x 52 mm outside. Stood upright, footswitches nearest you.

| Where | What | Hole |
|---|---|---|
| Top | 8 pots, 16 mm, M7 bushing | 7.5 mm |
| Top | push-encoder (EC11 type), M7 bushing | 7.5 mm |
| Top | screen window, 0.96" OLED | 24 x 13 mm, cut and filed |
| Top | 2 LEDs, 5 mm, in bezels | 8 mm |
| Top | 2 soft-touch momentary footswitches | 12 mm |
| Right side | INPUT, 1/4" mono jack | 9.5 mm |
| Left side | OUTPUT, 1/4" mono jack | 9.5 mm |
| Rear | USB-C power socket, panel-mount, power only | about 12 mm - to fit |

Positions: [drill-template.svg](drill-template.svg), printed at 100% - its check line must
measure 100 mm. Centre punch through it, drill a 3 mm pilot, then step up.

## Parts

Approximate UK prices, for planning - check before ordering. About **£100-£150** for the
pedal, before a power supply and postage.

| | Part | Notes | About |
|---|---|---|---|
| 1 | Raspberry Pi Zero 2 W **with header** (the WH) | | £15-£18 |
| 1 | Raspberry Pi **Codec Zero** | plugs onto the header; no soldering | £18-£20 |
| 1 | low-profile heatsink for the Pi's processor, 3-4 mm tall, self-adhesive | must clear the Codec Zero; or a thermal pad to the box | £1-£3 |
| 1 | microSD card, 16 GB or more | | £5-£8 |
| 1 | Hammond 1590X | | £15-£20 |
| 1 | Adafruit ADS7830 8-channel ADC (5836), STEMMA QT | the knobs | £6-£8 |
| 1 | Adafruit 0.96" 128 x 64 OLED (326), STEMMA QT | or a generic SSD1306 I2C module with pins fitted | £5-£18 |
| 2 | STEMMA QT cables: one 4-pin to female sockets, one QT to QT | no soldering | £2-£4 |
| 8 | 16 mm B10K linear pots, and 8 knobs | | £15-£25 |
| 1 | EC11-type rotary encoder with push switch, and a knob | | £2-£3 |
| 2 | soft-touch momentary footswitches (normally open) | | £6-£10 |
| 1 | Panasonic TQ2-5V relay (DPDT, 5 V, non-latching) | | £2-£4 |
| 1 | MCP6021-I/P op-amp (DIP-8), and an 8-pin socket | U1; rail-to-rail, for 5 V - not a TL071 | £1-£2 |
| 1 | USB-C panel-mount power socket, 2 wires out, with 5.1k CC resistors fitted | the rear; power only | £2-£5 |
| 1 | short micro-USB lead, or a micro-USB plug with screw terminals | the main board's J2 to the Pi's PWR port | £2-£4 |
| 2 | 1/4" mono jacks | | £3-£6 |
| 2 | 5 mm LEDs and bezels | ON, DELAY | £1-£2 |
| | resistors, capacitors, diodes, a 2N3904, stripboard, wire, pin headers, standoffs | as listed on each board | £8-£12 |

The resistors and capacitors for each board are listed beside its layout.

**The supply:** a USB-C charger giving **5 V at 3 A**. Raspberry Pi's own 15 W USB-C supply
(5.1 V, 3 A) suits it well. The pedal takes about 1-1.3 A. Avoid two things:

- **A laptop's USB port.** It gives too little current, and the laptop's ground meets the
  amp's, which can hum.
- **Cheap no-name chargers.** Their switching noise can come through as a whine. If you hear
  one, try another charger before suspecting the pedal.

## The Pi's pins

**What gets soldered to the Pi: 11 wires, nothing else.** Each goes from one pin of the Pi's
header, on the **underside** - the solder joint the header already has, at 2.54 mm - to the
control hub's pad of the same number (pin 1 to P1, pin 37 to P37). The pins are 1, 3, 5, 6, 11,
22, 29, 31, 32, 36 and 37; [pi-solder.svg](diagrams/pi-solder.svg) shows them on the
header as you will see it, with pin 1 the square pad at the microSD end.

- Take the Codec Zero off while you solder, and put it back after.
- Use thin wire (26-28 AWG), tinned; hold it to the joint and heat it for a second, with a touch
  of solder if it needs it. Don't bridge to the next pin.
- **Not soldered:** the Codec Zero (it plugs onto the header), the 5 V (a micro-USB lead into
  PWR IN) and the microSD card. The Pi's own USB and mini-HDMI ports are left empty.

The Codec Zero uses BCM 2 and 3 (I2C, shared with the knobs and the screen: pins 3 and 5, which
are wired too), BCM 18-21 (its audio), BCM 23, 24 and 27 (its own LEDs and button) and pins 27
and 28 (its ID EEPROM). The 11 wires:

| Pi pin | BCM | Hub pad | To |
|---|---|---|---|
| 1 | 3.3 V | P1 | the knob board and the screen |
| 3, 5 | 2, 3 | P3, P5 | I2C: the knob board (0x48) and the screen (0x3C), with the Codec Zero (0x1a) |
| 6 | GND | P6 | |
| 11 | 17 | P11 | encoder push switch |
| 22 | 25 | P22 | the relay - low at boot, so the pedal starts bypassed |
| 29, 31 | 5, 6 | P29, P31 | encoder A, B |
| 32 | 12 | P32 | DELAY LED |
| 36 | 16 | P36 | DELAY footswitch |
| 37 | 26 | P37 | ON footswitch |

**The Codec Zero's audio: P1 and P2.** Two rows of four holes at its short ends, pin 1 the
square pad in each: **P1** (AUX IN) by the MEMS mic, **P2** (AUX OUT) by the speaker terminal.
[codec-solder.svg](diagrams/codec-solder.svg) shows them. Holes 1 and 3 are left and right, 2 and 4 ground - but check before soldering: with the Codec
Zero on the Pi and nothing powered, holes 2 and 4 beep to the Pi's micro-USB shell, 1 and 3 do
not. Solder from the top, so nothing underneath touches the Pi; twist each signal wire with its
ground on the way to the main board.

| Codec Zero | | Main board |
|---|---|---|
| P1 hole 1 (L in) and hole 3 (R in), joined by a short bare wire over the top | AUX IN | J5 |
| P1 hole 2 | ground | J5g |
| P2 hole 1 (L out) - the program sends the same to left and right | AUX OUT | J6 |
| P2 hole 2 | ground | J6g |

P1 hole 4 and P2 holes 3 and 4 are left empty. The small jack on its side is the external
microphone's socket, not used.

## How it works

**The audio.** INPUT goes to the relay. At rest - unpowered, booting, or if the program stops -
the relay joins INPUT straight to OUTPUT: true bypass. Switched on, it sends the input through
U1, a buffer with about 1 MOhm input impedance (so a passive guitar keeps its top end), into the
Codec Zero; the Pi runs the effects; the Codec Zero's output comes back through the relay to OUTPUT.

- **The level in.** The buffer is at unity gain; the Codec Zero's own AUX IN gain, in the
  software, sets the level from there.
- **OUTPUT** carries up to the Codec Zero's 1 V rms: fine for an amp's input or a line input.
- **Headroom.** The buffers run on 5 V and swing nearly rail to rail, about 4.8 V peak to
  peak. That is plenty for a guitar or an active bass, and for line level on LINE. It is less
  than the 9 V design gives, so a very hot synth may need its own output turned down a little.

**The relay** is driven by BCM 25 through Q1. BCM 25 rests low while the Pi boots, and R20 holds
it low besides. The ON LED is lit by the relay's own current, so it shows what the relay is
really doing.

**Power.** 5 V in at the rear USB-C socket, to the main board (J1). From there:

- a short micro-USB lead (J2) takes it to the Pi's PWR port, so the Pi keeps its own input
  protection;
- the relay and its LED take the 5 V directly;
- R3 (10 Ω), C1 and C2 filter it for the two buffers, as VA, so the Pi's noise on the 5 V
  stays out of the audio.

The Codec Zero takes its power from the Pi.
USB can't be plugged in backwards, so there is no reverse-polarity diode.

**Setting it up.** There are no USB or HDMI sockets on the box: the Pi is set up and upgraded
over its Wi-Fi, by SSH. Set the Wi-Fi network and turn SSH on in Raspberry Pi Imager as you
write the card. To play, Wi-Fi can stay on or be turned off; nothing needs it.

## Putting it together

1. **The Pi first, on the bench.** Raspberry Pi OS Lite (64-bit) on the card, with Wi-Fi and SSH set in Raspberry Pi Imager; the heatsink on the
   processor (the square chip in the middle), then the Codec Zero
   on the header. Install the pedal software and run `PedalCheck --bench`. Play something into
   the Codec Zero's AUX IN and out of its AUX OUT, by its pins, to hear it work.
2. **The boards.** Make the cuts first and check each with a meter; then the links, the low
   parts, the sockets, the tall parts last. Check each board for shorts between neighbouring
   strips before powering it.
3. **The main board**, on the bench with the jacks and the Pi. First, power with U1 out of its
   socket and the Pi's lead unplugged: 5 V at J2, nearly 5 V at U1's pin 7, and about 2.5 V on
   VREF. Then fit U1 and plug in the Pi: with the Pi off, the guitar goes straight through.
   Then the relay test: 5 V on the hub's RELAY wire clicks it.
4. **The hub**, the knob board and the screen: `i2cdetect -y 1` shows 0x1a, 0x3c and 0x48.
   Then the encoder and the footswitches.
5. **The box.** Drill and finish it; fit the panel parts; mount the Pi and the boards on
   standoffs, the boards' copper away from the box (or on insulating tape); wire it up as the
   overview shows.
6. **Set the levels.** A hard strum: raise the Codec Zero's AUX IN gain until it just
   stops short of clipping. Then the pedal's LEVEL, so bypassed and on are as loud as each other.

## The software for it

The program already runs the effects and the commands. Still to come, for this hardware:
reading the knobs (the ADS7830, with its internal reference left off), the encoder and the
footswitches; the relay, the LEDs and the screen. The Pi needs, in
`/boot/firmware/config.txt`:

    dtparam=i2c_arm=on

The Codec Zero is found by its own EEPROM;
Raspberry Pi's `Pi-Codec` state files set up its AUX IN and AUX OUT.

## The diagrams' sources

`src/boards.mjs` holds the main stripboard as data - each part's pins, and the net each
pin is meant to be on; `src/schematics.mjs` draws the schematics. Both take what is unchanged -
the control hub, the controls sheet, and the drawing and checking code - from the 9 V design's
[../src/](../src/). `node docs/usb-power/src/build.mjs` checks every board - every net joined,
no two nets touching, no two parts in one hole, no part lying across another's leads - and
draws nothing if any is wrong.
