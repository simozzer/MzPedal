// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// Builds docs/usb-power/diagrams/*.svg, the USB-powered design: checks each stripboard against
// its circuit first, and draws nothing if any board is wrong.
//
//     node docs/usb-power/src/build.mjs

import { writeFileSync, mkdirSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

import { check, draw } from '../../src/stripboard.mjs';
import * as boards from './boards.mjs';
import * as schematics from './schematics.mjs';
import { checkBox, boxLayout } from '../../src/box.mjs';

const out = join(dirname(fileURLToPath(import.meta.url)), '..', 'diagrams');
mkdirSync(out, { recursive: true });

const legends = {
    main: {
        legendWidth: 360,
        notes: [
            '22 cuts: make them first, and check each with a meter.',
            "The wire link in column N runs over that column's cuts.",
            'Every wire off the board leaves from its edge: column A or',
            'AF, or the top or bottom row.',
            'Resistors 1/4 W metal film; electrolytics 16 V or more.',
            'U1: MCP6021-I/P (DIP-8), in an 8-pin socket, its notch',
            '(pin 1) at the top. Not a TL071: that needs 9 V.',
            "J1 and J2 carry the Pi's current: use 0.5 mm² wire. So does",
            'the link C3-C8 between them: make it of 0.6 mm wire or more.',
            'Electrolytics: + as marked. Diodes: the band as drawn.',
            'K1: check it before soldering. At rest pins 3-2 and 8-9',
            'conduct; 5 V on 1 (+) and 10 (-) clicks it, and then 3-4',
            'and 8-7 conduct instead. Pins 5 and 6 are not fitted.',
            'Q1: 2N3904 with its flat face to the right, as drawn. A BC547',
            'has its leads the other way round: turn it to match E, B, C.',
        ],
    },
    hub: {
        legendWidth: 380,
        notes: [
            'No cuts and no links: each strip is one signal, end to end.',
            'P pads: short wires to the pins on the underside of the',
            "Pi's header, by physical pin number.",
            'Panel pads: fit pin headers and use plug-in leads, or',
            'solder the panel wires straight on.',
        ],
    },
};

let bad = 0;
for (const [name, board] of Object.entries(boards)) {
    const problems = check(board);
    if (problems.length) {
        console.error(`${name}: ${problems.length} problems`);
        for (const p of problems) console.error(`   ${p}`);
        bad += problems.length;
        continue;
    }
    writeFileSync(join(out, `board-${name}.svg`), draw({ ...board, ...legends[name] }));
    console.log(`board-${name}.svg   checked: every net joined, none touching`);
}
const inBox = checkBox(true);
if (inBox.length) {
    console.error(`box-layout: ${inBox.length} problems`);
    for (const p of inBox) console.error(`   ${p}`);
    bad += inBox.length;
} else {
    writeFileSync(join(out, 'box-layout.svg'), boxLayout(true));
    console.log('box-layout.svg   checked: everything in the box, 2 mm apart or more');
}
if (bad) process.exit(1);

for (const [name, make] of Object.entries(schematics)) {
    const file = name.replace(/[A-Z]/g, (m) => '-' + m.toLowerCase()) + '.svg';   // schematicMain -> schematic-main.svg
    writeFileSync(join(out, file), make());
    console.log(file);
}
