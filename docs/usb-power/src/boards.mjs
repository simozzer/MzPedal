// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// The USB-powered pedal's stripboards. Each pin says which net it is meant to be on; the checks
// in stripboard.mjs hold the layout to that. The control hub is the 9 V design's, unchanged.

export { hub } from '../../src/boards.mjs';

// a part's pin: [column, row, net, name]
const R = (ref, value, a, b, min = 3) => ({ ref, value, type: 'R', min, pins: [a, b] });
const C = (ref, value, a, b, min = 1) => ({ ref, value, type: 'C', min, pins: [a, b] });   // a ceramic fits 1; a film 5 mm box, 2
const E = (ref, value, plus, minus) => ({ ref, value, type: 'E', min: 1, pins: [plus, minus] });
const D = (ref, value, anode, cathode, min = 4, fill) => ({ ref, value, type: 'D', min, fill, pins: [anode, cathode] });
const pad = (tag, label, c, r, net, side) => ({ tag, label, c, r, net, side });

//============================================================================== the main board
//
// 5 V in from the USB-C socket and on to the Pi; a filtered 5 V (VA) for the buffers; the bypass
// relay and its driver, the input buffer, and the Codec Zero's output back to the relay.
//
export const main = {
    title: 'MAIN BOARD, USB power - 5 V in, bypass relay, input buffer (32 x 22 holes)',
    cols: 32, rows: 22,
    mounts: [[20, 7], [8, 18]],   // T7 and H18: dead copper all round, drilled for standoffs
    cuts: [
        [10, 1],           // row 1's left end: the OUTPUT line's own piece, for J4
        [5, 3], [14, 3],
        [14, 4],
        [5, 5], [14, 5],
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
        [31, 1, 31, 15],   // VA to the op-amp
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

        // power: R3 with C1 and C2 filters the USB 5 V for the buffers - VA, the top strip
        R('R3', '10R', [11, 8, 'V5'], [11, 1, 'VA']),
        E('C1', '220u 16V', [26, 1, 'VA'], [26, 2, 'GND']),
        C('C2', '100n 50V', [27, 1, 'VA'], [27, 2, 'GND']),
        R('R1', '10k', [27, 15, 'VA'], [27, 21, 'VREF']),
        R('R2', '10k', [22, 21, 'VREF'], [22, 17, 'GND']),
        E('C4', '47u 25V', [29, 21, 'VREF'], [29, 22, 'GND']),

        // the input buffer: MCP6021, rail-to-rail on 5 V; pins 1-4 down the left, 8-5 up the right
        { ref: 'U1', value: 'MCP6021', type: 'IC', pins: [
            [23, 14, 'NC1', '1'], [23, 15, 'OPO', '2'], [23, 16, 'OPP', '3'], [23, 17, 'GND', '4'],
            [26, 14, 'NC8', '8'], [26, 15, 'VA', '7'], [26, 16, 'OPO', '6'], [26, 17, 'NC5', '5'],
        ] },
        R('R4', '2M2', [17, 20, 'FXIN'], [17, 17, 'GND']),
        { ...C('C6', '100n film 63V', [19, 20, 'FXIN'], [19, 16, 'OPP'], 2), labelLeft: true },
        R('R5', '2M2', [20, 16, 'OPP'], [20, 21, 'VREF']),
        E('C7', '10u 25V', [29, 16, 'OPO'], [29, 13, 'OPOC']),
        R('R8', '1k', [28, 13, 'OPOC'], [28, 10, 'AUXIN']),
    ],
    pads: [
        // every wire leaves from an edge: column A, column AF, row 1 or row 22
        pad('J1+', 'USB-C socket: VBUS (+5 V)', 1, 8, 'V5'), pad('J1-', 'USB-C socket: GND', 1, 22, 'GND'),
        pad('J2+', "micro-USB lead to the Pi's PWR port: +5 V", 1, 3, 'V5'), pad('J2-', 'micro-USB lead: GND', 2, 22, 'GND'),
        pad('J3', 'INPUT jack tip', 1, 5, 'INJ'), pad('J3s', 'INPUT jack sleeve', 1, 2, 'GND'),
        pad('J4', 'OUTPUT jack tip', 2, 1, 'OUTJ'), pad('J4s', 'OUTPUT jack sleeve', 1, 17, 'GND'),
        pad('J5', 'Codec Zero AUX IN, L and R together', 32, 10, 'AUXIN'), pad('J5g', 'Codec Zero AUX IN GND', 30, 22, 'GND'),
        pad('J6', 'Codec Zero AUX OUT L', 32, 12, 'AUXOUT'), pad('J6g', 'Codec Zero AUX OUT GND', 31, 22, 'GND'),
        pad('J8', 'hub: RELAY', 1, 15, 'RLY'), pad('J8g', 'hub: GND', 1, 11, 'GND'),
        pad('J9+', 'ON LED anode (long lead)', 1, 13, 'LEDA'), pad('J9-', 'ON LED cathode', 1, 9, 'COLL'),
    ],
};

