// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// What goes where inside the Hammond 1590X: every board and every panel part as a block, in
// millimetres, checked for collisions and then drawn - a plan of each level and a side view.
//
// Inside the box: x 0-114 left to right (as you stand at the pedal), y 0-138 rear to front,
// z 0-52.4 from the lid up to the underside of the top face (Hammond's drawing).
// The panel parts' sizes inside the box are ESTIMATES for typical parts: measure your own
// and change them here; the build checks again.

const BX = 114, BY = 138, BZ = 52.4;
const CLEAR = 2;                                  // the gap every block must keep from every other
const zAxis = (below) => BZ - (below - 3);        // a side hole 'below' mm under the outside top

const blk = (name, x1, x2, y1, y2, z1, z2, kind, note) => ({ name, x1, x2, y1, y2, z1, z2, kind, note });
const fixed = (k) => k === 'top' || k === 'side' || k === 'pillar';
const onLid = (a) => !fixed(a.kind);                            // a board, standing on spacers
const lower = (a) => onLid(a) && a.z1 < 10, upper = (a) => onLid(a) && a.z1 >= 10;

function panel(usb) {
    const p = [
        blk('', 0, 10, 0, 10, 0, BZ, 'pillar'), blk('', 104, 114, 0, 10, 0, BZ, 'pillar'),
        blk('', 0, 10, 128, 138, 0, BZ, 'pillar'), blk('', 104, 114, 128, 138, 0, BZ, 'pillar'),
        blk('screen', 23, 50, 55.5, 83.5, BZ - 10, BZ, 'top'), blk('encoder', 86, 99, 63, 76, BZ - 13, BZ, 'top'),
        blk('DLY', 22.5, 30.5, 92.5, 100.5, BZ - 12, BZ, 'top'), blk('ON', 83.5, 91.5, 92.5, 100.5, BZ - 12, BZ, 'top'),
        blk('DELAY', 17.5, 35.5, 111.5, 129.5, BZ - 30, BZ, 'top'), blk('ON/BYPASS', 78.5, 96.5, 111.5, 129.5, BZ - 30, BZ, 'top'),
        blk('OUTPUT', 0, 30, 21, 38, zAxis(30) - 8, zAxis(30) + 8, 'side'),
        blk('INPUT', 84, 114, 21, 38, zAxis(30) - 8, zAxis(30) + 8, 'side'),
        // the rear: the drilling template draws it from behind, so its left and right swap here
        blk(usb ? 'USB-C' : 'DC', 11, 24, 0, 18, zAxis(24) - 7, zAxis(24) + 7, 'side'),
    ];
    const names = ['RATE', 'DECAY', 'MOD', 'LEVEL', 'TIME', 'REPEATS', 'DELAY', 'REVERB'];
    [16.5, 41.5].forEach((y, row) => [18, 44, 70, 96].forEach((x, i) =>
        p.push(blk(names[row * 4 + i], x - 8.5, x + 8.5, y - 8.5, y + 8.5, BZ - 13, BZ, 'top'))));
    return p;
}

// the boards: level 1 on 5 mm spacers on the lid (6 mm is fine); level 2, the Pi alone, on 17 mm
// spacers (18 is fine). Every spacer stands on bare lid: none lands on a board below.
// holes: each board's mounting holes, as [x, y] in the box, for the lid template
const P = 2.54;
// a stripboard's hole [c, r] in the box: the board centred on (cx, cy), turned 0, 90 (clockwise) or 180
const onBoard = (cols, rows, cx, cy, turn) => ([c, r]) => {
    const dc = (c - (cols + 1) / 2) * P, dr = (r - (rows + 1) / 2) * P;
    return turn === 180 ? [cx - dc, cy - dr] : turn === 90 ? [cx - dr, cy + dc] : [cx + dc, cy + dr];
};
function boards(usb) {
    const main = blk('MAIN BOARD', 12, 96, 2, 60, 5, 14.6, 'board', 'turned round');
    main.holes = [[20, 7], [8, 18]].map(onBoard(32, 22, 54, 31, 180));            // T7, H18
    main.labels = ['T7', 'H18'];
    const hub = blk('CONTROL HUB', 74, 112, 62, 124, 5, 14.6, 'board', 'P pads at the rear');
    hub.holes = [[3, 12], [22, 12]].map(onBoard(24, 14, 93, 93, 90));             // C12, V12
    hub.labels = ['C12', 'V12'];
    // the Pi Zero, long side across, its header along the rear edge: holes 3.5 mm in from each corner
    const pi = blk('Pi + Codec Zero', 5, 70, 64, 94, 17.1, 36.1, 'pi', 'header at the rear');
    pi.holes = [[8.5, 67.5], [66.5, 67.5], [8.5, 90.5], [66.5, 90.5]];
    pi.labels = ['', '', '', ''];
    // Adafruit 5836, 30.5 x 17.7 mm: mark its holes from the board itself
    const ads = blk('ADS7830', 24, 55, 72, 90, 5, 11, 'module', 'under the Pi');
    const b = [main, hub, pi, ads];
    if (!usb) {
        const buck = blk('buck carrier', 10, 43, 100, 123, 5, 15.2, 'module', 'as drawn');
        buck.holes = [[8, 2], [5, 8]].map(onBoard(13, 9, 26.5, 111.5, 0));         // H2, E8
        buck.labels = ['H2', 'E8'];
        b.push(buck);
    }
    return b;
}

export function checkBox(usb = false) {
    const all = [...panel(usb), ...boards(usb)], problems = [];
    const label = (a) => a.name || 'a corner pillar';
    for (const a of all) {
        if (a.x1 < 0 || a.y1 < 0 || a.z1 < 0 || a.x2 > BX || a.y2 > BY || a.z2 > BZ) problems.push(`${label(a)} is outside the box`);
        if (!fixed(a.kind) && (a.x1 < CLEAR || a.y1 < CLEAR || a.x2 > BX - CLEAR || a.y2 > BY - CLEAR))
            problems.push(`${label(a)} is within ${CLEAR} mm of a wall`);
    }
    for (let i = 0; i < all.length; i++) for (let j = i + 1; j < all.length; j++) {
        const a = all[i], b = all[j];
        if (fixed(a.kind) && fixed(b.kind)) continue;
        if (a.x1 < b.x2 + CLEAR && b.x1 < a.x2 + CLEAR && a.y1 < b.y2 + CLEAR && b.y1 < a.y2 + CLEAR &&
            a.z1 < b.z2 + CLEAR && b.z1 < a.z2 + CLEAR)
            problems.push(`${label(a)} and ${label(b)} are closer than ${CLEAR} mm`);
    }
    // a standoff must stand on bare lid: none under a board on a lower level, a 5 mm hex all round
    for (const a of all) for (const [x, y] of a.holes || []) for (const b of all) {
        if (b === a || !onLid(b) || b.z1 >= a.z1) continue;
        if (x > b.x1 - 3 && x < b.x2 + 3 && y > b.y1 - 3 && y < b.y2 + 3)
            problems.push(`a standoff for ${a.name} stands on ${b.name}`);
    }
    return problems;
}

//============================================================================== the drawing

const esc = (s) => String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const fills = { pillar: '#9aa3ab', top: '#f6e7cf', side: '#f6e7cf', board: '#dce8f7', pi: '#d9efd2', module: '#e9e2f5' };

export function boxLayout(usb = false) {
    const S = 2.6, W = 1100, H = 830, o = [];
    o.push(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${W} ${H}" width="${W * 1.4}" height="${H * 1.4}" font-family="Helvetica, Arial, sans-serif">`,
        `<rect width="${W}" height="${H}" fill="#fff"/>`);
    const t = (x, y, s, size = 8, extra = '') => o.push(`<text x="${x}" y="${y}" font-size="${size}" ${extra}>${esc(s)}</text>`);
    t(16, 24, `INSIDE THE BOX - where everything goes in the Hammond 1590X${usb ? ' (USB power)' : ''}`, 15, 'font-weight="bold"');
    t(16, 40, 'Seen from above, through the top face, rear at the top. Two levels: the boards and the small modules low on the lid; the Pi alone on taller spacers above them.', 9.5, 'fill="#444"');
    const all = [...panel(usb), ...boards(usb)];

    // a plan of one level: the blocks it shows, and dashed outlines of the level below or above
    const plan = (ox, oy, title, show, ghost) => {
        t(ox, oy - 8, title, 10.5, 'font-weight="bold"');
        o.push(`<rect x="${ox}" y="${oy}" width="${BX * S}" height="${BY * S}" fill="#fafafa" stroke="#333" stroke-width="1.5" rx="6"/>`);
        for (const a of all) {
            const s = show(a), g = !s && ghost(a);
            if (!s && !g) continue;
            const x = ox + a.x1 * S, y = oy + a.y1 * S, w = (a.x2 - a.x1) * S, h = (a.y2 - a.y1) * S;
            o.push(`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="2" fill="${s ? fills[a.kind] : 'none'}" stroke="${s ? '#345' : '#99a'}" stroke-width="${s ? 1 : 0.8}"${s ? '' : ' stroke-dasharray="4 3"'}/>`);
            if (s) for (const [hx, hy] of a.holes || [])
                o.push(`<circle cx="${ox + hx * S}" cy="${oy + hy * S}" r="${1.5 * S}" fill="#fff" stroke="#2a7" stroke-width="1"/>`);
            if (!s || !a.name) continue;
            const big = a.kind === 'board' || a.kind === 'pi';
            const vertical = big && h > w * 1.3;
            const cx = x + w / 2, cy = y + h / 2;
            const rot = vertical ? ` transform="rotate(-90 ${cx} ${cy})"` : '';
            t(cx, cy + (big ? -3 : 2.5), a.name, big ? 9.5 : 6.5, `text-anchor="middle"${big ? ' font-weight="bold"' : ''}${rot}`);
            if (big) t(cx, cy + 9, `${a.x2 - a.x1} x ${a.y2 - a.y1} mm${a.note ? ', ' + a.note : ''}`, 7, `text-anchor="middle" fill="#456"${rot}`);
        }
        t(ox + BX * S / 2, oy + BY * S + 13, 'front: the footswitches', 8, 'text-anchor="middle" fill="#555"');
        const lx = ox - 6, ly = oy + BY * S / 2, rx = ox + BX * S + 12;
        t(lx, ly, 'left side', 8, `text-anchor="middle" fill="#555" transform="rotate(-90 ${lx} ${ly})"`);
        t(rx, ly, 'right side', 8, `text-anchor="middle" fill="#555" transform="rotate(90 ${rx} ${ly})"`);
    };
    const walls = (a) => a.kind === 'side' || a.kind === 'pillar';
    plan(30, 72, '1. ON THE LID - 5 or 6 mm spacers', (a) => lower(a) || a.kind === 'pillar', (a) => a.kind === 'side');
    plan(385, 72, '2. UPPER LEVEL - 17 or 18 mm spacers', (a) => upper(a) || walls(a), lower);
    plan(740, 72, '3. HANGING FROM THE TOP FACE', (a) => a.kind === 'top' || a.kind === 'pillar', upper);

    // the side view: rear to front across, the lid at the bottom, everything seen through
    const sx = 30, sy = 520, Z = 2.6;
    t(sx, sy - 12, '4. SEEN FROM THE RIGHT SIDE - the heights, everything shown through', 10.5, 'font-weight="bold"');
    o.push(`<rect x="${sx}" y="${sy}" width="${BY * Z}" height="${BZ * Z}" fill="#fafafa" stroke="#333" stroke-width="1.5"/>`);
    for (const kind of ['side', 'top', 'board', 'module', 'pi']) for (const a of all) {
        if (a.kind !== kind) continue;
        const x = sx + a.y1 * Z, y = sy + (BZ - a.z2) * Z, w = (a.y2 - a.y1) * Z, h = (a.z2 - a.z1) * Z;
        o.push(`<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${fills[a.kind]}" fill-opacity="0.8" stroke="#345" stroke-width="0.7"/>`);
    }
    t(sx + BY * Z / 2, sy + BZ * Z + 13, 'the lid - the rear on the left, the front on the right', 8, 'text-anchor="middle" fill="#555"');
    t(sx + BY * Z / 2, sy - 2, 'the top face', 8, 'text-anchor="middle" fill="#555"');
    for (const z of [0, 5, 14.6, 17.1, 36.1, BZ]) {
        const y = sy + (BZ - z) * Z;
        o.push(`<line x1="${sx + BY * Z}" y1="${y}" x2="${sx + BY * Z + 6}" y2="${y}" stroke="#555" stroke-width="0.6"/>`);
        t(sx + BY * Z + 9, y + 3, `${z} mm`, 7, 'fill="#555"');
    }

    // the key
    [['board', 'stripboard'], ['pi', 'Pi + Codec Zero'], ['module', 'small module'], ['top', 'panel part'], ['pillar', 'lid screw pillar']]
        .forEach(([k, s], i) => {
            o.push(`<rect x="30" y="${686 + i * 15}" width="12" height="10" fill="${fills[k]}" stroke="#345" stroke-width="0.7"/>`);
            t(48, 695 + i * 15, s, 8.5);
        });
    o.push('<rect x="30" y="761" width="12" height="10" fill="none" stroke="#99a" stroke-dasharray="4 3"/>');
    t(48, 770, 'on the level below or above', 8.5);

    // the notes
    const notes = [
        ['How to build the stack', true],
        [`- Level 1, on 5 or 6 mm M2.5 spacers: the main board, the control hub, the ADS7830${usb ? '' : ' and the'}`],
        [`  ${usb ? '' : 'buck carrier, '}copper side down, with insulating tape on the lid. Lay every electrolytic on its`],
        ['  side, so nothing on these boards stands more than 8 mm above them.'],
        ['- Level 2, the Pi alone, with the Codec Zero on it: on 17 or 18 mm spacers, all four on bare'],
        ['  lid in front of the main board, its header along the rear edge, towards the hub. Its top is'],
        ['  then about 36 mm up: clear of the pots and the screen. Green circles: the standoffs.'],
        ['- Turn each board as labelled so its wires face what they go to: the main board\'s column AF to'],
        [`  the left (${usb ? 'USB-C' : 'DC'}, the Codec Zero) and column A to the right (INPUT, the hub); the hub`],
        ['  a quarter turn clockwise, its P pads along the rear, towards the Pi\'s header.'],
        ['- Leave the wires long enough to open the lid like a book.'],
        ['What decides it: the height', true],
        ['- 52.4 mm inside. The Pi and Codec Zero stand 19 mm, the pots hang about 13 mm, the footswitches'],
        ['  about 30, and the side jacks sit half way up. The Pi has to go where nothing hangs low: under'],
        ['  the pots and the screen, between the jacks. The floor itself has room: the two boards fit'],
        ['  side by side on the lid, with space to spare.'],
        ['- Every gap here is 2 mm or more, checked when the drawing is built - but with ESTIMATED sizes'],
        ['  for the panel parts. Measure how far yours reach into the box, and change them in'],
        ['  docs/src/box.mjs: the build checks again.'],
    ];
    let ny = 512;
    for (const [l, head] of notes) {
        if (head && ny > 512) ny += 8;
        t(430, ny, l, head ? 10.5 : 8.5, head ? 'font-weight="bold"' : '');
        ny += head ? 15 : 12;
    }
    return o.join('\n') + '\n</svg>';
}

//============================================================================== the lid template
//
// The lid at 1:1 on A4, its inside face up, rear at the top: as you look down into the open box.
// The lid is 121 x 145 outside; the box's inside starts 3.5 mm in from each edge.

export function lidTemplate(usb = false) {
    const ox = 10 + 3.5, oy = 30 + 3.5, o = [];          // the box's inside corner on the page, mm
    const t = (x, y, s, size = 2.6, extra = '') => o.push(`<text x="${x}" y="${y}" font-size="${size}" ${extra}>${esc(s)}</text>`);
    o.push('<?xml version="1.0" encoding="UTF-8"?>',
        '<svg xmlns="http://www.w3.org/2000/svg" width="210mm" height="297mm" viewBox="0 0 210 297" font-family="Helvetica, Arial, sans-serif">',
        '<rect width="210" height="297" fill="#fff"/>');
    t(10, 10, `MzPedal - the lid's standoff holes${usb ? ' (USB power)' : ''} (1:1, print at 100%)`, 4.2, 'font-weight="bold"');
    t(10, 16, 'The lid INSIDE FACE UP, rear edge at the top: as you look down into the open box.', 2.8);
    t(10, 20.5, 'Every cross: centre punch, a 2 mm pilot, then 3 mm. The standoffs all stand on bare lid.', 2.8);

    // the lid, its inside, the corner screw pillars
    o.push(`<rect x="10" y="30" width="121" height="145" rx="6" fill="none" stroke="#000" stroke-width="0.35"/>`,
        `<rect x="${ox}" y="${oy}" width="${BX}" height="${BY}" fill="none" stroke="#999" stroke-width="0.2" stroke-dasharray="1.2 0.8"/>`);
    for (const [x, y] of [[0, 0], [BX - 10, 0], [0, BY - 10], [BX - 10, BY - 10]])
        o.push(`<rect x="${ox + x}" y="${oy + y}" width="10" height="10" fill="#e4e4e4" stroke="#999" stroke-width="0.2"/>`);
    t(70.5, 28, 'REAR - the DC jack end', 2.6, 'text-anchor="middle" font-weight="bold"');
    t(70.5, 179.5, 'FRONT - the footswitch end', 2.6, 'text-anchor="middle"');
    t(7.5, 102.5, 'LEFT - OUTPUT', 2.4, 'text-anchor="middle" transform="rotate(-90 7.5 102.5)"');
    t(134.5, 102.5, 'RIGHT - INPUT', 2.4, 'text-anchor="middle" transform="rotate(90 134.5 102.5)"');

    // the boards' outlines, and their holes
    const cross = (x, y) => o.push(`<circle cx="${x}" cy="${y}" r="1.5" fill="none" stroke="#000" stroke-width="0.25"/>`,
        `<path d="M${x - 2.5} ${y}h5M${x} ${y - 2.5}v5" stroke="#000" stroke-width="0.15"/>`);
    let n = 0;
    for (const a of boards(usb)) {
        const up = a.z1 >= 10;
        o.push(`<rect x="${ox + a.x1}" y="${oy + a.y1}" width="${a.x2 - a.x1}" height="${a.y2 - a.y1}" rx="1" fill="none" stroke="${up ? '#2a7' : '#1a5fb4'}" stroke-width="0.3"${up ? ' stroke-dasharray="2 1"' : ''}/>`);
        const cx = ox + (a.x1 + a.x2) / 2;
        const ty = a.name.startsWith('Pi') ? oy + a.y1 + 4.5 : oy + (a.y1 + a.y2) / 2;
        t(cx, ty, a.name, 2.6, `text-anchor="middle" font-weight="bold" fill="${up ? '#2a7' : '#1a5fb4'}"`);
        t(cx, ty + 3.2, up ? `level 2: ${a.note}` : a.holes ? `level 1, ${a.note}` : 'level 1: mark from the board', 2, `text-anchor="middle" fill="#555"`);
        (a.holes || []).forEach(([x, y], i) => {
            cross(ox + x, oy + y); n++;
            const l = a.labels[i];
            if (l) t(ox + x + 2.2, oy + y - 2, l, 2, 'fill="#555"');
        });
    }

    // the check line
    o.push('<path d="M10 188h100M10 186v4M110 186v4" stroke="#000" stroke-width="0.3"/>');
    t(60, 186, 'check: this line must measure 100 mm', 2.4, 'text-anchor="middle"');

    // the notes
    const notes = [
        ['How to use it', true],
        [`1. Fit the lid on the box and put a strip of tape on its rear edge (the DC jack's end). Take it off.`],
        ['2. Cut the template out along the outer line, lay it on the lid\'s INSIDE face with the rear edges'],
        ['   together, and tape it down.'],
        [`3. Centre punch every cross (${n} of them), then lay each board on its outline: the holes should`],
        ['   sit under the punch marks. Trust the board over the paper if they differ by a millimetre.'],
        ['4. The ADS7830: lay it on its outline, its STEMMA QT sockets towards the rear, and mark two'],
        ['   of its corner holes through the board.'],
        ['5. Drill 2 mm, then 3 mm; deburr both sides so the standoffs sit flat.'],
        ['What goes in each hole', true],
        ['- Blue, level 1 (main board, hub, ADS7830' + (usb ? '' : ', buck carrier') + '): a 6 mm F-F standoff, a 6 mm screw'],
        ['  up through the lid, a 4 mm screw down through the board.'],
        ['- Green, level 2 (the Pi): a 6 mm M-F, its thread down through the lid and a nut under it,'],
        ['  a 12 mm M-F on top: 18 mm. A 4 mm screw down through the Pi.'],
        ['- Insulating tape on the lid under every level-1 board. The rubber feet clear of the nuts.'],
    ];
    let y = 197;
    for (const [l, head] of notes) {
        if (head && y > 197) y += 2;
        t(10, y, l, head ? 3 : 2.5, head ? 'font-weight="bold"' : '');
        y += head ? 4.5 : 3.7;
    }
    return o.join('\n') + '\n</svg>\n';
}
