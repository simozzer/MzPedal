# MzPedal wiring: quick reference

Every wire between the boards and the panel parts, in build order, with the test for each
stage. Holes are named as on the board layouts: a column letter, then a row number.

**The rules:** power off before changing anything. Test each stage before starting the next.

## 1. Power (no Pi yet)

| From | To |
|---|---|
| DC jack **sleeve** (+9 V, centre negative) | main board **J1+** AF5 |
| DC jack **centre pin** (0 V) | main board **J1−** AF2 |
| buck carrier **IN** A3 | main board **J2a** X1 |
| buck carrier **G** A6 | main board **J2b** AD2, beside J1− (the star point) |
| buck carrier **5V** L3 | main board **J2c** A8 |
| buck carrier **U+** M3 | micro-USB lead **+** (red) |
| buck carrier **U−** M6 | micro-USB lead **GND** (black) |

The DC jack must be **plastic bodied**: its sleeve carries +9 V and must not touch the box.

**The star point:** J2b goes in AD2, right beside J1−, so the Pi's current goes straight from the
buck to the DC jack, and never along the ground strips the audio uses. See
[star-ground.md](star-ground.md).

**Test:** with 9–12 V in, measure from GND:

| Where | Expect |
|---|---|
| the V9 strip, after D1 | about 8.7 V (more on a 12 V supply) |
| buck U+ | **5.0–5.25 V**; check this before the Pi goes on |
| VREF | about half the supply |

## 2. The Pi alone

Micro-USB lead into the Pi's **PWR IN** (the corner socket, not the middle one).

**Test:** it boots, joins Wi-Fi, and `ssh` works. Then `vcgencmd get_throttled` gives `0x0`.

Then load it fully for 5 minutes (`stress -c 4`, or `yes > /dev/null &` four times and
`pkill yes` after): `get_throttled` still `0x0`, and buck U+ still 5.0–5.25 V on the meter.
Bare on the bench it reaches about 75 °C (`vcgencmd measure_temp`); that is normal, and the
pedal takes far less than this. It is why the Pi gets a heatsink in the box.

## 3. Audio

| From | To |
|---|---|
| INPUT jack **tip** | main board **J3** A5 |
| INPUT jack **sleeve** | main board **J3s** A2 |
| OUTPUT jack **tip** | main board **J4** B1 |
| OUTPUT jack **sleeve** | main board **J4s** A17 |
| Codec Zero **P1 holes 1 and 3**, linked by a bare wire | main board **J5** AF10 |
| Codec Zero **P1 hole 2** | main board **J5g** AD22 |
| Codec Zero **P2 hole 1** | main board **J6** AF12 |
| Codec Zero **P2 hole 2** | main board **J6g** AE22 |

P1 is by the mic socket, P2 by the speaker terminal. Hole 1 is the square pad. Twist each
signal wire with its ground.

**Test:** with the effect-on links in K1 (D5–D6 and G5–G6), the guitar plays through the
effects. Try `echo "drive on" > /run/mzpedal/control`.

## 4. The Pi to the hub

Your 11 wires, onto the hub's header pins in column A:

| Hub hole | Hub pad | Pi pin | What | Your wire |
|---|---|---|---|---|
| A1 | P6 | 6 | GND | blue |
| A2 | P1 | 1 | 3.3 V | red (top) |
| A3 | P3 | 3 | I2C SDA | grey |
| A4 | P5 | 5 | I2C SCL | yellow (top) |
| A5 | P29 | 29 | encoder A | purple |
| A6 | P31 | 31 | encoder B | orange |
| A7 | P11 | 11 | encoder push | dark green |
| A8 | P36 | 36 | DELAY footswitch | yellow (left) |
| A9 | P37 | 37 | ON footswitch | brown |
| A10 | P22 | 22 | relay | red (left) |
| A11 | P32 | 32 | DELAY LED | green (left) |

The hub to the main board:

| From (hub) | To (main board) |
|---|---|
| **RL** X10 | **J8** A15 |

There is **no ground wire** between the hub and the main board: the hub's ground comes from the
Pi's pin 6 only, so the knobs' and the screen's currents go straight back to the Pi and not
through the main board. The relay still works: its signal's return finds its way through the Pi.

**Test:** `pinctrl set 25 op dh`, then `pinctrl set 25 op dl`: the relay clicks on, then off
(with the relay in K1).

## 5. LEDs and footswitches

| Part | Wire | To |
|---|---|---|
| ON LED | anode (long leg) | main board **J9+** A13 |
| ON LED | cathode | main board **J9−** A9 |
| DELAY LED | anode (long leg) | hub **L+** A14 |
| DELAY LED | cathode | hub **L−** U1 |
| DELAY footswitch | one lug | hub **DS** X8 |
| DELAY footswitch | other lug | hub **DS−** Q1 |
| ON footswitch | one lug | hub **O** X9 |
| ON footswitch | other lug | hub **O−** S1 |

The footswitches are simple on/off buttons: either lug to either pad.

**Test:**

| Command | Expect |
|---|---|
| `pinctrl set 12 op dh` | the DELAY LED lights (`dl` turns it off) |
| `pinctrl set 16 ip pu`, then `pinctrl get 16` | **lo** while the DELAY footswitch is pressed, **hi** when not |
| `pinctrl set 26 ip pu`, then `pinctrl get 26` | the same for the ON footswitch |

## 6. The encoder

| Encoder pin | To (hub) |
|---|---|
| **A** (3-pin side, one end) | **EA** X5 |
| **C** (3-pin side, middle) | **EC** M1 |
| **B** (3-pin side, other end) | **EB** X6 |
| push switch, one pin (2-pin side) | **ES** X7 |
| push switch, other pin | **ES−** O1 |

If it counts the wrong way when turned, swap A and B.

**Test:** `pinctrl set 17 ip pu`, then `pinctrl get 17`: **lo** while the knob is pushed in.

## 7. The knob board and the screen (I2C)

| From (hub) | To (ADS7830) |
|---|---|
| **Q−** X1 | **GND** |
| **Q+** X2 | **VIN** |
| **QD** X3 | **SDA** |
| **QC** X4 | **SCL** |

Then a **STEMMA QT cable**, 100 mm or longer, from either of the ADS7830's sockets to the
screen. No soldering.

**Test:** `i2cdetect -y 1` shows **1a** (the Codec Zero), **48** (the knob board) and **3c**
or **3d** (the screen). If one is missing, check SDA and SCL aren't swapped, and the STEMMA
plugs are pushed fully home.

## 8. The pots

Each pot seen from the front, shaft towards you, lugs at the bottom:

| Lug | To |
|---|---|
| left | GND, joined across all 8 pots |
| middle (wiper) | its ADS7830 input, below |
| right | 3.3 V (the ADS7830's VIN), joined across all 8 pots |

| ADS7830 | A0 | A1 | A2 | A3 | A4 | A5 | A6 | A7 |
|---|---|---|---|---|---|---|---|---|
| Pot | GAIN | TONE | MOD | LEVEL | TIME | REPEATS | DELAY | REVERB |

Clockwise then turns each value up.

## Before closing the box

- Lay everything out with the lid open beside the box, like a book: are the wires long enough?
- Run it for half an hour: listen for hum, crackles or dropouts.
- `vcgencmd measure_temp` with the lid on: under 70 °C.
- Photograph the wiring.
- Hot glue on the wires just past the joints, last of all.
