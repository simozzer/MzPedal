// MzPedal - Created by Simon Moscrop. Free software under the GNU AGPL v3; see LICENSE.
//
// The user manual as markdown, for reading on GitHub: from manual.html, as the PDF is printed from it.
//
//     cd docs/manual
//     npm install --no-save turndown turndown-plugin-gfm
//     node to-markdown.js manual.html ../MzPedal-user-manual.md figures
//
// The PDF: print manual.html from Edge or Chrome, without headers and footers, e.g.
//     msedge --headless --no-pdf-header-footer --print-to-pdf=<full path>\\docs\\MzPedal-user-manual.pdf manual.html
//
const fs = require('fs'), path = require('path');
const TurndownService = require('turndown');
const { tables } = require('turndown-plugin-gfm');
const [src, out, figDir] = process.argv.slice(2);
let h = fs.readFileSync(src, 'utf8').replace(/\r\n/g, '\n');

// the body only, without the cover and the contents (GitHub lists the headings itself)
h = h.slice(h.indexOf('<body'), h.lastIndexOf('</body>'));
const coverArt = (h.match(/<div class="art">\s*(<svg[\s\S]*?<\/svg>)/) || [])[1] || '';
const version = (h.match(/software version ([0-9.]+)/) || [])[1];
const contentsAt = h.indexOf('<h2>Contents</h2>');
const contentsSection = h.lastIndexOf('<section', contentsAt);
const contentsEnd = h.indexOf('</section>', contentsAt) + '</section>'.length;
const about = (h.slice(contentsSection, contentsEnd).match(/<div class="note"[\s\S]*?<\/div>\s*<p class="imprint">[\s\S]*?<\/p>/) || [''])[0];
h = h.slice(0, h.indexOf('<div class="cover">'))
    + `<h1>MzPedal user manual</h1><p><em>Guitar multi-effect pedal · software version ${version}</em></p>`
    + coverArt + about + h.slice(contentsEnd);

// the inline drawings, to files beside the screens
fs.mkdirSync(figDir, { recursive: true });
let n = 0;
const names = ['the-pedal', 'effect-chain', 'figure-3'];
h = h.replace(/<svg[\s\S]*?<\/svg>/g, svg => {
    const name = names[n++];
    fs.writeFileSync(path.join(figDir, name + '.svg'), svg.replace(/^<svg /, n === 1 ? '<svg width="360" ' : '<svg width="700" ').replace(/ class="[^"]*"/, '') + '\n');
    return `<img src="manual/figures/${name}.svg" alt="">`;
});
h = h.replace(/src="screens\//g, 'src="manual/screens/');

const td = new TurndownService({ headingStyle: 'atx', bulletListMarker: '-', emDelimiter: '*' });
td.use(tables);
td.remove(['style', 'script']);
const cls = (node, c) => node.nodeType === 1 && (' ' + (node.getAttribute('class') || '') + ' ').includes(' ' + c + ' ');
td.addRule('screenText', { filter: n => n.nodeName === 'SPAN' && cls(n, 'scr'), replacement: c => '`' + c + '`' });
td.addRule('keys', { filter: n => n.nodeName === 'SPAN' && cls(n, 'key'), replacement: c => '**' + c + '**' });
td.addRule('chapterNumber', { filter: n => n.nodeName === 'SPAN' && cls(n, 'num'), replacement: c => c + ' · ' });
td.addRule('where', { filter: n => n.nodeName === 'SPAN' && cls(n, 'where'), replacement: c => '\n\n*' + c.trim() + '*\n\n' });
td.addRule('label', { filter: n => n.nodeName === 'SPAN' && cls(n, 'label'), replacement: c => { const t = c.trim(); return '**' + t + (/[?!.:]$/.test(t) ? '' : ':') + '** '; } });
td.addRule('boxes', {
    filter: n => n.nodeName === 'DIV' && (cls(n, 'tip') || cls(n, 'note')),
    replacement: c => '\n\n' + c.trim().replace(/\n{2,}/g, '\n\n').split('\n').map(l => '> ' + l).join('\n') + '\n\n'
});
td.addRule('what', { filter: n => n.nodeName === 'DIV' && cls(n, 'what'), replacement: c => '\n\n*' + c.trim() + '*\n\n' });
td.addRule('figcaption', { filter: 'figcaption', replacement: c => '\n\n' + c.trim() + '\n\n' });
td.addRule('foot', { filter: n => cls(n, 'foot'), replacement: () => '' });
// a table without a header row: GitHub's tables need one, so an empty one
td.addRule('headless', {
    filter: n => n.nodeName === 'TABLE' && n.getElementsByTagName('th').length === 0,
    replacement: (c, node) => {
        const rows = Array.prototype.slice.call(node.getElementsByTagName('tr')).map(tr => Array.prototype.slice.call(tr.getElementsByTagName('td'))
            .map(td_ => td.turndown(td_.innerHTML).replace(/\n+/g, ' ').replace(/\|/g, '\\|').trim()));
        const w = Math.max(...rows.map(r => r.length));
        const line = r => '| ' + Array.from({ length: w }, (_, i) => r[i] || '').join(' | ') + ' |';
        return '\n\n' + line(Array(w).fill(' ')) + '\n|' + ' --- |'.repeat(w) + '\n' + rows.map(line).join('\n') + '\n\n';
    }
});

let md = td.turndown(h);
md = md.replace(/\n{3,}/g, '\n\n').replace(/[ \t]+\n/g, '\n').trim() + '\n';
md = '<!-- Made from docs/manual/manual.html, as the PDF is: edit that, not this. -->\n\n' + md;
fs.writeFileSync(out, md);
console.log(md.split('\n').length + ' lines, ' + n + ' drawings');
