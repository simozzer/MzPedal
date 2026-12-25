// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// The pedal's schematics and its wiring overview. The part references match the stripboard
// layouts in boards.mjs. A blue name is a net: the same name elsewhere is the same wire.

import { Sheet } from './sheet.mjs';

//============================================================================== the main board

export function schematicMain() {
    const s = new Sheet(1020, 740, 'MAIN BOARD - power, true bypass, the input buffer, the Codec Zero\'s output',
        'Part numbers match board-main.svg. A blue name is a net: the same name elsewhere - here, on another sheet, or a board\'s pad - is the same wire.');

    // ---- power
    s.frame(14, 52, 560, 176, 'Power');
    const dc = s.jack(130, 110, '9V DC IN');
    s.text(64, 136, '(centre −)', { size: 8, fill: '#555' });
    s.wire(dc.tip, [180, 110]);
    s.wire(dc.sleeve, [170, 124], [170, 170]).gnd(170, 170);
    s.diode(180, 110, 240, 110, 'D1', '1N5817');
    s.wire([240, 110], [470, 110]).dot(270, 110).dot(310, 110).dot(380, 110);
    s.rail(470, 110, '+9V');
    s.cap(270, 110, 270, 170, 'C1', '100u 25V', true, true).gnd(270, 170);
    s.cap(310, 110, 310, 170, 'C2', '100n 50V').gnd(310, 170);
    const buck = s.box(370, 128, 120, 70, '9V→5V buck', 'Pololu D24V22F5', [['left', 'VIN', 22], ['left', 'GND', 50], ['right', '5V', 22]]);
    s.wire([380, 110], [380, 120], [355, 120], [355, 150], buck.VIN);
    s.wire(buck.GND, [355, 178], [355, 186]).gnd(355, 186);
    s.wire(buck['5V'], [530, 150]).rail(530, 150, '+5V');
    s.note(498, 168, ['to the Pi\'s', 'PWR port', '(micro-USB)'], 8);
    s.note(24, 204, ['Centre negative, as every pedal: use a plastic-bodied', 'DC jack, or its +9 V sleeve touches the metal box.'], 8);

    // ---- Vref
    s.frame(584, 52, 220, 176, 'Half-supply reference');
    s.rail(640, 100, '+9V');
    s.res(640, 100, 640, 150, 'R1', '10k');
    s.wire([640, 150], [720, 150]).dot(640, 150).dot(690, 150);
    s.res(640, 150, 640, 200, 'R2', '10k').gnd(640, 200);
    s.cap(690, 150, 690, 200, 'C4', '47u 25V', true).gnd(690, 200);
    s.net(720, 150, 'VREF (4.5 V)');

    // ---- bypass, buffer, Codec Zero
    s.frame(14, 240, 992, 252, 'True bypass, the input buffer, and the Codec Zero');
    const inp = s.jack(80, 330, 'INPUT');
    s.wire(inp.sleeve, [120, 344], [120, 356]).gnd(120, 356);
    const ka = s.spdt(140, 330, 'K1a');
    s.wire(inp.tip, ka.com);
    const kb = s.spdt(880, 330, 'K1b', true);
    const out = s.jack(950, 330, 'OUTPUT', true);
    s.wire(out.tip, kb.com);
    s.wire(out.sleeve, [930, 344], [930, 356]).gnd(930, 356);
    s.wire(ka.nc, [174, 280], [846, 280], kb.nc);
    s.text(510, 274, 'bypass: the relay at rest - the guitar straight from INPUT to OUTPUT', { size: 8.5, anchor: 'middle', fill: '#555', italic: true });

    // FX: through the buffer
    s.wire(ka.no, [210, 341]).dot(210, 341);
    s.res(210, 341, 210, 410, 'R4', '2M2', true).gnd(210, 410);
    s.cap(210, 341, 270, 341, 'C6', '100n film 63V');
    s.wire([270, 341], [310, 341]).dot(290, 341);
    s.res(290, 341, 290, 405, 'R5', '2M2', true);
    s.wire([290, 405], [290, 415]).net(290, 418, 'VREF');
    const u1 = s.opamp(310, 328, 'U1', 'TL071  (7: +9V, 4: GND)');
    s.wire(u1.out, [380, 328]).dot(380, 328);
    s.wire([380, 328], [380, 300], [300, 300], [300, 315], u1.minus);
    s.cap(380, 328, 430, 328, 'C7', '10u 25V', true);
    s.res(430, 328, 490, 328, 'R8', '1k');
    s.wire([490, 328], [550, 328]);
    const cz = s.box(550, 290, 160, 110, 'Codec Zero', 'on the Pi\'s header',
        [['left', 'AUX IN L+R', 38], ['left', '~gl', 80], ['right', 'AUX OUT L', 38], ['right', '~gr', 80]], '#eef6ee');
    s.text(556, 373, 'GND', { size: 8 }).text(704, 373, 'GND', { size: 8, anchor: 'end' });
    s.wire(cz['~gl'], [535, 370], [535, 380]).gnd(535, 380);
    s.wire(cz['~gr'], [725, 370], [725, 380]).gnd(725, 380);
    s.cap(710, 328, 760, 328, 'C8', '10u 25V', true);
    s.res(760, 328, 820, 328, 'R10', '470R');
    s.wire([820, 328], [840, 328], [840, 341], kb.no).dot(830, 328);
    s.res(830, 328, 830, 400, 'R11', '100k', true).gnd(830, 400);
    s.note(560, 420, ['The buffer: about 1 MΩ in, unity gain - guitar or bass, passive or active.',
                      'The Codec Zero\'s own AUX IN gain (alsamixer) sets the level from there.'], 8);

    // ---- the relay driver
    s.frame(14, 502, 992, 224, 'The relay, driven by the Pi');
    s.rail(100, 545, '+5V');
    s.wire([100, 545], [100, 565]);
    s.add('<rect x="90" y="565" width="20" height="40" fill="#fff" stroke="#000" stroke-width="1.2"/>');
    s.text(116, 574, '1 (+)', { size: 7.5 }).text(116, 588, 'K1 coil', { size: 8.5, weight: 'bold' }).text(116, 602, '10 (−)', { size: 7.5 });
    s.wire([100, 605], [100, 625]);
    s.wire([50, 555], [160, 555]).dot(100, 555);
    s.cap(50, 555, 50, 625, 'C3', '47u 25V', true).gnd(50, 625);
    s.diode(160, 625, 160, 555, 'D2', '1N4148');
    s.wire([100, 625], [320, 625]).dot(100, 625).dot(160, 625).dot(260, 625);
    s.rail(260, 545, '+5V');
    s.res(260, 545, 260, 585, 'R19', '1k');
    s.diode(260, 585, 260, 625, 'ON', 'LED', true);
    const q1 = s.npn(312, 649, 'Q1', '2N3904');
    s.gnd(q1.e[0], q1.e[1]);
    s.res(210, 649, 290, 649, 'R18', '1k');
    s.wire([70, 649], [210, 649]).dot(190, 649);
    s.net(70, 640, 'RLY ← hub (Pi BCM 25)');
    s.res(190, 649, 190, 700, 'R20', '10k', true).gnd(190, 700);
    s.note(420, 540, ['The Pi switches the effect in by driving BCM 25 high: Q1 energises K1,',
        'which moves both contacts from NC to NO - the guitar through the buffer,',
        'the Codec Zero and back out - and the ON LED lights.',
        '',
        'BCM 25 rests low while the Pi boots, and R20 holds it low besides, so the',
        'pedal is bypassed until the program is running, and if it ever stops.',
        '',
        'The ON LED is lit by the relay\'s own current, so it always shows what the',
        'relay is really doing. D2 takes the coil\'s kick when it lets go.'], 8.5);
    return s.done();
}

//============================================================================== controls

export function schematicControls() {
    const s = new Sheet(1020, 820, 'CONTROLS - the control hub, the knobs, the screen, the footswitches',
        'The Codec Zero uses GPIO 2, 3 (I2C, shared), 18-21 (audio), 23, 24 and 27. Everything here uses other pins. Part numbers match board-hub.svg.');

    // the Pi's pins, as wires from the underside of its header to the hub
    const pins = [['1  3V3', 100], ['3  SDA (BCM 2)', 120], ['5  SCL (BCM 3)', 140], ['6  GND', 160],
        ['11  BCM 17', 200], ['22  BCM 25', 220], ['29  BCM 5', 240], ['31  BCM 6', 260],
        ['32  BCM 12', 280], ['36  BCM 16', 300], ['37  BCM 26', 320]];
    const pi = s.box(30, 60, 180, 300, 'Raspberry Pi Zero 2 W', 'pin number  (BCM)', pins.map(([n, y]) => ['right', n, y - 60]), '#f2f7ee');
    s.note(36, 376, ['Each wire from the pin\'s underside goes', 'to the hub\'s pad of the same number', '(P1, P3 ... P37), and on from there.'], 8);
    const stubs = [['11  BCM 17', 'ENC SW'], ['22  BCM 25', 'RLY → main J8'],
        ['29  BCM 5', 'ENC A'], ['31  BCM 6', 'ENC B'], ['32  BCM 12', 'DELAY LED'], ['36  BCM 16', 'DELAY SW'], ['37  BCM 26', 'ON']];
    for (const [pin, name] of stubs) { const [x, y] = pi[pin]; s.wire([x, y], [240, y]).net(240, y, name); }

    // I2C: the knob board and the screen
    const adc = s.box(380, 70, 160, 260, 'ADS7830 knob board', 'Adafruit 5836 - 0x48', [
        ['left', 'VIN', 30], ['left', 'SDA', 50], ['left', 'SCL', 70], ['left', 'GND', 90],
        ['right', 'A0', 100], ['right', 'A1', 120], ['right', 'A2', 140], ['right', 'A3', 160],
        ['right', 'A4', 180], ['right', 'A5', 200], ['right', 'A6', 220], ['right', 'A7', 240],
    ], '#eef3fb');
    s.wire(pi['1  3V3'], adc.VIN).wire(pi['3  SDA (BCM 2)'], adc.SDA).wire(pi['5  SCL (BCM 3)'], adc.SCL).wire(pi['6  GND'], adc.GND);
    s.text(300, 94, 'through the hub\'s Q pads,', { size: 7.5, fill: '#555', anchor: 'middle' });
    s.text(300, 112, 'and a STEMMA QT cable', { size: 7.5, fill: '#555', anchor: 'middle' });
    s.note(392, 196, ['STEMMA QT sockets on', 'both sides: plug-in', 'cables, no soldering.', '', 'The program must', 'leave its internal', 'reference off: REF', 'is VIN, so the knobs', 'use all their travel.'], 7.5);
    ['RATE', 'DECAY', 'MOD', 'LEVEL', 'TIME', 'REPEATS', 'DELAY', 'REVERB'].forEach((k, i) => {
        const y = 170 + i * 20;
        s.wire([540, y], [580, y]);
        s.text(586, y + 3, `${k} - pot ${i + 1}'s wiper`, { size: 8 });
    });
    const oled = s.box(380, 350, 160, 50, '0.96" OLED', 'Adafruit 326 - SSD1306, 0x3C', [['top', '~qt', 80]], '#eef3fb');
    s.dashed([460, 330], oled['~qt']);
    s.text(466, 344, 'STEMMA QT cable', { size: 7.5, fill: '#555' });

    // one pot, in full
    s.frame(730, 60, 270, 200, 'Each of the 8 knobs');
    s.rail(800, 110, 'VIN (3.3 V)');
    const pot = s.pot(800, 110, 190, 'B10K', 'linear');
    s.wire(pot.wiper, [870, 150]).net(870, 150, 'to its A pin');
    s.gnd(800, 190);
    s.note(742, 226, ['Swap the outer two wires if a knob runs', 'backwards. Daisy-chain VIN and GND', 'from pot to pot.'], 8);

    // the panel
    s.frame(14, 600, 540, 210, 'The panel: encoder, footswitches, DELAY LED');
    const enc = s.box(40, 640, 130, 110, 'Encoder (EC11)', 'with push switch',
        [['right', 'A', 44], ['right', 'B', 62], ['right', 'SW', 80], ['right', 'C', 98], ['left', 'SW\'', 98]], '#fbf3e6');
    s.wire(enc.A, [220, 684]).net(220, 684, 'ENC A');
    s.wire(enc.B, [220, 702]).net(220, 702, 'ENC B');
    s.wire(enc.SW, [220, 720]).net(220, 720, 'ENC SW');
    s.wire(enc.C, [190, 738], [190, 748]).gnd(190, 748);
    s.text(196, 735, '(the middle pin of A, C, B)', { size: 7, fill: '#555' });
    s.wire(enc["SW'"], [30, 738], [30, 760]).gnd(30, 760);
    s.net(320, 650, 'DELAY SW', 'end');
    s.sw(320, 650, 380, 650, 'DELAY', 'footswitch');
    s.wire([380, 650], [395, 650], [395, 660]).gnd(395, 660);
    s.net(320, 700, 'ON', 'end');
    s.sw(320, 700, 380, 700, 'ON', 'footswitch');
    s.wire([380, 700], [395, 700], [395, 710]).gnd(395, 710);
    s.net(320, 760, 'DELAY LED', 'end');
    s.res(320, 760, 380, 760, 'R34', '470R');
    s.diode(380, 760, 440, 760, 'DELAY LED', '', true);
    s.wire([440, 760], [460, 760], [460, 770]).gnd(460, 770);
    s.note(440, 640, ['Footswitches: soft-touch', 'momentary, each between', 'its pin and GND. The Pi\'s', 'pull-ups hold them high;', 'the program debounces.'], 8);
    return s.done();
}

//============================================================================== the wiring overview

export function wiringOverview() {
    const s = new Sheet(1000, 790, 'WIRING OVERVIEW - what goes where, inside the box',
        'Boxes are boards and modules; lines are the wires between them, by the pads they go to. The circuits are on the other sheets.');
    const panel = '#fbf3e6', board = '#eef3fb', pi = '#eef6ee';

    // the panel's audio and power parts
    const left = [['INPUT jack', 'right side', 'J3'], ['OUTPUT jack', 'left side', 'J4'], ['9V DC jack', 'rear; plastic body', 'J1'], ['ON LED', 'top', 'J9']];
    const main = s.box(220, 90, 200, 290, 'MAIN BOARD', 'board-main.svg', [
        ['left', 'J3', 20], ['left', 'J4', 80], ['left', 'J1', 140], ['left', 'J9', 200],
        ['right', 'J5', 60], ['right', 'J6', 100], ['right', 'J8', 160], ['bottom', 'J2', 100],
    ], board);
    left.forEach(([name, where, j], i) => {
        const b = s.box(20, 90 + i * 60, 130, 40, name, where, [['right', '~', 20]], panel);
        s.wire(b['~'], main[j]);
    });

    const buck = s.box(220, 420, 200, 40, '9V→5V buck', '', [['top', '~', 100]], board);
    s.wire(main.J2, buck['~']);
    s.text(320, 476, 'its 5V out → the Pi\'s PWR port, by a short micro-USB lead', { size: 8, anchor: 'middle', fill: '#1a5fb4' });

    const stack = s.box(500, 90, 230, 150, 'Pi Zero 2 W + Codec Zero', 'the Codec Zero plugged on top', [
        ['left', 'AUX IN', 60], ['left', 'AUX OUT', 100], ['top', '~pwr', 60],
        ['bottom', 'header pins, underneath', 115],
    ], pi);
    s.wire(main.J5, stack['AUX IN']).wire(main.J6, stack['AUX OUT']);
    s.wire(stack['~pwr'], [560, 74]).net(560, 74, 'PWR (micro-USB) ← 5V');

    const hub = s.box(500, 300, 230, 230, 'CONTROL HUB', 'board-hub.svg', [
        ['top', '~pi', 115], ['left', 'RLY', 30], ['right', 'I2C', 30], ['right', 'encoder', 70], ['right', 'DELAY', 115],
        ['right', 'ON', 160], ['right', 'DELAY LED', 205],
    ], board);
    s.wire(stack['header pins, underneath'], hub['~pi']);
    s.text(622, 272, 'short wires, Pi pin to P pad', { size: 8, fill: '#555' });
    s.wire(main.J8, [460, 250], [460, 330], hub.RLY);


    const adc = s.box(790, 90, 190, 70, 'ADS7830 knob board', '8 pots on A0-A7', [['left', 'QT', 35], ['bottom', '~qt', 95]], board);
    const oled = s.box(790, 190, 190, 50, '0.96" OLED', 'top, behind its window', [['top', '~qt', 95]], board);
    s.wire(hub.I2C, [760, 330], [760, 125], adc.QT);
    s.wire(adc['~qt'], oled['~qt']);
    s.text(755, 290, 'STEMMA QT cables', { size: 8, fill: '#555', anchor: 'end' });
    [['encoder + push', 'top', 'encoder'], ['DELAY footswitch', '', 'DELAY'], ['ON footswitch', '', 'ON'], ['DELAY LED', 'top', 'DELAY LED']]
        .forEach(([name, where, pin], i) => {
            const y = hub[pin][1];
            const b = s.box(790, y - 17, 190, 34, name, where, [['left', '~', 17]], panel);
            s.wire(hub[pin], b['~']);
        });

    s.note(20, 420, ['Grounds: keep every wire', 'short, and join the jacks\'', 'sleeves to the main board', 'only.'], 8.5);
    s.note(700, 600, ['The Codec Zero needs nothing but the Pi\'s', 'header: its power and its audio clocks come', 'from the Pi. Its own button, LEDs, speaker', 'terminals and microphones are not used.'], 8.5);
    return s.done();
}

//============================================================================== what is soldered to the Pi

export function piSolder() {
    const s = new Sheet(1020, 600, 'THE PI ZERO 2 W - what gets soldered to it, and what only plugs in',
        'The Pi seen from underneath. Solder only to the orange pins: one short wire each, to the joint the header already has. Nothing else on the Pi is soldered.');

    // the board, 65 x 30 mm at 10 units a millimetre, turned over: ports along the top edge
    const bx = 40, by = 90, bw = 650, bh = 300;
    s.add(`<rect x="${bx}" y="${by}" width="${bw}" height="${bh}" rx="30" fill="#e9f3e4" stroke="#345" stroke-width="1.4"/>`);
    for (const [x, y] of [[bx + 35, by + 35], [bx + bw - 35, by + 35], [bx + 35, by + bh - 35], [bx + bw - 35, by + bh - 35]])
        s.add(`<circle cx="${x}" cy="${y}" r="13" fill="#fff" stroke="#345"/>`);
    s.text(bx + bw / 2, by + 150, 'UNDERSIDE  (the Codec Zero is on the other side, plugged onto the header)', { size: 9, anchor: 'middle', fill: '#456', italic: true });

    // the plugs: none of them soldered
    const port = (x, w, name, what) => {
        s.add(`<rect x="${x}" y="${by - 6}" width="${w}" height="34" rx="3" fill="#d6dbe0" stroke="#345"/>`);
        s.text(x + w / 2, by + 14, name, { size: 8, weight: 'bold', anchor: 'middle' });
        s.text(x + w / 2, by - 12, what, { size: 7.5, anchor: 'middle', fill: '#1a5fb4' });
    };
    port(bx + 84, 80, 'mini-HDMI', 'not used');
    port(bx + 374, 60, 'USB', 'not used');
    port(bx + 500, 60, 'PWR IN', '5 V micro-USB lead: plugs in');
    s.add(`<rect x="${bx - 8}" y="${by + 105}" width="40" height="90" rx="3" fill="#d6dbe0" stroke="#345"/>`);
    s.text(bx + 12, by + 210, 'microSD', { size: 8, weight: 'bold', anchor: 'middle' });

    // the header: 2 x 20 at 2.54 mm, pin 1 at the microSD end; the even pins on the board's edge
    const solder = { 1: '3.3 V', 3: 'SDA', 5: 'SCL', 6: 'GND', 11: 'ENC SW', 22: 'RELAY',
                     29: 'ENC A', 31: 'ENC B', 32: 'DELAY LED', 36: 'DELAY SW', 37: 'ON' };
    const codec = new Set([12, 13, 16, 18, 27, 28, 35, 38, 40]);
    const x0 = bx + 92, pitch = 25.4, yOdd = by + bh - 62, yEven = by + bh - 32;
    s.add(`<rect x="${x0 - 16}" y="${yOdd - 16}" width="${19 * pitch + 32}" height="${yEven - yOdd + 32}" rx="3" fill="#1d1d1d" opacity="0.12"/>`);
    for (let n = 1; n <= 40; n++) {
        const x = x0 + Math.floor((n - 1) / 2) * pitch, y = n % 2 ? yOdd : yEven;
        const fill = solder[n] ? '#e66100' : codec.has(n) ? '#b8b8b8' : '#fff';
        if (n === 1) s.add(`<rect x="${x - 10}" y="${y - 10}" width="20" height="20" fill="${fill}" stroke="#000" stroke-width="1.2"/>`);
        else s.add(`<circle cx="${x}" cy="${y}" r="10" fill="${fill}" stroke="#000" stroke-width="1.2"/>`);
        s.text(x, y + 3, n, { size: 8, anchor: 'middle', weight: solder[n] ? 'bold' : 'normal', fill: solder[n] ? '#fff' : '#000' });
    }
    s.text(x0 - 22, yOdd + 3, 'odd', { size: 7.5, anchor: 'end', fill: '#456' });
    s.text(x0 - 22, yEven + 3, 'even', { size: 7.5, anchor: 'end', fill: '#456' });
    s.text(bx + bw / 2, by + bh + 18, 'the board\'s edge', { size: 8, anchor: 'middle', fill: '#456' });
    s.note(bx, by + bh + 42, ['Pin 1 is the square pad, at the microSD end: find it before soldering, and count from there.',
        'Odd pins are the row in from the edge; even pins the row on the edge.'], 8.5);

    // the key
    const key = [['#e66100', 'solder a wire here - 11 pins'], ['#b8b8b8', 'the Codec Zero\'s - leave alone'], ['#fff', 'not used']];
    key.forEach(([fill, text], i) => {
        s.add(`<circle cx="${bx + 10}" cy="${by + bh + 92 + i * 18}" r="7" fill="${fill}" stroke="#000"/>`);
        s.text(bx + 24, by + bh + 95 + i * 18, text, { size: 8.5 });
    });

    // the wires, pin by pin
    const tx = 730;
    s.text(tx, 78, 'THE 11 WIRES', { size: 10, weight: 'bold' });
    s.text(tx, 94, 'Pi pin  →  hub pad   what', { size: 8.5, fill: '#456', weight: 'bold' });
    Object.entries(solder).forEach(([pin, what], i) => {
        const y = 112 + i * 16;
        s.text(tx, y, `pin ${pin}`, { size: 8.5, weight: 'bold', fill: '#e66100' });
        s.text(tx + 52, y, `→  P${pin}`, { size: 8.5 });
        s.text(tx + 110, y, what, { size: 8.5 });
    });
    s.note(tx, 340, ['Each wire: short, 26-28 AWG, tinned,',
        'held to the joint and heated for a',
        'second, with a touch of solder if needed.',
        'Take the Codec Zero off to solder.',
        '',
        'Plugs in, not soldered:',
        '- the Codec Zero, onto the header',
        '- 5 V, by micro-USB into PWR IN',
        '- the microSD card',
        '',
        'Pins 3 and 5 are shared with the Codec',
        'Zero: soldering to them is fine.'], 8.5);
    return s.done();
}

//============================================================================== the Codec Zero's audio wires
//
// Its AUX IN (P1) and AUX OUT (P2): four holes each, at its short ends, to the main board's
// J5 and J6. Drawn from the top, as it sits on the Pi, at 9 units a millimetre.
//
export function codecSolder() {
    const s = new Sheet(1000, 770, 'THE CODEC ZERO - its audio wires to the main board',
        'Seen from the top, as it sits on the Pi. Four wires, soldered from the top into P1 (AUX IN) and P2 (AUX OUT). Nothing else on it is wired.');
    const S = 9, bx = 70, by = 95, bw = 31 * S, bh = 65 * S;
    const X = (mm) => bx + mm * S, Y = (mm) => by + mm * S;
    const box = (x1, y1, x2, y2, fill, label, sub) => {
        s.add(`<rect x="${X(x1)}" y="${Y(y1)}" width="${(x2 - x1) * S}" height="${(y2 - y1) * S}" rx="3" fill="${fill}" stroke="#345" stroke-width="0.8"/>`);
        if (label) s.text(X((x1 + x2) / 2), Y((y1 + y2) / 2) + 1, label, { size: 7.5, anchor: 'middle', weight: 'bold' });
        if (sub) s.text(X((x1 + x2) / 2), Y((y1 + y2) / 2) + 11, sub, { size: 7, anchor: 'middle', fill: '#666' });
    };

    // the board and what is on it
    s.add(`<rect x="${bx}" y="${by}" width="${bw}" height="${bh}" rx="27" fill="#e4efe6" stroke="#345" stroke-width="1.4"/>`);
    for (const [x, y] of [[3.5, 3.5], [27.5, 3.5], [3.5, 61.5], [27.5, 61.5]])
        s.add(`<circle cx="${X(x)}" cy="${Y(y)}" r="12" fill="#fff" stroke="#345"/>`);
    s.add(`<rect x="${X(23)}" y="${Y(7)}" width="${7 * S}" height="${50 * S}" rx="3" fill="#cfd5da" stroke="#345"/>`);
    s.text(X(26.5), Y(6), '1', { size: 8, anchor: 'middle', weight: 'bold' });
    s.add(`<text x="${X(26.5)}" y="${Y(32)}" font-size="8" text-anchor="middle" transform="rotate(90 ${X(26.5)} ${Y(32)})" fill="#345">40-pin header: plugs onto the Pi</text>`);
    box(-3.3, 12.6, 11.2, 21.8, '#d6dbe0', 'mic socket', 'not used');
    box(2.5, 8, 5, 10.5, '#d6dbe0');
    s.text(X(6), Y(10), 'MIC', { size: 7 });
    box(1.2, 37.5, 7.3, 45.8, '#d6dbe0', 'SW1', 'not used');
    box(0.3, 48.3, 9.1, 60.6, '#cfe3cf', 'SPKR OUT', 'not used');

    // P1 and P2: hole 1 the square pad, at the header's side; 1 and 3 the signals, 2 and 4 ground
    const xs = [18.62, 16.08, 13.54, 11.0], role = { sig: '#e66100', gnd: '#333', none: '#fff' };
    const row = (ymm, roles, name, what, labelAbove) => {
        const y = Y(ymm);
        s.add(`<rect x="${X(9.6)}" y="${y - 14}" width="${10.4 * S}" height="28" rx="2" fill="none" stroke="#345" stroke-width="0.7"/>`);
        xs.forEach((xm, i) => {
            const x = X(xm), fill = role[roles[i]];
            if (i === 0) s.add(`<rect x="${x - 8}" y="${y - 8}" width="16" height="16" fill="${fill}" stroke="#000" stroke-width="1.2"/>`);
            else s.add(`<circle cx="${x}" cy="${y}" r="8" fill="${fill}" stroke="#000" stroke-width="1.2"/>`);
            s.text(x, y + 3, i + 1, { size: 8, anchor: 'middle', weight: 'bold', fill: roles[i] === 'none' ? '#000' : '#fff' });
        });
        s.text(X(9.2), y + (labelAbove ? -4 : 4), name, { size: 9, anchor: 'end', weight: 'bold' });
        s.text(X(9.2), y + (labelAbove ? 8 : 16), what, { size: 7.5, anchor: 'end', fill: '#456' });
    };
    row(2.2, ['sig', 'gnd', 'sig', 'none'], 'P1', 'AUX IN', false);
    row(62.8, ['sig', 'gnd', 'none', 'none'], 'P2', 'AUX OUT', true);

    // the link: P1's left and right joined, over the top of the board
    const l1 = X(xs[0]), l3 = X(xs[2]), ly = Y(2.2);
    s.add(`<path d="M${l1} ${ly + 8}Q${(l1 + l3) / 2} ${ly + 42} ${l3} ${ly + 8}" fill="none" stroke="#8a6d10" stroke-width="2"/>`);
    s.text((l1 + l3) / 2, ly + 40, 'bare wire link, 1 to 3', { size: 7.5, anchor: 'middle', fill: '#8a6d10', weight: 'bold' });

    // the main board's end of them
    const mx = 660, mw = 300;
    s.add(`<rect x="${mx}" y="250" width="${mw}" height="215" rx="6" fill="#f3f6fa" stroke="#345" stroke-width="1.2"/>`);
    s.text(mx + mw / 2, 272, 'MAIN BOARD', { size: 11, weight: 'bold', anchor: 'middle' });
    const pads = [[290, 'J5g', 'AD22', 'AUX IN ground', 'gnd'], [320, 'J5', 'AF10', 'AUX IN: into the Codec Zero', 'sig'],
                  [400, 'J6', 'AF12', 'AUX OUT: back to the relay', 'sig'], [430, 'J6g', 'AE22', 'AUX OUT ground', 'gnd']];
    for (const [y, tag, hole, what, r] of pads) {
        s.add(`<circle cx="${mx}" cy="${y}" r="5" fill="#fff" stroke="#1a5fb4" stroke-width="1.4"/>`);
        s.text(mx + 12, y + 3, tag, { size: 9, weight: 'bold', fill: '#1a5fb4' });
        s.text(mx + 50, y + 3, hole, { size: 9, weight: 'bold' });
        s.text(mx + 95, y + 3, what, { size: 8, fill: '#456' });
    }
    s.text(mx + mw / 2, 455, 'holes as on board-main.svg', { size: 7.5, anchor: 'middle', fill: '#666', italic: true });

    // the four wires: each signal beside its ground, never crossing
    const wire = (pts, r) => s.add(`<path d="${s.path(pts)}" fill="none" stroke="${role[r]}" stroke-width="${r === 'sig' ? 2 : 1.6}"/>`);
    const top1 = Y(2.2), bot1 = Y(62.8);
    wire([[X(xs[0]), top1 - 8], [X(xs[0]), by - 18], [610, by - 18], [610, 320], [mx - 5, 320]], 'sig');
    wire([[X(xs[1]), top1 - 8], [X(xs[1]), by - 30], [625, by - 30], [625, 290], [mx - 5, 290]], 'gnd');
    wire([[X(xs[0]), bot1 + 8], [X(xs[0]), by + bh + 18], [610, by + bh + 18], [610, 400], [mx - 5, 400]], 'sig');
    wire([[X(xs[1]), bot1 + 8], [X(xs[1]), by + bh + 30], [625, by + bh + 30], [625, 430], [mx - 5, 430]], 'gnd');
    s.text(500, by - 36, 'twist each signal with its ground', { size: 8, fill: '#456', italic: true });
    s.text(500, by + bh + 46, 'twist each signal with its ground', { size: 8, fill: '#456', italic: true });

    // the key and the notes
    const kx = mx, ky = 510;
    [['sig', 'signal - L and R in, L out'], ['gnd', 'ground'], ['none', 'left empty']].forEach(([r, text], i) => {
        s.add(`<circle cx="${kx + 8}" cy="${ky + i * 18}" r="7" fill="${role[r]}" stroke="#000"/>`);
        s.text(kx + 22, ky + 3 + i * 18, text, { size: 8.5 });
    });
    s.note(kx, ky + 66, [
        'Check before soldering: Codec Zero on the Pi, nothing',
        'powered, the meter on continuity. Holes 2 and 4 of each',
        'beep to the Pi\'s micro-USB shell; 1 and 3 do not.',
        '',
        'Solder from the top, and trim underneath: nothing may',
        'touch the Pi below. Hole 1 is the square pad, at the',
        'header\'s side of the row.',
        '',
        'The program sends the same sound to left and right:',
        'P2 hole 1 (left) is all the OUTPUT needs.'], 8.5);
    return s.done();
}
