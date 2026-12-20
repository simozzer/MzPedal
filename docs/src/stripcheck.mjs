// MzPedal - Created by Simon Moscrop
// Free software under the GNU AGPL v3; see LICENSE.
//
// A checklist for finding solder bridges: every pair of neighbouring copper pieces on a board -
// one strip and the next, and the two sides of every cut - with what a meter should read
// between them. Worked out from the board's data, so it follows the layout.

import { hole } from './stripboard.mjs';

// the pieces of copper: each row, broken at the cuts and the mounting holes
function pieces(board) {
    const cut = new Set([...board.cuts, ...(board.mounts || [])].map(([c, r]) => `${c},${r}`));
    const segs = [];
    for (let r = 1; r <= board.rows; r++) {
        let s = null;
        for (let c = 1; c <= board.cols; c++) {
            if (cut.has(`${c},${r}`)) { s = null; continue; }
            if (!s) segs.push(s = { r, c1: c, c2: c, nets: new Set() });
            s.c2 = c;
        }
    }
    const at = (c, r) => segs.find((s) => s.r === r && c >= s.c1 && c <= s.c2);
    for (const p of board.parts) for (const [c, r, n] of p.pins) at(c, r)?.nets.add(n);
    for (const p of board.pads) at(p.c, p.r)?.nets.add(p.net);
    for (let pass = 0; pass < 3; pass++) for (const [c1, r1, c2, r2] of board.links) {
        const a = at(c1, r1), b = at(c2, r2);
        for (const n of [...a.nets, ...b.nets]) { a.nets.add(n); b.nets.add(n); }
    }
    return segs.map((s) => ({ ...s, net: [...s.nets][0] || null }));
}

// expect: { 'NETA|NETB': 'what the meter shows' }, either order; anything else should be silent
export function stripCheck(board, title, expect, intro) {
    const segs = pieces(board), rows = [], spare = [];
    const say = (a, b) => expect[`${a}|${b}`] || expect[`${b}|${a}`] || 'silent: no beep';
    for (const a of segs) for (const b of segs) {
        let where = null, pa, pb;
        if (b.r === a.r + 1 && b.c1 <= a.c2 && a.c1 <= b.c2) {
            const c = Math.max(a.c1, b.c1);
            [pa, pb] = [hole(c, a.r), hole(c, b.r)];
            where = `rows ${a.r} and ${b.r}`;
        } else if (b.r === a.r && b.c1 === a.c2 + 2) {
            [pa, pb] = [hole(a.c2, a.r), hole(b.c1, b.r)];
            where = `across the cut at ${hole(a.c2 + 1, a.r)}`;
        }
        if (!where) continue;
        if (a.net && b.net) rows.push(`| [ ] | ${where} | ${pa} | ${pb} | ${a.net} / ${b.net} | ${say(a.net, b.net)} |`);
        else if (a.net || b.net) spare.push({ pa, pb, where, c: where.startsWith('rows') ? Math.max(a.c1, b.c1) : a.c2, r: a.r });
    }
    // column by column, top to bottom: the probes walk straight down the board
    spare.sort((x, y) => x.c - y.c || x.r - y.r);
    return [`# ${title}`, '', ...intro, '',
        '| ✓ | Where | Probe | Probe | Nets | Expect |', '|---|---|---|---|---|---|', ...rows, '',
        '## Spare copper', '',
        'These pairs have an unused piece of strip on one side. A bridge there does no harm on its own,',
        'but clean it up: two such bridges can join nets through the spare piece. All should be silent.',
        'They run column by column, top to bottom, so the probes walk straight down the board.', '',
        '| ✓ | Probe | Probe | Where |', '|---|---|---|---|',
        ...spare.map((s) => `| [ ] | ${s.pa} | ${s.pb} | ${s.where} |`), ''].join('\n');
}
