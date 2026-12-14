// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// The USB-powered pedal's schematics and its wiring overview. The controls sheet is the 9 V
// design's, unchanged. The part references match the stripboard
// layouts in boards.mjs. A blue name is a net: the same name elsewhere is the same wire.

import { Sheet } from '../../src/sheet.mjs';
export { schematicControls, piSolder, codecSolder } from '../../src/schematics.mjs';

//============================================================================== the main board

export function schematicMain() {
    const s = new Sheet(1020, 740, 'MAIN BOARD (USB power) - 5 V in, true bypass, the input buffer, the Codec Zero\'s output',
        'Part numbers match board-main.svg. A blue name is a net: the same name elsewhere - here, on another sheet, or a board\'s pad - is the same wire.');

    // ---- power
    s.frame(14, 52, 560, 176, 'Power');
    const usb = s.box(30, 76, 130, 90, 'USB-C socket', 'rear, power only', [['right', 'VBUS', 34], ['right', 'GND', 66]], '#fbf3e6');
    s.wire(usb.VBUS, [330, 110]).dot(210, 110).dot(280, 110);
    s.rail(280, 110, '+5V');
    s.wire(usb.GND, [170, 142], [170, 170]).gnd(170, 170);
    s.wire([210, 110], [210, 176]).net(210, 176, 'J2 → the Pi\'s PWR port');
    s.text(213, 190, '(a short micro-USB lead)', { size: 8, fill: '#555' });
    s.res(330, 110, 400, 110, 'R3', '10R');
    s.wire([400, 110], [545, 110]).dot(430, 110).dot(505, 110);
    s.rail(545, 110, '+5VA');
    s.cap(430, 110, 430, 170, 'C1', '220u 16V', true).gnd(430, 170);
    s.cap(505, 110, 505, 170, 'C2', '100n 50V').gnd(505, 170);
    s.note(24, 210, ['A 5 V, 3 A USB-C supply (5.1 V is fine). The socket\'s own 5.1k CC resistors', 'ask a USB-C charger for 5 V: without them, a C-to-C lead gives nothing.'], 8);
    s.note(392, 210, ['R3, C1, C2: keep the Pi\'s noise', 'on the 5 V out of the buffers.'], 8);

    // ---- Vref
    s.frame(584, 52, 220, 176, 'Half-supply reference');
    s.rail(640, 100, '+5VA');
    s.res(640, 100, 640, 150, 'R1', '10k');
    s.wire([640, 150], [720, 150]).dot(640, 150).dot(690, 150);
    s.res(640, 150, 640, 200, 'R2', '10k').gnd(640, 200);
    s.cap(690, 150, 690, 200, 'C4', '47u 25V', true).gnd(690, 200);
    s.net(720, 150, 'VREF (2.5 V)');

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
    const u1 = s.opamp(310, 328, 'U1', 'MCP6021  (7: +5VA, 4: GND)');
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

//============================================================================== the wiring overview

export function wiringOverview() {
    const s = new Sheet(1000, 790, 'WIRING OVERVIEW (USB power) - what goes where, inside the box',
        'Boxes are boards and modules; lines are the wires between them, by the pads they go to. The circuits are on the other sheets.');
    const panel = '#fbf3e6', board = '#eef3fb', pi = '#eef6ee';

    // the panel's audio and power parts
    const left = [['INPUT jack', 'right side', 'J3'], ['OUTPUT jack', 'left side', 'J4'], ['USB-C power socket', 'rear', 'J1'], ['ON LED', 'top', 'J9']];
    const main = s.box(220, 90, 200, 290, 'MAIN BOARD', 'board-main.svg', [
        ['left', 'J3', 20], ['left', 'J4', 80], ['left', 'J1', 140], ['left', 'J9', 200],
        ['right', 'J5', 60], ['right', 'J6', 100], ['right', 'J8', 160], ['bottom', 'J2', 100],
    ], board);
    left.forEach(([name, where, j], i) => {
        const b = s.box(20, 90 + i * 60, 130, 40, name, where, [['right', '~', 20]], panel);
        s.wire(b['~'], main[j]);
    });

    s.wire(main.J2, [320, 410]).net(320, 410, 'J2 → the Pi\'s PWR port,');
    s.text(323, 424, 'by a short micro-USB lead', { size: 8.5, fill: '#1a5fb4', weight: 'bold' });

    const stack = s.box(500, 90, 230, 150, 'Pi Zero 2 W + Codec Zero', 'the Codec Zero plugged on top', [
        ['left', 'AUX IN', 60], ['left', 'AUX OUT', 100], ['top', '~pwr', 60],
        ['bottom', 'header pins, underneath', 115],
    ], pi);
    s.wire(main.J5, stack['AUX IN']).wire(main.J6, stack['AUX OUT']);
    s.wire(stack['~pwr'], [560, 74]).net(560, 74, 'PWR (micro-USB) ← main J2');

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
