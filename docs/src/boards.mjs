// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// The pedal's two stripboards, and the buck converter's carrier. Each pin says which net it is
// meant to be on; the checks in stripboard.mjs hold the layout to that.

// a part's pin: [column, row, net, name]
const R = (ref, value, a, b, min = 3) => ({ ref, value, type: 'R', min, pins: [a, b] });
const C = (ref, value, a, b, min = 1) => ({ ref, value, type: 'C', min, pins: [a, b] });   // a ceramic fits 1; a film 5 mm box, 2
const E = (ref, value, plus, minus) => ({ ref, value, type: 'E', min: 1, pins: [plus, minus] });
const D = (ref, value, anode, cathode, min = 4, fill) => ({ ref, value, type: 'D', min, fill, pins: [anode, cathode] });
const pad = (tag, label, c, r, net, side) => ({ tag, label, c, r, net, side });

//============================================================================== the main board
//
// Power in, the bypass relay and its driver, the input buffer, and the Codec Zero's output
// back to the relay.
//
export const main = {
    title: 'MAIN BOARD - power, bypass relay, input buffer (32 x 22 holes)',
    cols: 32, rows: 22,
    mounts: [[20, 7], [8, 18]],   // T7 and H18: dead copper all round, drilled for standoffs
    cuts: [
        [10, 1],           // row 1's left end: the OUTPUT line's own piece, for J4
        [5, 3], [14, 3],
        [14, 4],
        [5, 5], [14, 5], [24, 5],
        [5, 6], [22, 6],
        [14, 8],
        [14, 9],
        [14, 10], [22, 10],
        [14, 11],
        [14, 12],
        [14, 13], [24, 13],
        [24, 14],
        [14, 15], [24, 15],
        [24, 16],
        [24, 17],
        [22, 20],
    ],
    links: [
        [8, 1, 8, 5],      // OUTJ up to the top edge
        [3, 3, 3, 8],      // V5: the relay's coil to the V5 strip
        [13, 3, 13, 9],    // COLL down to the transistor
        [4, 11, 4, 22],    // GND
        [14, 2, 14, 22],   // GND: top rail to bottom rail
        [16, 17, 16, 22],  // GND to the buffer's strip
        [2, 6, 2, 20],     // FX IN down to the buffer
        [31, 1, 31, 15],   // V9 to the op-amp
        [21, 15, 21, 19],  // the buffer's output to its - input
        [28, 16, 28, 19],
    ],
    parts: [
        // the relay: TQ2-5V, pins 1-5 down the left, 10-6 up the right (5 and 6 not fitted)
        { ref: 'K1', value: 'TQ2-5V', type: 'K', pins: [
            [4, 3, 'V5', '1'], [4, 4, 'BYP', '2'], [4, 5, 'INJ', '3'], [4, 6, 'FXIN', '4'],
            [7, 3, 'COLL', '10'], [7, 4, 'BYP', '9'], [7, 5, 'OUTJ', '8'], [7, 6, 'FXOUT', '7'],
        ] },
        E('C3', '47u 25V', [2, 3, 'V5'], [2, 2, 'GND']),
        D('D2', '1N4148', [12, 3, 'COLL'], [12, 8, 'V5']),
        { ref: 'Q1', value: '2N3904', type: 'Q', pins: [[8, 11, 'GND', 'E'], [8, 10, 'BASE', 'B'], [8, 9, 'COLL', 'C']] },
        { ...R('R18', '1k', [10, 15, 'RLY'], [10, 10, 'BASE']), labelLeft: true },
        R('R20', '10k', [11, 15, 'RLY'], [11, 11, 'GND']),
        R('R19', '1k', [6, 8, 'V5'], [6, 13, 'LEDA']),

        // the Codec Zero's output, back to the relay
        R('R11', '100k', [15, 6, 'FXOUT'], [15, 2, 'GND']),
        R('R10', '470R', [17, 6, 'FXOUT'], [17, 10, 'OC']),
        E('C8', '10u 25V', [16, 12, 'AUXOUT'], [16, 10, 'OC']),

        // power
        D('D1', '1N5817', [28, 5, 'IN9'], [28, 1, 'V9'], 4, '#333'),
        E('C1', '100u 25V', [26, 1, 'V9'], [26, 2, 'GND']),
        C('C2', '100n 50V', [27, 1, 'V9'], [27, 2, 'GND']),
        R('R1', '10k', [27, 15, 'V9'], [27, 21, 'VREF']),
        R('R2', '10k', [22, 21, 'VREF'], [22, 17, 'GND']),
        E('C4', '47u 25V', [29, 21, 'VREF'], [29, 22, 'GND']),

        // the input buffer: TL071, pins 1-4 down the left, 8-5 up the right
        { ref: 'U1', value: 'TL071', type: 'IC', pins: [
            [23, 14, 'NUL1', '1'], [23, 15, 'OPO', '2'], [23, 16, 'OPP', '3'], [23, 17, 'GND', '4'],
            [26, 14, 'NC8', '8'], [26, 15, 'V9', '7'], [26, 16, 'OPO', '6'], [26, 17, 'NUL5', '5'],
        ] },
        R('R4', '2M2', [17, 20, 'FXIN'], [17, 17, 'GND']),
        { ...C('C6', '100n film 63V', [19, 20, 'FXIN'], [19, 16, 'OPP'], 2), labelLeft: true },
        R('R5', '2M2', [20, 16, 'OPP'], [20, 21, 'VREF']),
        E('C7', '10u 25V', [29, 16, 'OPO'], [29, 13, 'OPOC']),
        R('R8', '1k', [28, 13, 'OPOC'], [28, 10, 'AUXIN']),
    ],
    pads: [
        // every wire leaves from an edge: column A, column AF, row 1 or row 22
        pad('J1+', 'DC jack: +9 V (its sleeve)', 32, 5, 'IN9'), pad('J1-', 'DC jack: 0 V (its centre pin)', 32, 2, 'GND'),
        pad('J2a', 'buck converter VIN', 24, 1, 'V9'), pad('J2b', 'buck converter GND', 1, 22, 'GND'),
        pad('J2c', 'buck converter 5V out', 1, 8, 'V5'),
        pad('J3', 'INPUT jack tip', 1, 5, 'INJ'), pad('J3s', 'INPUT jack sleeve', 1, 2, 'GND'),
        pad('J4', 'OUTPUT jack tip', 2, 1, 'OUTJ'), pad('J4s', 'OUTPUT jack sleeve', 1, 17, 'GND'),
        pad('J5', 'Codec Zero AUX IN, L and R together', 32, 10, 'AUXIN'), pad('J5g', 'Codec Zero AUX IN GND', 30, 22, 'GND'),
        pad('J6', 'Codec Zero AUX OUT L', 32, 12, 'AUXOUT'), pad('J6g', 'Codec Zero AUX OUT GND', 31, 22, 'GND'),
        pad('J8', 'hub: RELAY', 1, 15, 'RLY'), pad('J8g', 'hub: GND', 1, 11, 'GND'),
        pad('J9+', 'ON LED anode (long lead)', 1, 13, 'LEDA'), pad('J9-', 'ON LED cathode', 1, 9, 'COLL'),
    ],
};

//============================================================================== the control hub
//
// Where the Pi's pins meet the panel: a strip for each, the Pi's wire at the left and the
// panel's at the right, and the DELAY LED's resistor. No cuts and no links: each strip is
// one signal, end to end.
//
export const hub = {
    title: 'CONTROL HUB - the Pi to the panel (24 x 14 holes)',
    cols: 24, rows: 14,
    mounts: [[3, 12], [22, 12]],  // C12 and V12: rows 12 and 13 carry nothing
    cuts: [],
    links: [],
    parts: [
        R('R34', '470R', [8, 11, 'DLED'], [8, 14, 'LEDD']),
    ],
    pads: [
        // the Pi's side: wires to the pins on the underside of its header
        pad('P6', 'Pi pin 6: GND', 1, 1, 'GND'),
        pad('P1', 'Pi pin 1: 3.3 V', 1, 2, 'V33'),
        pad('P3', 'Pi pin 3: SDA (BCM 2)', 1, 3, 'SDA'),
        pad('P5', 'Pi pin 5: SCL (BCM 3)', 1, 4, 'SCL'),
        pad('P29', 'Pi pin 29: BCM 5', 1, 5, 'ENCA'),
        pad('P31', 'Pi pin 31: BCM 6', 1, 6, 'ENCB'),
        pad('P11', 'Pi pin 11: BCM 17', 1, 7, 'ENCSW'),
        pad('P36', 'Pi pin 36: BCM 16', 1, 8, 'DLY'),
        pad('P37', 'Pi pin 37: BCM 26', 1, 9, 'ON'),
        pad('P22', 'Pi pin 22: BCM 25', 1, 10, 'RLY'),
        pad('P32', 'Pi pin 32: BCM 12', 1, 11, 'DLED'),
        // the panel's side
        pad('Q-', 'I2C cable: GND (black)', 24, 1, 'GND'),
        pad('Q+', 'I2C cable: 3.3 V (red)', 24, 2, 'V33'),
        pad('QD', 'I2C cable: SDA (blue)', 24, 3, 'SDA'),
        pad('QC', 'I2C cable: SCL (yellow)', 24, 4, 'SCL'),
        pad('EA', 'encoder A', 24, 5, 'ENCA'), pad('EB', 'encoder B', 24, 6, 'ENCB'), pad('ES', 'encoder push switch', 24, 7, 'ENCSW'),
        pad('DS', 'DELAY footswitch', 24, 8, 'DLY'), pad('O', 'ON footswitch', 24, 9, 'ON'),
        pad('RL', 'main board J8: RELAY', 24, 10, 'RLY'),
        pad('EC', 'encoder C (middle pin)', 13, 1, 'GND'), pad('ES-', 'encoder push switch, other pin', 15, 1, 'GND'),
        pad('DS-', 'DELAY footswitch, other side', 17, 1, 'GND'), pad('O-', 'ON footswitch, other side', 19, 1, 'GND'),
        pad('L-', 'DELAY LED cathode', 21, 1, 'GND'), pad('RG', 'main board J8g: GND', 9, 1, 'GND'),
        pad('L+', 'DELAY LED anode (long lead)', 1, 14, 'LEDD'),
    ],
};

//============================================================================== the buck's carrier
//
// The MP1584EN mini buck module (22 x 17 mm) has no mounting holes: it stands on four wire
// legs, one from each of its pad pairs, over a scrap of stripboard that has them. Its pads are
// not on the 2.54 mm grid, so the legs bend a little to reach. The 5 V is set on the module's
// trimmer, on the bench, before anything is connected to it.
//
export const buck = {
    title: 'BUCK CARRIER - the MP1584EN module on its legs (13 x 9 holes)',
    cols: 13, rows: 9,
    mounts: [[8, 2], [5, 8]],     // H2 and E8: under the module, which stands clear on its legs
    cuts: [
        [6, 3],            // row 3: the 9 V in on the left, the 5 V out on the right
    ],
    links: [],
    parts: [
        // seen from above, turned so its VIN end is on the left and its + pads at the top; each
        // leg from the pad nearer the middle of its pair
        { ref: 'MOD', value: 'MP1584EN buck module, on 4 wire legs', type: 'MOD', raised: true,
          body: [2.29, 1.15, 11.03, 7.84],
          pins: [[3, 3, 'V9', 'VIN+'], [3, 6, 'GND', 'VIN-'], [10, 3, 'V5', 'OUT+'], [10, 6, 'GND', 'OUT-']] },
    ],
    pads: [
        pad('IN', 'main board J2a: 9 V, after D1', 1, 3, 'V9'),
        pad('G', 'main board J2b: GND', 1, 6, 'GND'),
        pad('5V', 'main board J2c: 5 V, for the relay', 12, 3, 'V5'),
        pad('U+', 'micro-USB lead to the Pi: + (red)', 13, 3, 'V5'),
        pad('U-', 'micro-USB lead to the Pi: GND (black)', 13, 6, 'GND'),
    ],
};
