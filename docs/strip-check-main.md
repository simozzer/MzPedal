# Main board: checking for solder bridges

Every pair of neighbouring copper pieces on the main board: each strip and the next, and the
two sides of every cut. Probe on the copper side; any point on each piece will do.

**Before you start:**
- Power off. Take everything out of the two sockets: the relay or its links from K1, the TL071
  from U1. Otherwise their insides and the links join some of these pairs.
- The meter on continuity (beep). Where it says diode test, switch to that.
- Readings assume nothing is wired off the board. If the buck, the jacks or the Codec Zero are
  already connected, a chirp on the power pairs can last longer: still fine, if it fades.

**No pair on this board should give a steady beep.** A steady beep, near 0 ohms, is a bridge:
look along that pair of strips, or across that cut, for solder or a stray whisker of wire.
Extra cuts or a drilled hole in a spare part of a strip (such as AA20 or R8) change nothing here.

| ✓ | Where | Probe | Probe | Nets | Expect |
|---|---|---|---|---|---|
| [ ] | across the cut at J1 | I1 | K1 | OUTJ / V9 | silent: no beep |
| [ ] | rows 1 and 2 | A1 | A2 | OUTJ / GND | silent: no beep |
| [ ] | rows 1 and 2 | K1 | K2 | V9 / GND | a chirp as C1 and C2 charge, then silent |
| [ ] | rows 2 and 3 | A2 | A3 | GND / V5 | a chirp as C3 charges, then silent |
| [ ] | rows 2 and 3 | F2 | F3 | GND / COLL | silent, or a faint chirp one way (through D2 and C3) |
| [ ] | across the cut at E3 | D3 | F3 | V5 / COLL | diode test: about 0.5-0.7 V with red on COLL, OL the other way (D2) |
| [ ] | rows 3 and 4 | A3 | A4 | V5 / BYP | silent: no beep |
| [ ] | rows 3 and 4 | F3 | F4 | COLL / BYP | silent: no beep |
| [ ] | rows 4 and 5 | A4 | A5 | BYP / INJ | silent: no beep |
| [ ] | rows 4 and 5 | F4 | F5 | BYP / OUTJ | silent: no beep |
| [ ] | across the cut at E5 | D5 | F5 | INJ / OUTJ | silent: no beep |
| [ ] | rows 5 and 6 | A5 | A6 | INJ / FXIN | silent: no beep |
| [ ] | rows 5 and 6 | F5 | F6 | OUTJ / FXOUT | silent: no beep |
| [ ] | across the cut at E6 | D6 | F6 | FXIN / FXOUT | silent: no beep |
| [ ] | rows 8 and 9 | A8 | A9 | V5 / COLL | diode test: about 0.5-0.7 V with red on COLL, OL the other way (D2) |
| [ ] | rows 9 and 10 | A9 | A10 | COLL / BASE | diode test: about 0.6-0.7 V with red on BASE, OL the other way (Q1) |
| [ ] | across the cut at N10 | M10 | O10 | BASE / OC | silent: no beep |
| [ ] | rows 10 and 11 | A10 | A11 | BASE / GND | diode test: about 0.6-0.7 V with red on BASE (Q1); about 11k the other way on ohms |
| [ ] | across the cut at V10 | U10 | W10 | OC / AUXIN | silent: no beep |
| [ ] | rows 12 and 13 | Y12 | Y13 | AUXOUT / OPOC | silent: no beep |
| [ ] | rows 13 and 14 | A13 | A14 | LEDA / NUL1 | silent: no beep |
| [ ] | rows 13 and 14 | Y13 | Y14 | OPOC / NC8 | silent: no beep |
| [ ] | across the cut at X14 | W14 | Y14 | NUL1 / NC8 | silent: no beep |
| [ ] | rows 14 and 15 | A14 | A15 | NUL1 / RLY | silent: no beep |
| [ ] | rows 14 and 15 | O14 | O15 | NUL1 / OPO | silent: no beep |
| [ ] | rows 14 and 15 | Y14 | Y15 | NC8 / V9 | silent: no beep |
| [ ] | across the cut at N15 | M15 | O15 | RLY / OPO | silent: no beep |
| [ ] | rows 15 and 16 | A15 | A16 | RLY / OPP | silent: no beep |
| [ ] | across the cut at X15 | W15 | Y15 | OPO / V9 | silent: no beep |
| [ ] | rows 15 and 16 | O15 | O16 | OPO / OPP | silent: no beep |
| [ ] | rows 15 and 16 | Y15 | Y16 | V9 / OPO | silent: no beep |
| [ ] | across the cut at X16 | W16 | Y16 | OPP / OPO | silent: no beep |
| [ ] | rows 16 and 17 | A16 | A17 | OPP / GND | silent: no beep |
| [ ] | rows 16 and 17 | Y16 | Y17 | OPO / NUL5 | silent: no beep |
| [ ] | across the cut at X17 | W17 | Y17 | GND / NUL5 | silent: no beep |
| [ ] | rows 19 and 20 | A19 | A20 | OPO / FXIN | silent: no beep |
| [ ] | rows 20 and 21 | A20 | A21 | FXIN / VREF | silent: no beep |
| [ ] | rows 21 and 22 | A21 | A22 | VREF / GND | a chirp as C4 charges, then silent |

## Spare copper

These pairs have an unused piece of strip on one side. A bridge there does no harm on its own,
but clean it up: two such bridges can join nets through the spare piece. All should be silent.
They run column by column, top to bottom, so the probes walk straight down the board.

| ✓ | Probe | Probe | Where |
|---|---|---|---|
| [ ] | A6 | A7 | rows 6 and 7 |
| [ ] | A7 | A8 | rows 7 and 8 |
| [ ] | A11 | A12 | rows 11 and 12 |
| [ ] | A12 | A13 | rows 12 and 13 |
| [ ] | A17 | A18 | rows 17 and 18 |
| [ ] | A18 | A19 | rows 18 and 19 |
| [ ] | F6 | F7 | rows 6 and 7 |
| [ ] | I17 | I18 | rows 17 and 18 |
| [ ] | I18 | I19 | rows 18 and 19 |
| [ ] | M3 | O3 | across the cut at N3 |
| [ ] | M4 | O4 | across the cut at N4 |
| [ ] | M5 | O5 | across the cut at N5 |
| [ ] | M8 | O8 | across the cut at N8 |
| [ ] | M9 | O9 | across the cut at N9 |
| [ ] | M11 | O11 | across the cut at N11 |
| [ ] | M12 | O12 | across the cut at N12 |
| [ ] | M13 | O13 | across the cut at N13 |
| [ ] | O2 | O3 | rows 2 and 3 |
| [ ] | O5 | O6 | rows 5 and 6 |
| [ ] | O9 | O10 | rows 9 and 10 |
| [ ] | O10 | O11 | rows 10 and 11 |
| [ ] | O11 | O12 | rows 11 and 12 |
| [ ] | O12 | O13 | rows 12 and 13 |
| [ ] | O13 | O14 | rows 13 and 14 |
| [ ] | U6 | W6 | across the cut at V6 |
| [ ] | U6 | U7 | rows 6 and 7 |
| [ ] | U20 | W20 | across the cut at V20 |
| [ ] | W5 | Y5 | across the cut at X5 |
| [ ] | W9 | W10 | rows 9 and 10 |
| [ ] | W10 | W11 | rows 10 and 11 |
| [ ] | W13 | Y13 | across the cut at X13 |
| [ ] | W19 | W20 | rows 19 and 20 |
| [ ] | W20 | W21 | rows 20 and 21 |
| [ ] | Y4 | Y5 | rows 4 and 5 |
| [ ] | Y5 | Y6 | rows 5 and 6 |
| [ ] | Y17 | Y18 | rows 17 and 18 |
