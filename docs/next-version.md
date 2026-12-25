# The next version: less digital noise

A design note for the next MzPedal. It covers what the background noise on this build turned
out to be, what software has already done about it, and the hardware changes that would cut
it further, most effective first.

## What the noise is

The measurements are in [build-log.md](build-log.md) ("The whine was the Pi's own
wake-ups"). In short:

- **Every regular wake of the Pi, and every burst on the I2C bus, is heard as a tone at its
  rate.** Each is a pulse of current. It reaches the Codec Zero through the power and ground
  they share, and through the I2C bus the Codec Zero sits on.
- **It is the same with the guitar plugged in or not**, so it is not picked up at the input
  jack or in the guitar lead.
- **What is left now is the audio itself:** a burst of work each block. At 256 samples that is
  about 190 a second.
- **The drive and the output level make it louder**, and once it is above the noise gate's
  threshold it holds the gate open.

The earlier low level and loud whine were a build fault (U1 mirrored in its socket, R1 the
wrong value). They are not part of this.

## What software has done already

- **The panel sleeps while nothing is touched** (v0.4.1): it is woken by the encoder's and the
  switches' edges, reads the knobs five times a second and redraws the screen four times a
  second.
- **256-sample blocks, two periods** (v0.9.0): half the wake-ups of 128, and less delay than
  before (10.7 ms against 16 ms).
- **A noise gate before the drive** (v0.2.1).

There is not much more software can do. The Pi has to wake to process each block. The rest is
hardware.

## The changes, most effective first

### 1. An audio card with its own clean analogue supply

The Codec Zero is a phone codec. It runs from the Pi's own 3.3 V and 5 V, and its ground is the
Pi's ground, so every pulse of the Pi's current is on its supply and its reference. This is how
the wake-ups reach the audio.

- **Use a HAT made for line-level audio**, with its own low-noise regulators and a separate
  analogue ground. One example is the HiFiBerry DAC+ ADC Pro (PCM1863 in, PCM5122 out). Check
  current models and their line input levels before choosing.
- It must still fit the Pi Zero 2 W's footprint and be supported by a kernel overlay.

**What it costs:** a different card in the software's `--device`, a different mixer setup in
place of the Pi-Codec state file, and changes to the box layout.

### 2. The panel off the Codec Zero's I2C bus

The Codec Zero's control chip (0x1a) is on the same I2C bus (BCM 2 and 3) as the knob board
(0x48) and the screen (0x3D). Every knob read and screen page puts a burst on wires connected
to the codec.

The options, best first:

- **A small microcontroller for the panel** (an RP2040 board, for example). It reads the eight
  knobs, the encoder and the footswitches, drives the screen and the LEDs, and sends the Pi
  short messages over a UART (BCM 14 and 15, pins 8 and 10, which are free). The Pi then
  wakes for the panel only when something changes, and the codec's bus carries nothing but
  the codec.
  - The Pi's full UART is used by Bluetooth unless `dtoverlay=disable-bt` is set, which
    change 6 does anyway.
  - The microcontroller needs its own clean supply, filtered from the 5 V like the Pi's
    (change 3).
- **A second I2C bus for the panel.** The Pi Zero 2 W has no spare hardware I2C bus, so this
  means `i2c-gpio`, which the CPU drives bit by bit. That is more wake-ups, not fewer, so this
  only moves the bursts off the codec's wires.
- **At the very least, 100 Ω in series in SDA and SCL** at the Pi, on the way to the hub, to
  soften the edges.

**What it costs:** a small board and firmware for the microcontroller, and in the pedal
program a UART reader in place of `Source/Panel/Hardware.cpp`'s GPIO and I2C code.

### 3. Power: stop the Pi's pulses spreading

- **A filter on the 5 V into the Pi:** a ferrite bead or 10 µH inductor, rated for 2 A, then
  470 µF with 100 nF right at the Pi's power input. The Pi's pulses then come from that
  capacitor instead of travelling back along the wiring to the buck.
- **A star ground:** one point on the main board where the DC jack, the buck, the analogue
  circuit and the jack sleeves all meet. Nothing joins grounds anywhere else.
- **The audio card's ground to the main board by one route only**, run beside its signal
  wires. Today the Codec Zero has two ground wires (J5g and J6g) besides the Pi's ground
  through the micro-USB lead.
- **If that is not enough, an isolated DC-DC converter for the Pi** (5 V, 2 A or more). The
  audio wiring is then the only ground connection between the Pi and the main board, so the
  Pi's supply current cannot flow in the audio ground at all. It is dearer and larger, so try
  the filter and the star ground first.
- **Keep the analogue supply separate:** the TL071 already runs from the 9 V through D1. Add an
  RC filter (for example 100 Ω and 100 µF) between the 9 V strip and the TL071's pin 7.

#### One supply, split into filtered branches

The pedal can keep its single DC supply. Split it at one point into a branch for each kind of
circuit, filter each branch, and bring each branch's ground back to that same point:

```
DC in -> D1 -> star point (bulk capacitor, e.g. 220 uF)
   |- the Pi:      buck -> 10 uH inductor (or ferrite bead), 2 A -> 470 uF + 100 nF at the Pi
   |- analogue:    100 R -> 100 uF + 100 nF at the TL071 (or a low-noise regulator)
   '- the relay:   from the 5 V, with its own 47 uF
grounds: each branch's 0 V back to the star point on its own wire
```

- **The filters stop each circuit's current pulses spreading** along the shared supply. The
  Pi's pulses come from its own 470 µF instead of back along the wiring.
- **The star ground matters as much as the filters.** A clean + side does not help if the Pi's
  return current still shares a ground wire with the audio.
- **A diode bridge does not help with this.** It only makes the input's polarity right, which
  D1 already guards. A diode feeding a capacitor stops one circuit draining another's
  capacitor in a dip, but noise passes straight through it forwards and it costs a diode
  drop. Use the filters instead.
- **If it is still not enough**, the isolated DC-DC converter above, in the Pi's branch, makes
  a complete break and still runs from the same single supply.

### 4. Gain before the codec

The buffer is at unity gain, and the drive and output level then raise the guitar and the
noise together.

- **Give the input buffer 10–20 dB of gain**, so a hard strum nearly fills the audio card's
  input. Then the card's own gain and the drive need to add less, and the pickup noise
  stays small next to the guitar.
- Leave room above that: a hot humbucker strummed hard can be 1 V peak or more. An input trim
  pot, or two gain settings on a switch, covers both kinds of pickup.
- **Run the output at full scale** and turn it down after the card if it is too loud for
  the amp. Turning down after the noise gets in turns the noise down too.

### 5. Layout

- **A PCB with a ground plane** in place of stripboard. Stripboard cannot have a ground plane,
  and a ground plane is the best single defence against this kind of noise.
- **Shielded cable** for the audio between the main board and the audio card, with each
  shield grounded at one end only.
- **Keep the audio wiring away from the Pi, the buck and the Pi's power lead.** Where they must
  cross, cross them at right angles.
- **The metal box grounded at one point**, at the INPUT jack's sleeve, so it shields without
  becoming another loop.
- **Stranded wire** throughout: it survives the box being opened and closed.

### 6. Radio off while playing

Wi-Fi and Bluetooth transmit in bursts, which are more pulses of current.

- **Bluetooth off for good:** `dtoverlay=disable-bt` in `/boot/firmware/config.txt`. The pedal
  never uses it.
- **Wi-Fi off while playing, on for setup.** For example, holding a footswitch at power-on
  could start it with Wi-Fi on, and otherwise it stays off. Setting up and installing
  releases still need it.
- HDMI off too (`vcgencmd display_power 0`, or no HDMI in the box), as nothing uses it.

## Try first on this build

These are cheap. Each one's result shows how much its bigger change in the next version
would help:

1. **The 5 V filter at the Pi** (change 3): an inductor and two capacitors on a scrap of board.
2. **One ground wire to the Codec Zero** instead of two (change 3).
3. **100 Ω in SDA and SCL** (change 2).
4. **`dtoverlay=disable-bt`, and Wi-Fi off** for a test (change 6).
5. **The Pi powered from a separate USB charger** instead of the buck, for a test only. If the
   noise drops a lot, change 3's isolated converter is worth it.

## How to tell it worked

Measure as in the build log: record the audio card's input with the program stopped, a guitar
plugged in and its strings held, then compare the levels in three bands with `sox ... stats`.

| | 200 Hz–2 kHz | 2–8 kHz | 8–20 kHz |
|---|---|---|---|
| this build, nothing running (the floor) | −57 dB | −71 | −72 |
| this build, the panel running (v0.4.1) | −54 | −70 | −71 |

Measure with the pedal program running too, since its block rate is what is left. The aim
for the next version is that running the program, the panel and Wi-Fi moves none of the
bands by more than 1–2 dB above its floor, and that the floor itself is lower with the new
audio card.
