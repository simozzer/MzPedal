# A star ground for the stripboard build

Two wire moves, no new cuts, that keep the Pi's current out of the audio's ground. For a pedal
already built, it is an hour's work with the soldering iron.

## Why

Everything has to share one ground, but **which wires each circuit's current flows back
through** matters. Every wire has a little resistance, so a current flowing along a ground strip
makes a tiny voltage along it, and the audio, measured against that strip, hears it.

As first built, the Pi's current (in pulses, each time it wakes) came back by two routes through
the main board:

```
 Pi ── micro-USB ── buck ── J2b (A22) ══ row 22 ══ link N ══ row 2 ══ J1− (AF2) ── DC jack
                                         ▲ the buffer's and the Codec Zero's grounds join here

 Pi pin 6 ── hub ── RG ── J8g (A11) ══ row 11 ══ row 22 ...      (the knobs' and screen's currents)
```

So the Pi's and the panel's currents ran along the same strips the input buffer and the Codec
Zero take as their 0 V.

## The change

**The star point** is J1−, where the DC jack's 0 V comes in. Each circuit gets its own way
back to it:

```
                 ┌── J2b (AD2, right beside J1−) ── buck ── micro-USB ── Pi     the Pi's current
 DC jack 0 V ── J1− (AF2)
                 └── row 2 ── the ground strips ── buffer, jacks, Codec Zero    the audio only

 Pi pin 6 ── hub ── panel                                                       the panel's, to the Pi only
```

1. **J2b moves from A22 to AD2**, the hole right beside J1−. The buck's ground wire then lands
   at the star point, and the Pi's current goes from the buck straight to the DC jack, along
   2.5 mm of strip instead of the whole board.
2. **The hub's ground wire (RG to J8g) comes out.** The hub's ground comes from the Pi's pin 6
   only, so the knobs', screen's and LEDs' currents go straight back to the Pi. The relay still
   switches: its signal's return finds its way through the Pi and the Codec Zero.

Nothing else moves. [board-main.svg](diagrams/board-main.svg), [board-hub.svg](diagrams/board-hub.svg)
and [wiring-sheet.md](wiring-sheet.md) show the new places.

## Doing it on a built pedal

Power off, and the Pi's power unplugged.

1. Unsolder the buck carrier's **G** wire from **A22**, and solder it into **AD2**: the second row
   from the top, the third hole in from the right, beside J1−'s wire in AF2. Shorten
   it if it reaches easily.
2. Unsolder the wire from **RG (I1)** on the hub to **J8g (A11)** on the main board, and take
   it out.
3. **Check with the meter on continuity:**
   - AD2 to AF2 (J1−): beeps (the same strip).
   - A22 to AF2: still beeps (the ground strips are still joined to the star through link N).
   - the hub's GND strip to the main board's A11: still beeps, but now only through the Pi
     and the Codec Zero, which is as it should be.
4. Power up and check the relay driver still works: `pinctrl set 25 op dh`, then
   `pinctrl set 25 op dl`. The relay clicks on and off, and the ON LED lights and goes out. With
   no relay fitted (jumper wires in its socket), the ON LED alone shows it.

## What to expect

**Honestly, a modest improvement**, most likely in the panel's whine (the 2–8 kHz band), where the
I2C bursts were measured. Record before and after, the same way as in
[build-log.md](build-log.md) (`arecord`, then `sox`, in three bands), with the panel running.

**What it can't fix:** the Codec Zero sits on the Pi's header and takes its power and ground
from the Pi's own rails. There is always a path from the Pi, through the Codec Zero, to the main
board, and noise inside the Pi reaches the Codec Zero directly. That is why the next build
([next-build-plan.md](next-build-plan.md)) changes the audio card as well as the grounds.
