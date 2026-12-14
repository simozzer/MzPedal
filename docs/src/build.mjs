// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// Builds docs/diagrams/*.svg: checks each stripboard against its circuit first, and draws
// nothing if any board is wrong.
//
//     node docs/src/build.mjs

import { writeFileSync, mkdirSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

import { check, draw } from './stripboard.mjs';
import * as boards from './boards.mjs';
import * as schematics from './schematics.mjs';
import { checkBox, boxLayout, lidTemplate } from './box.mjs';
import { stripCheck } from './stripcheck.mjs';

const out = join(dirname(fileURLToPath(import.meta.url)), '..', 'diagrams');
mkdirSync(out, { recursive: true });

const legends = {
    main: {
        legendWidth: 360,
        notes: [
            '23 cuts: make them first, and check each with a meter.',
            "The wire link in column N runs over that column's cuts.",
            'Every wire off the board leaves from its edge: column A or',
            'AF, or the top or bottom row.',
            'Resistors 1/4 W metal film; C1 25 V, other electrolytics 16 V.',
            'U1 in an 8-pin socket, its notch (pin 1) at the top.',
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
    buck: {
        legendWidth: 300,
        notes: [
            'Set the module to 5.1 V first, on the bench: 9 V into',
            'VIN+ and VIN-, a meter on OUT+ and OUT-, and turn its',
            'trimmer gently. Then a dot of nail varnish on the trimmer.',
            'Build it in this order: the cut at F3; the wires off the',
            'board; the standoffs, screwed on (the module covers them);',
            'then the legs - tinned wire or resistor offcuts, about',
            '10 mm, one through the inner hole of each of the module\'s',
            'pad pairs - and the module, about 4 mm above the board.',
            'The legs bend a little: its pads are not on the 2.54 mm grid.',
            'VIN- and OUT- are joined on the module: one ground strip.',
            'Soldered throughout: a loose power contact resets the Pi.',
        ],
        appendix: { height: 130, svg: buckSide },
    },
};

// the carrier from the front, to scale: the lid, the standoffs, the carrier, the legs, the module
function buckSide(k) {
    const o = [], at = (c) => 3 / k + (c - 0.5) * 2.54;   // a column's centre, in mm from the board's edge
    const base = 110, X = (mm) => mm * k, Z = (z) => base - z * k;
    const rect = (x1, x2, z1, z2, fill, extra = '') =>
        o.push(`<rect x="${X(x1)}" y="${Z(z2)}" width="${X(x2 - x1)}" height="${(z2 - z1) * k}" fill="${fill}" ${extra}/>`);
    const text = (x, z, s, size = 3.6, extra = '') => o.push(`<text x="${X(x)}" y="${Z(z)}" font-size="${size}" ${extra}>${s}</text>`);
    const w = 3 / k * 2 + 13 * 2.54;
    o.push(`<text x="0" y="10" font-size="5" font-weight="bold">Side view, from the front, to scale</text>`);
    rect(-6, w + 6, -2.5, 0, '#b8bec4');                                     // the lid
    text(w + 8, -2, 'the lid (the box\'s base)', 3.4, 'fill="#555"');
    const L = 6;                                                               // the standoff
    for (const c of [5, 8]) {
        const cx = at(c);
        rect(cx - 2.5, cx + 2.5, 0, L, '#e6e6e6', 'stroke="#888" stroke-width="0.4"');        // the 6 mm F-F
        rect(cx - 2.2, cx + 2.2, -4.5, -2.5, '#dcdcdc', 'stroke="#888" stroke-width="0.4"');  // the screw's head under the lid
        rect(cx - 2.2, cx + 2.2, L + 1.6, L + 3.2, '#dcdcdc', 'stroke="#888" stroke-width="0.4"'); // the screw's head on top
    }
    rect(0, w, L, L + 1.6, '#e9d8b4', 'stroke="#8a7650" stroke-width="0.4"');  // the carrier
    rect(0, w, L, L + 0.5, '#e3a868');                                         // its copper, underneath
    const m = L + 5.6;                                                         // the module's underside
    for (const c of [3, 10]) o.push(`<line x1="${X(at(c))}" y1="${Z(L - 0.8)}" x2="${X(at(c))}" y2="${Z(m + 0.8)}" stroke="#8a6d10" stroke-width="1.2"/>`);
    const m1 = at(2.29), m2 = at(11.03);
    rect(m1, m2, m, m + 1.6, '#2e6b3a');                                       // the module's board
    rect(m1 + 9, m2 - 3, m + 1.6, m + 4.6, '#9a9a9a', 'stroke="#555" stroke-width="0.4"'); // its inductor, the tallest part
    rect(m1 + 3, m1 + 8, m + 1.6, m + 3.1, '#222');                            // its chip
    for (const [c, side] of [[1, -1], [13, 1]])                                // the wires off the board
        o.push(`<path d="M${X(at(c))} ${Z(L + 1.6)} q 0 ${-3 * k} ${side * 5 * k} ${-4 * k}" fill="none" stroke="#c0392b" stroke-width="1"/>`);
    const dim = (x, z1, z2, s) => {
        o.push(`<path d="M${X(x)} ${Z(z1)}V${Z(z2)}M${X(x) - 1.5} ${Z(z1)}h3M${X(x) - 1.5} ${Z(z2)}h3" stroke="#1a5fb4" stroke-width="0.4"/>`);
        text(x + 1.2, (z1 + z2) / 2 - 0.5, s, 3.3, 'fill="#1a5fb4"');
    };
    dim(w + 4, 0, L, '6 mm F-F standoffs, M2.5: a screw from under the lid (5 mm is fine)');
    dim(w + 4, L + 1.6, m, 'about 4 mm: the legs, the module clear of the screw heads');
    dim(w + 4, m, m + 4.6, 'the module, about 4.5 mm: its top about 16 mm above the lid');
    text(at(3), m + 6, 'VIN legs', 3.2, 'fill="#8a6d10" text-anchor="middle"');
    text(at(10), m + 6, 'OUT legs', 3.2, 'fill="#8a6d10" text-anchor="middle"');
    return o.join('');
}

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
const inBox = checkBox(false);
if (inBox.length) {
    console.error(`box-layout: ${inBox.length} problems`);
    for (const p of inBox) console.error(`   ${p}`);
    bad += inBox.length;
} else {
    writeFileSync(join(out, 'box-layout.svg'), boxLayout(false));
    writeFileSync(join(out, '..', 'strip-check-main.md'), stripCheck(boards.main, 'Main board: checking for solder bridges', {
        'V9|GND': 'a chirp as C1 and C2 charge, then silent',
        'V5|GND': 'a chirp as C3 charges, then silent',
        'VREF|GND': 'a chirp as C4 charges, then silent',
        'COLL|GND': 'silent, or a faint chirp one way (through D2 and C3)',
        'V5|COLL': 'diode test: about 0.5-0.7 V with red on COLL, OL the other way (D2)',
        'COLL|BASE': 'diode test: about 0.6-0.7 V with red on BASE, OL the other way (Q1)',
        'BASE|GND': 'diode test: about 0.6-0.7 V with red on BASE (Q1); about 11k the other way on ohms',
    }, [
        'Every pair of neighbouring copper pieces on the main board: each strip and the next, and the',
        'two sides of every cut. Probe on the copper side; any point on each piece will do.',
        '',
        '**Before you start:**',
        '- Power off. Take everything out of the two sockets: the relay or its links from K1, the TL071',
        '  from U1. Otherwise their insides and the links join some of these pairs.',
        '- The meter on continuity (beep). Where it says diode test, switch to that.',
        '- Readings assume nothing is wired off the board. If the buck, the jacks or the Codec Zero are',
        '  already connected, a chirp on the power pairs can last longer: still fine, if it fades.',
        '',
        '**No pair on this board should give a steady beep.** A steady beep, near 0 ohms, is a bridge:',
        'look along that pair of strips, or across that cut, for solder or a stray whisker of wire.',
        'Extra cuts or a drilled hole in a spare part of a strip (such as AA20 or R8) change nothing here.',
    ]));
    writeFileSync(join(out, '..', 'lid-template.svg'), lidTemplate(false));
    console.log('box-layout.svg   checked: everything in the box, 2 mm apart or more');
}
if (bad) process.exit(1);

for (const [name, make] of Object.entries(schematics)) {
    const file = name.replace(/[A-Z]/g, (m) => '-' + m.toLowerCase()) + '.svg';   // schematicMain -> schematic-main.svg
    writeFileSync(join(out, file), make());
    console.log(file);
}
