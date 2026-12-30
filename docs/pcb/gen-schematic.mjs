// Writes the combined board's KiCad schematic from the parts list below.
//
//   node docs/pcb/gen-schematic.mjs        (KiCad 10 installed in its usual place)
//
// Every pin gets a short wire and a net label: parts with the same label are joined. Symbols
// come from KiCad's own libraries, copied into the schematic; the relay and the buck module are
// drawn here, as KiCad has neither. The output goes in docs/pcb/mzpedal-board/.

import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
const out = path.join(here, 'mzpedal-board');
const kicad = process.env.KICAD_SHARE || 'C:/Program Files/KiCad/10.0/share/kicad';
const project = 'mzpedal-board';

//============================================================================== footprints
const FP = {
    R: 'Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal',
    C: 'Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm',
    FILM: 'Capacitor_THT:C_Rect_L7.2mm_W2.5mm_P5.00mm_FKS2_FKP2_MKS2_MKP2',
    E5: 'Capacitor_THT:CP_Radial_D5.0mm_P2.00mm',
    E63: 'Capacitor_THT:CP_Radial_D6.3mm_P2.50mm',
    E8: 'Capacitor_THT:CP_Radial_D8.0mm_P3.50mm',
    L: 'Inductor_THT:L_Radial_D10.0mm_P5.00mm_Fastron_07M',
    DO41: 'Diode_THT:D_DO-41_SOD81_P10.16mm_Horizontal',
    DO35: 'Diode_THT:D_DO-35_SOD27_P7.62mm_Horizontal',
    TO92: 'Package_TO_SOT_THT:TO-92_Inline',
    DIP8: 'Package_DIP:DIP-8_W7.62mm_Socket',
    DIP10: 'Package_DIP:DIP-10_W7.62mm',
    XH: n => `Connector_JST:JST_XH_B${n}B-XH-A_1x${String(n).padStart(2, '0')}_P2.50mm_Vertical`,
    BUCK: 'Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical',
};

//============================================================================== the parts
// [ref, symbol, value, footprint, { pin: net }], in sections; a pin set to null is left
// unconnected on purpose.
const R = (ref, value, a, b) => [ref, 'Device:R', value, FP.R, { 1: a, 2: b }];
const C = (ref, value, a, b, fp = FP.C) => [ref, 'Device:C', value, fp, { 1: a, 2: b }];
const E = (ref, value, plus, minus, fp) => [ref, 'Device:C_Polarized', value, fp, { 1: plus, 2: minus }];
const XH = (ref, name, nets) => [ref, `Connector_Generic:Conn_01x${String(nets.length).padStart(2, '0')}`, name,
    FP.XH(nets.length), Object.fromEntries(nets.map((n, i) => [i + 1, n]))];

const sections = [
    { title: 'POWER: one supply, split at the star point', note: [
        'The DC jack, the reverse-polarity diode and the main reservoir are the STAR POINT.',
        'Each branch (the Pi, the audio, the relay) takes its own track back to it, ground too.',
        'The Pi branch: the buck module, then a 10 uH filter, then 470 uF + 100 nF.',
        'U2 is a Pololu S9V11F5S6CMA (5 V, 1.5 A, 2-16 V in). EN (joined to VIN on the module, by its',
        'cutoff trimmer), PG and SEL are left unconnected. It has no reverse protection: D1 gives it.',
      ], cols: 3, parts: [
        XH('J1', 'DC IN', ['+9V_IN', 'GND']),
        ['D1', 'Device:D_Schottky', '1N5817', FP.DO41, { 1: '+9V', 2: '+9V_IN' }],
        E('C1', '220u 25V', '+9V', 'GND', FP.E8),
        C('C2', '100n', '+9V', 'GND'),
        ['U2', 'MzPedal:BUCK_MODULE', 'Pololu S9V11F5S6CMA', FP.BUCK, { 1: '+5V_BUCK', 2: 'GND', 3: '+9V', 4: null, 5: null }],
        ['L1', 'Device:L', '10uH 2A', FP.L, { 1: '+5V_BUCK', 2: '+5V' }],
        E('C11', '470u 16V', '+5V', 'GND', FP.E8),
        C('C12', '100n', '+5V', 'GND'),
        XH('J4', 'PI POWER', ['+5V', 'GND']),
      ] },
    { title: 'AUDIO SUPPLY: filtered 9 V and the half-supply reference', note: [
        'The buffer\'s own filter keeps the Pi\'s noise off its supply.',
      ], cols: 3, parts: [
        R('R3', '100R', '+9V', '+9V_AUDIO'),
        E('C9', '100u 25V', '+9V_AUDIO', 'GND', FP.E63),
        C('C10', '100n', '+9V_AUDIO', 'GND'),
        R('R1', '10k', '+9V_AUDIO', 'VREF'),
        R('R2', '10k', 'VREF', 'GND'),
        E('C4', '47u 25V', 'VREF', 'GND', FP.E5),
      ] },
    { title: 'INPUT BUFFER: gain of 2, to the audio card', note: [
        'Gain = 1 + R6/R7 = 2 (6 dB). Change R6 for more or less.',
        'CARD IN: 1 signal, 2 reference, 3 shield. To the card\'s 3.5 mm jack: 1 and 3. Balanced, to its',
        'P6 header: 1 to left +, 2 to left -, 3 to GND. Pin 2 is tracked from the buffer\'s own ground.',
      ], cols: 3, parts: [
        XH('J2', 'INPUT', ['GUITAR_IN', 'GND']),
        R('R4', '2M2', 'BUF_IN', 'GND'),
        C('C6', '100n film', 'BUF_IN', 'BUF_PLUS', FP.FILM),
        R('R5', '2M2', 'BUF_PLUS', 'VREF'),
        ['U1', 'Amplifier_Operational:TL071', 'TL071', FP.DIP8,
            { 1: null, 2: 'BUF_MINUS', 3: 'BUF_PLUS', 4: 'GND', 5: null, 6: 'BUF_OUT', 7: '+9V_AUDIO', 8: null }],
        R('R6', '10k', 'BUF_OUT', 'BUF_MINUS'),
        R('R7', '10k', 'BUF_MINUS', 'GAIN_C'),
        E('C5', '22u 25V', 'GAIN_C', 'GND', FP.E5),
        E('C7', '10u 25V', 'BUF_OUT', 'BUF_OUT_AC', FP.E5),
        R('R8', '100R', 'BUF_OUT_AC', 'TO_CARD'),
        R('R9', '100k', 'TO_CARD', 'GND'),
        XH('J5', 'CARD IN', ['TO_CARD', 'GND', 'GND']),   // signal, reference (the buffer's ground), shield
      ] },
    { title: 'FROM THE CARD, AND THE TRUE BYPASS RELAY', note: [
        'Relay off: the guitar goes straight to the amp (true bypass).',
        'Relay on: the guitar goes to the buffer, and the card\'s output to the amp.',
        'The ON LED lights from the relay\'s own current.',
      ], cols: 3, parts: [
        XH('J6', 'CARD OUT', ['FROM_CARD', 'GND']),
        E('C8', '10u 25V', 'FROM_CARD', 'FROM_CARD_AC', FP.E5),
        R('R10', '470R', 'FROM_CARD_AC', 'FX_OUT'),
        R('R11', '100k', 'FX_OUT', 'GND'),
        ['K1', 'MzPedal:TQ2-5V', 'TQ2-5V', FP.DIP10,
            { 1: '+5V', 10: 'RELAY_COIL', 3: 'GUITAR_IN', 2: 'BYPASS', 4: 'BUF_IN', 8: 'AMP_OUT', 9: 'BYPASS', 7: 'FX_OUT' }],
        XH('J3', 'OUTPUT', ['AMP_OUT', 'GND']),
        ['D2', 'Device:D', '1N4148', FP.DO35, { 1: '+5V', 2: 'RELAY_COIL' }],
        ['Q1', 'Transistor_BJT:2N3904', '2N3904', FP.TO92, { 1: 'GND', 2: 'Q1_BASE', 3: 'RELAY_COIL' }],
        E('C3', '47u 25V', '+5V', 'GND', FP.E5),
        R('R18', '1k', 'RELAY', 'Q1_BASE'),
        R('R20', '10k', 'RELAY', 'GND'),
        R('R19', '1k', '+5V', 'ON_LED_A'),
        XH('J12', 'ON LED', ['ON_LED_A', 'RELAY_COIL']),
      ] },
    { title: 'THE PANEL: the Pi\'s pins to the knobs, screen, switches and LEDs', note: [
        'PI GPIO pins in order: Pi pin 6 GND, 1 3.3V, 3 SDA, 5 SCL, 29 BCM5, 31 BCM6,',
        '11 BCM17, 36 BCM16, 37 BCM26, 22 BCM25, 32 BCM12 (as the old hub).',
        'R35 and R36 soften the I2C bursts from the knobs and the screen.',
      ], cols: 3, parts: [
        XH('J7', 'PI GPIO', ['GND', '+3V3', 'SDA_PI', 'SCL_PI', 'ENC_A', 'ENC_B', 'ENC_SW', 'DELAY_SW', 'ON_SW', 'RELAY', 'DELAY_LED']),
        R('R35', '100R', 'SDA_PI', 'SDA'),
        R('R36', '100R', 'SCL_PI', 'SCL'),
        XH('J8', 'KNOBS+SCREEN', ['GND', '+3V3', 'SDA', 'SCL']),
        XH('J9', 'ENCODER', ['ENC_A', 'GND', 'ENC_B', 'ENC_SW', 'GND']),
        XH('J10', 'ON SWITCH', ['ON_SW', 'GND']),
        XH('J11', 'DELAY SWITCH', ['DELAY_SW', 'GND']),
        R('R34', '470R', 'DELAY_LED', 'DELAY_LED_A'),
        XH('J13', 'DELAY LED', ['DELAY_LED_A', 'GND']),
      ] },
];

// power flags: nets fed from a connector or through a part, that feed a chip's supply pin
const powerFlags = ['GND', '+9V_AUDIO'];

//============================================================================== s-expressions
function parse(text) {
    let i = 0;
    const next = () => {
        while (/\s/.test(text[i])) i++;
        if (text[i] === '(') {
            i++;
            const list = [];
            for (;;) {
                while (/\s/.test(text[i])) i++;
                if (text[i] === ')') { i++; return list; }
                list.push(next());
            }
        }
        if (text[i] === '"') {
            let j = i + 1;
            while (text[j] !== '"') j += text[j] === '\\' ? 2 : 1;
            const s = text.slice(i, j + 1); i = j + 1; return s;
        }
        let j = i;
        while (!/[\s()]/.test(text[j])) j++;
        const s = text.slice(i, j); i = j; return s;
    };
    return next();
}
const str = x => JSON.stringify(x);
const unq = s => JSON.parse(s);
function emit(x, ind = '') {
    if (!Array.isArray(x)) return x;
    const simple = x.every(e => !Array.isArray(e));
    if (simple) return `${ind}(${x.join(' ')})`;
    const parts = [];
    let head = [];
    for (const e of x) { if (Array.isArray(e)) break; head.push(e); }
    for (const e of x.slice(head.length)) parts.push(Array.isArray(e) ? emit(e, ind + '\t') : ind + '\t' + e);
    return `${ind}(${head.join(' ')}\n${parts.join('\n')}\n${ind})`;
}
const find = (list, key) => list.find(e => Array.isArray(e) && e[0] === key);
const findAll = (list, key) => list.filter(e => Array.isArray(e) && e[0] === key);

//============================================================================== symbols
const libCache = {};
function libSymbol(lib, name) {
    libCache[lib] ??= parse(fs.readFileSync(path.join(kicad, 'symbols', `${lib}.kicad_sym`), 'utf8'));
    const sym = findAll(libCache[lib], 'symbol').find(s => unq(s[1]) === name);
    if (!sym) throw new Error(`no symbol ${lib}:${name}`);
    const ext = find(sym, 'extends');
    if (!ext) return structuredClone(sym);
    // a symbol made from another: the parent's drawing, with this one's fields
    const parentName = unq(ext[1]);
    const parent = libSymbol(lib, parentName);
    const own = findAll(sym, 'property');
    const names = new Set(own.map(e => e[1]));
    const props = [...findAll(libSymbol(lib, unq(ext[1])), 'property').filter(e => !names.has(e[1])), ...own];
    const flat = [parent[0], str(name)];
    for (const e of parent.slice(2)) {
        if (Array.isArray(e) && e[0] === 'property') continue;
        if (Array.isArray(e) && e[0] === 'symbol') {
            const sub = structuredClone(e);
            sub[1] = str(unq(sub[1]).replace(parentName, name));
            flat.push(sub);
            continue;
        }
        flat.push(e);
        if (Array.isArray(e) && e[0] === 'on_board') flat.push(...props);
    }
    if (!flat.some(e => Array.isArray(e) && e[0] === 'property')) flat.splice(2, 0, ...props);
    return flat;
}

// the relay: Panasonic TQ2 (2 form C), pins 1-4 and 7-10 on a DIP-10 spacing
// unpowered, 3 is joined to 2 and 8 to 9: that is the bypass
const pin = (type, x, y, rot, name, num) =>
    `(pin ${type} line (at ${x} ${y} ${rot}) (length 2.54) (name "${name}" (effects (font (size 1.27 1.27)))) (number "${num}" (effects (font (size 1.27 1.27)))))`;
const ownSymbols = {
    'TQ2-5V': `(symbol "TQ2-5V" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes)
        (property "Reference" "K" (at 0 11.43 0) (effects (font (size 1.27 1.27))))
        (property "Value" "TQ2-5V" (at 0 -11.43 0) (effects (font (size 1.27 1.27))))
        (property "Footprint" "Package_DIP:DIP-10_W7.62mm" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))
        (property "Datasheet" "~" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))
        (property "Description" "Panasonic TQ2-5V signal relay, 2 form C, 5 V coil. Unpowered: 3-2 and 8-9" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))
        (symbol "TQ2-5V_0_1" (rectangle (start -7.62 10.16) (end 7.62 -10.16) (stroke (width 0.254) (type default)) (fill (type background))))
        (symbol "TQ2-5V_1_1"
            ${pin('passive', -10.16, 7.62, 0, 'COIL+', 1)}
            ${pin('passive', -10.16, 2.54, 0, 'NC1', 2)}
            ${pin('passive', -10.16, 0, 0, 'COM1', 3)}
            ${pin('passive', -10.16, -2.54, 0, 'NO1', 4)}
            ${pin('passive', 10.16, 7.62, 180, 'COIL-', 10)}
            ${pin('passive', 10.16, 2.54, 180, 'NC2', 9)}
            ${pin('passive', 10.16, 0, 180, 'COM2', 8)}
            ${pin('passive', 10.16, -2.54, 180, 'NO2', 7)}))`,
    BUCK_MODULE: `(symbol "BUCK_MODULE" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes)
        (property "Reference" "U" (at 0 8.89 0) (effects (font (size 1.27 1.27))))
        (property "Value" "Pololu S9V11F5S6CMA" (at 0 -8.89 0) (effects (font (size 1.27 1.27))))
        (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))
        (property "Datasheet" "https://www.pololu.com/product/2870" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))
        (property "Description" "Pololu S9V11F5S6CMA 5 V 1.5 A step-up/step-down regulator; pins VOUT, GND, VIN, EN, PG on 2.54 mm (check the order on the board)" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))
        (symbol "BUCK_MODULE_0_1" (rectangle (start -7.62 7.62) (end 7.62 -7.62) (stroke (width 0.254) (type default)) (fill (type background))))
        (symbol "BUCK_MODULE_1_1"
            ${pin('passive', -10.16, 0, 0, 'VIN', 3)}
            ${pin('passive', -10.16, -5.08, 0, 'GND', 2)}
            ${pin('passive', 10.16, 0, 180, 'VOUT', 1)}
            ${pin('passive', 10.16, 5.08, 180, 'EN', 4)}
            ${pin('open_collector', 10.16, -5.08, 180, 'PG', 5)}))`,

};
function getSymbol(libId) {
    const [lib, name] = libId.split(':');
    return lib === 'MzPedal' ? parse(ownSymbols[name]) : libSymbol(lib, name);
}

// a symbol's pins: { number: [x, y, rot] }, from units 0 and 1, first body style
function pinsOf(sym) {
    const pins = {};
    for (const sub of findAll(sym, 'symbol')) {
        const m = unq(sub[1]).match(/_(\d+)_(\d+)$/);
        if (!m || !['0', '1'].includes(m[1]) || m[2] === '2') continue;
        for (const p of findAll(sub, 'pin')) {
            const at = find(p, 'at');
            pins[unq(find(p, 'number')[1])] = [+at[1], +at[2], +(at[3] ?? 0)];
        }
    }
    return pins;
}

//============================================================================== placement
const uuid = key => {
    const h = crypto.createHash('sha1').update(project + '/' + key).digest('hex');
    return `${h.slice(0, 8)}-${h.slice(8, 12)}-4${h.slice(13, 16)}-a${h.slice(17, 20)}-${h.slice(20, 32)}`;
};
const g = v => Math.round(v * 100) / 100;
const rotations = { 'Device:R': 90, 'Device:C': 90, 'Device:C_Polarized': 90, 'Device:L': 90 };

// a pin's place on the sheet, and the way it points out of the part, for a part at (x, y)
// turned by rot degrees (anticlockwise on the sheet; symbols are drawn y-up, sheets y-down)
function place([px, py, prot], x, y, rot) {
    const a = rot * Math.PI / 180;
    const rx = px * Math.cos(a) - py * Math.sin(a), ry = px * Math.sin(a) + py * Math.cos(a);
    const d = (prot + rot) * Math.PI / 180;          // from the end of the pin into the part
    return { x: g(x + rx), y: g(y - ry), dx: -Math.round(Math.cos(d)), dy: Math.round(Math.sin(d)) };
}

const fontFx = (extra = '') => `(effects (font (size 1.27 1.27))${extra})`;
const items = [];
const libIds = new Set();
const root = uuid('root');
const CELL_W = 45.72, CELL_H = 20.32, STUB = 2.54, LABEL = 12.7;
// where each section starts on the A2 sheet, and how many parts across
const layout = [[25.4, 50.8, 3], [190.5, 50.8, 3], [190.5, 132.08, 4], [25.4, 152.4, 3], [408.94, 50.8, 3]];
const snap = v => Math.round(v / 2.54) * 2.54;

// the corners of a symbol's boxes, for its size on the sheet
function boxesOf(sym) {
    const pts = [];
    for (const sub of findAll(sym, 'symbol'))
        for (const r of findAll(sub, 'rectangle'))
            for (const k of ['start', 'end']) { const e = find(r, k); pts.push([+e[1], +e[2], 0]); }
    return pts;
}

sections.forEach((sec, si) => {
    const [ox, oy, cols] = layout[si];
    items.push(`(text ${str(sec.title)} (exclude_from_sim no) (at ${ox - 12.7} ${oy - 22.86} 0) (effects (font (size 2.54 2.54) (bold yes)) (justify left bottom)) (uuid "${uuid('title' + si)}"))`);
    items.push(`(text ${str(sec.note.join('\n'))} (exclude_from_sim no) (at ${ox - 12.7} ${oy - 17.78} 0) (effects (font (size 1.524 1.524)) (justify left top)) (uuid "${uuid('note' + si)}"))`);
    let col = 0, rowH = 0, rowTall = 1;
    sec.parts.forEach(([ref, libId, value, fp, nets]) => {
        libIds.add(libId);
        const sym = getSymbol(libId);
        const pins = pinsOf(sym);
        const rot = rotations[libId] ?? 0;
        // its size, placed at 0,0: pins and boxes, and room for labels on pins that point up or down
        const rel = [...Object.values(pins), ...boxesOf(sym)].map(p => place(p, 0, 0, rot));
        const relPins = Object.values(pins).map(p => place(p, 0, 0, rot));
        const up = relPins.some(p => p.dy < 0), down = relPins.some(p => p.dy > 0);
        const minY = Math.min(...rel.map(p => p.y)), maxY = Math.max(...rel.map(p => p.y));
        const maxX = Math.max(...rel.map(p => p.x));
        const tall = Math.ceil((maxY - minY + 7.62 + (up ? LABEL : 0) + (down ? LABEL : 0)) / CELL_H);
        if (col + 1 > cols) { rowH += CELL_H * rowTall; col = 0; rowTall = 1; }
        const x = g(snap(ox + col * CELL_W + 22.86));
        const y = g(snap(oy + rowH + (tall * CELL_H) / 2 - (minY + maxY) / 2 + ((up ? LABEL : 0) - (down ? LABEL : 0)) / 2));
        const placed = Object.fromEntries(Object.entries(pins).map(([n, p]) => [n, place(p, x, y, rot)]));
        const top = y + minY, bottom = y + maxY;
        const side = up || down;     // labels above and below: put its name and value at the side
        const fa = rot;              // fields turn with the part: turn them back to read across
        const fields = [
            ['Reference', ref, side ? g(x + maxX + 2.54) : x, side ? g(y - 1.27) : g(top - 2.54), false, side],
            ['Value', value, side ? g(x + maxX + 2.54) : x, side ? g(y + 1.27) : g(bottom + 2.54), false, side],
            ['Footprint', fp, x, y, true, false],
            ['Datasheet', '~', x, y, true, false],
        ].map(([k, v, fx, fy, hide, left]) =>
            `(property ${str(k)} ${str(v)} (at ${fx} ${fy} ${fa})${hide ? ' (hide yes)' : ''} ${fontFx(left ? ' (justify left)' : '')})`);
        const pinUuids = Object.keys(pins).map(n => `(pin ${str(n)} (uuid "${uuid(ref + '.' + n)}"))`);
        items.push(`(symbol (lib_id ${str(libId)}) (at ${x} ${y} ${rot}) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid "${uuid(ref)}")
            ${fields.join('\n')}
            ${pinUuids.join(' ')}
            (instances (project ${str(project)} (path "/${root}" (reference ${str(ref)}) (unit 1)))))`);
        for (const [n, p] of Object.entries(placed)) {
            if (!(n in nets)) throw new Error(`${ref} pin ${n}: no net given`);
            const net = nets[n];
            if (net === null) { items.push(`(no_connect (at ${p.x} ${p.y}) (uuid "${uuid(ref + '.' + n + '.nc')}"))`); continue; }
            const ex = g(p.x + p.dx * STUB), ey = g(p.y + p.dy * STUB);
            items.push(`(wire (pts (xy ${p.x} ${p.y}) (xy ${ex} ${ey})) (stroke (width 0) (type default)) (uuid "${uuid(ref + '.' + n + '.w')}"))`);
            const angle = p.dx > 0 ? 0 : p.dx < 0 ? 180 : p.dy < 0 ? 90 : 270;
            const just = angle === 0 || angle === 90 ? 'left bottom' : 'right bottom';
            items.push(`(label ${str(net)} (at ${ex} ${ey} ${angle}) ${fontFx(` (justify ${just})`)} (uuid "${uuid(ref + '.' + n + '.l')}"))`);
        }
        for (const n of Object.keys(nets)) if (!(n in pins)) throw new Error(`${ref}: no pin ${n}`);
        rowTall = Math.max(rowTall, tall);
        col++;
    });
});

// power flags, in a row along the bottom left
powerFlags.forEach((net, i) => {
    libIds.add('power:PWR_FLAG');
    const x = 38.1 + i * 25.4, y = 383.54;
    items.push(`(symbol (lib_id "power:PWR_FLAG") (at ${x} ${y} 0) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid "${uuid('flag' + net)}")
        (property "Reference" "#FLG0${i + 1}" (at ${x} ${y - 5} 0) (hide yes) ${fontFx()})
        (property "Value" "PWR_FLAG" (at ${x} ${y - 3.81} 0) ${fontFx()})
        (property "Footprint" "" (at ${x} ${y} 0) (hide yes) ${fontFx()})
        (property "Datasheet" "~" (at ${x} ${y} 0) (hide yes) ${fontFx()})
        (pin "1" (uuid "${uuid('flag' + net + '.1')}"))
        (instances (project ${str(project)} (path "/${root}" (reference "#FLG0${i + 1}") (unit 1)))))`);
    items.push(`(wire (pts (xy ${x} ${y}) (xy ${x} ${y + STUB})) (stroke (width 0) (type default)) (uuid "${uuid('flag' + net + '.w')}"))`);
    items.push(`(label ${str(net)} (at ${x} ${y + STUB} 270) ${fontFx(' (justify right bottom)')} (uuid "${uuid('flag' + net + '.l')}"))`);
});
items.push(`(text "Power flags: tell the electrical check these nets are powered." (exclude_from_sim no) (at 25.4 375.92 0) ${fontFx(' (justify left bottom)')} (uuid "${uuid('flagnote')}"))`);

//============================================================================== write
const libSymbols = [...libIds].sort().map(id => {
    const sym = getSymbol(id);
    sym[1] = str(id);
    return emit(sym, '\t\t');
});
const sch = `(kicad_sch
\t(version 20250610)
\t(generator "eeschema")
\t(generator_version "10.0")
\t(uuid "${root}")
\t(paper "A2")
\t(title_block (title "MzPedal combined board") (date "2026-12-26") (rev "0.1")
\t\t(comment 1 "Power, input buffer, true bypass relay and the panel's connections, on one PCB")
\t\t(comment 2 "Made by docs/pcb/gen-schematic.mjs - change the parts there, not here"))
\t(lib_symbols
${libSymbols.join('\n')}
\t)
${items.map(s => '\t' + s.replace(/\n\s*/g, '\n\t\t')).join('\n')}
\t(sheet_instances (path "/" (page "1")))
\t(embedded_fonts no)
)
`;
fs.mkdirSync(out, { recursive: true });
fs.writeFileSync(path.join(out, `${project}.kicad_sch`), sch);
fs.writeFileSync(path.join(out, 'MzPedal.kicad_sym'), `(kicad_symbol_lib (version 20251024) (generator "gen-schematic")\n${Object.values(ownSymbols).join('\n')}\n)\n`);
fs.writeFileSync(path.join(out, 'sym-lib-table'), `(sym_lib_table\n  (version 7)\n  (lib (name "MzPedal")(type "KiCad")(uri "\${KIPRJMOD}/MzPedal.kicad_sym")(options "")(descr "The MzPedal's own symbols"))\n)\n`);
const pro = path.join(out, `${project}.kicad_pro`);
if (!fs.existsSync(pro)) fs.writeFileSync(pro, JSON.stringify({ meta: { filename: `${project}.kicad_pro`, version: 3 } }, null, 2) + '\n');
console.log(`wrote ${path.relative(process.cwd(), out)}: ${sections.reduce((n, s) => n + s.parts.length, 0)} parts`);
