# MzPedal: the hardware

A Raspberry Pi Zero 2 W with Raspberry Pi's own **Codec Zero** sound board on it, in a Hammond
1590X, with eight knobs, a push-encoder and a small screen, two footswitches, true bypass,
one input and one output.

- **INPUT:** guitar or bass, passive or active.
- **OUTPUT:** to an amp, or a line input.
- **No service sockets:** the Pi is set up and upgraded over its own Wi-Fi.

No fine soldering: every small chip comes on a ready-made board, or plugs into a socket. The
soldering is wires to big lugs, and parts with legs into stripboard at 2.54 mm. On the Pi
itself, the only soldering is 11 short wires to its header's pins, from underneath (see
[The Pi's pins](#the-pis-pins)); everything else on it plugs in.

## The diagrams

All in [diagrams/](diagrams/), drawn from [src/](src/) - the stripboard layouts are checked
against their circuits as they are drawn (see the end).

| | |
|---|---|
| [box-layout.svg](diagrams/box-layout.svg) | where everything goes inside the box: the boards in two levels, on spacers, checked for room |
| [wiring-overview.svg](diagrams/wiring-overview.svg) | what goes where in the box: the boards, the modules, the panel, and the wires between |
| [schematic-main.svg](diagrams/schematic-main.svg) | power, the true bypass, the input buffer, the Codec Zero, the relay driver |
| [board-main.svg](diagrams/board-main.svg) | the main board, on stripboard: parts, cuts, links and every wire off it |
| [pi-solder.svg](diagrams/pi-solder.svg) | **what gets soldered to the Pi:** its header from underneath, the 11 pins to wire, and what only plugs in |
| [codec-solder.svg](diagrams/codec-solder.svg) | **the Codec Zero's audio wires:** its P1 and P2 holes, to the main board's J5 and J6 |
| [schematic-controls.svg](diagrams/schematic-controls.svg) | the Pi's pins, the knobs, the screen, the encoder, the footswitches |
| [strip-check-main.md](strip-check-main.md) | the main board, checked for solder bridges: every pair of neighbouring strips and what the meter should read |
| [wiring-sheet.md](wiring-sheet.md) | **quick reference:** every wire between the boards and the panel, in build order, with the test for each stage |
| [board-hub.svg](diagrams/board-hub.svg) | the control hub, on stripboard: the Pi's wires to the panel's |
| [board-buck.svg](diagrams/board-buck.svg) | the buck converter, if it is an MP1584EN mini module: on wire legs over a scrap of stripboard, with a side view |
| [drill-template.svg](drill-template.svg) | the box's holes, at 1:1 |
| [lid-template.svg](lid-template.svg) | the lid's standoff holes, at 1:1: the boards low on the lid, the Pi alone above them |

## Check before buying or drilling

1. **The relay's pins.** The layout uses the Panasonic TQ2-5V's: coil on 1 and 10, NC 2 and 9,
   common 3 and 8, NO 4 and 7, rows 7.62 mm apart. Check the datasheet of the one you buy -
   and the relay itself with a meter before soldering (the main board's notes say how).
2. **The screen's window.** The template's 24 x 13 mm is for a 0.96" OLED's visible area; check
   it against your module before cutting.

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
| encoder and screen | | each effect on or off; the noise gate, its threshold (with a live meter) and release; the wah's and the crusher's settings; the modulation's type, feedback and mix; the delay's tone and wobble; the reverb's tone, predelay and shimmer |
| **ON** footswitch, LED | | the whole pedal in or out: the relay's true bypass |
| **DELAY** footswitch, LED | | the delay on or off; switched off, its repeats ring out |
| encoder held | | the modes: a tuner; a metronome whose tempo DELAY taps; a looper that DELAY records, plays and overdubs, in memory only, counted in and of so many bars if wanted; an octave, one or two up or down, that DELAY switches; twelve presets, and DEFAULT for every effect off |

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
| Rear | 9 V DC, 2.1 mm, plastic body, centre negative | 12 mm |

Positions: [drill-template.svg](drill-template.svg), printed at 100% - its check line must
measure 100 mm. Centre punch through it, drill a 3 mm pilot, then step up.

## Parts

Approximate UK prices, for planning - check before ordering. About **£110-£160** for the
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
| 1 | TL071 op-amp, and an 8-pin socket | U1 | £1 |
| 1 | 9 V to 5 V buck converter, 2 A or more - e.g. Pololu D24V22F5, or an MP1584EN mini module (set to 5.1 V) on its carrier | | £10-£13 |
| 1 | short micro-USB lead, or a micro-USB plug with screw terminals | the buck to the Pi | £2-£4 |
| 2 | 1/4" mono jacks | | £3-£6 |
| 1 | 2.1 mm DC jack, **plastic bodied** | | £1-£2 |
| 2 | 5 mm LEDs and bezels | ON, DELAY | £1-£2 |
| | resistors, capacitors, diodes, a 2N3904, stripboard, wire, pin headers, standoffs | as listed on each board | £8-£12 |

The resistors and capacitors for each board are listed beside its layout. A 9 V supply rated
**1 A** or more: the Pi and Codec Zero take up to about 0.6-0.7 A at 9 V, more than many
pedalboard outlets give.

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

**The relay** is driven by BCM 25 through Q1. BCM 25 rests low while the Pi boots, and R20 holds
it low besides. The ON LED is lit by the relay's own current, so it shows what the relay is
really doing.

**Power.** 9 V in, through a Schottky diode against a reversed supply, to the buffers; a buck
converter makes 5 V for the Pi (through its micro-USB power port, so it keeps its own fuse) and
the relay. The Codec Zero takes its power from the Pi. For playing at home, without a
pedalboard, there is a USB-C powered version in [usb-power/](usb-power/hardware.md).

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
3. **The main board**, on the bench with the jacks and the Pi: with the Pi off, the guitar goes
   straight through. Then the relay test: 5 V on the hub's RELAY wire clicks it.
4. **The hub**, the knob board and the screen: `i2cdetect -y 1` shows 0x1a, 0x3c and 0x48.
   Then the encoder and the footswitches.
5. **The box.** Drill and finish it; fit the panel parts; mount the Pi and the boards on
   standoffs, the boards' copper away from the box (or on insulating tape): their holes in the lid
   from [lid-template.svg](lid-template.svg). Wire it up as the overview shows.
6. **Set the levels.** A hard strum: raise the Codec Zero's AUX IN gain until it just
   stops short of clipping. Then the pedal's LEVEL, so bypassed and on are as loud as each other.

## The software for it

The program runs the panel itself (`Source/Panel/`): the knobs (the ADS7830, with its internal
reference left off), the encoder, the footswitches, the relay, the DELAY LED and the screen
(0x3C or 0x3D, whichever answers). It says in the journal what it found at start; whatever is
missing, the rest still works. `--no-panel` leaves all of it alone.

- **The knobs** each set their control, always: where they are at start wins over what was saved.
  Which ADS7830 input each knob is on is the table at the top of `Source/Panel/Panel.cpp`.
- **The encoder:** turn it for the menu; push on an effect to switch it, on anything else to
  change it (turn, then push to go back). Left alone for 10 seconds, the screen goes home.
- **ON** is `bypass toggle`: off, the relay lets go - the true bypass. **DELAY** is `delay toggle`.

The Pi needs I2C on - `sudo raspi-config nonint do_i2c 0`, or in `/boot/firmware/config.txt`:

    dtparam=i2c_arm=on

The Codec Zero is found by its own EEPROM;
Raspberry Pi's `Pi-Codec` state files set up its AUX IN and AUX OUT.

## The diagrams' sources

`src/boards.mjs` holds the two stripboards as data - each part's pins, and the net each pin is
meant to be on; `src/schematics.mjs` draws the schematics. `node docs/src/build.mjs` checks
every board - every net joined, no two nets touching, no two parts in one hole, no part lying
across another's leads - and draws nothing if any is wrong.
