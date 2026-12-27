// Draws a panel's printed layers at 4x from <name>.json into out/<name>/:
// ink.png (where there is paint), paint.png (its colours), caps.png (legends
// on the keys) and light.png (everything that glows behind the glass).
// node prints.js <name>... draws the preview; with --plates, what the editor
// draws live is left out of light.png.
const fs = require('fs'), path = require('path'), { chromium } = require('playwright');
const dir = __dirname, font = fs.readFileSync(path.join(dir, '../fonts/Archivo.woff2')).toString('base64');

function draw([W, H, S, ops, flat, base, plain]) {
  const c = document.createElement('canvas'); c.width = W * S; c.height = H * S;
  const g = c.getContext('2d'); g.scale(S, S); g.fillStyle = base; g.fillRect(0, 0, W, H);
  g.lineJoin = 'round';
  for (const [kind, a, o = {}] of ops) {
    const colour = flat ? '#fff' : o.color || plain;
    g.fillStyle = g.strokeStyle = colour; g.globalAlpha = o.a ?? 1; g.lineWidth = o.w || 1; g.lineCap = o.cap || 'butt'; g.setLineDash(o.dash || []);
    if (kind === 'text') {
      const [t, x, y, size] = a;
      g.font = `${o.weight || 600} ${size}px Archivo`; g.fontStretch = o.stretch || 'normal'; g.letterSpacing = (o.ls || 0) + 'px';
      g.textAlign = o.align || 'center'; g.textBaseline = 'middle';
      g.fillText(t, x + (g.textAlign === 'center' ? (o.ls || 0) / 2 : 0), y + size * 0.05);
    } else if (kind === 'line') { g.beginPath(); a.forEach(([x, y], i) => i ? g.lineTo(x, y) : g.moveTo(x, y)); g.stroke(); }
    else if (kind === 'area') {
      if (o.to) { const f = g.createLinearGradient(0, o.y0, 0, o.y1); f.addColorStop(0, colour); f.addColorStop(1, o.to); g.fillStyle = f; }
      g.beginPath(); a.forEach(([x, y], i) => i ? g.lineTo(x, y) : g.moveTo(x, y)); g.closePath(); g.fill(); }
    else if (kind === 'dot') { g.beginPath(); g.arc(a[0], a[1], a[2], 0, 7); o.ring ? g.stroke() : g.fill(); }
    else if (kind === 'arc') { g.beginPath(); g.arc(a[0], a[1], a[2], a[3], a[4]); g.stroke(); }
    else if (kind === 'face') {              // a meter's paper, lit from below
      const [x, y, w, h] = a, f = g.createRadialGradient(x + w / 2, y + h * 1.05, h * 0.1, x + w / 2, y + h * 0.75, w * 0.68);
      o.stops.forEach((s, i) => f.addColorStop(i / (o.stops.length - 1), s)); g.fillStyle = f; g.beginPath(); g.roundRect(x, y, w, h, 5); g.fill(); }
  }
  document.body.replaceChildren(c);
  return c.toDataURL('image/png');
}

(async () => {
  const b = await chromium.launch(), p = await b.newPage();
  await p.setContent(`<style>@font-face{font-family:Archivo;src:url(data:font/woff2;base64,${font});font-weight:100 900;font-stretch:62% 125%}</style><p style="font-family:Archivo">x`);
  await p.evaluate(() => document.fonts.ready);
  const plates = process.argv.includes('--plates'), names = process.argv.slice(2).filter(n => n !== '--plates');
  for (const name of names) {
    const out = path.join(dir, 'out', name), L = JSON.parse(fs.readFileSync(path.join(out, 'layout.json')));
    for (const [file, ops, flat, base] of [['ink', L.ink, true, '#000'], ['paint', L.ink, false, L.theme.ink], ['caps', L.caps, true, '#000'], ['light', L.light.filter(o => !(plates && o[2]?.demo)), false, '#000']]) {
      const url = await p.evaluate(draw, [L.W, L.H, 4, ops, flat, base, L.theme.ink]);
      fs.writeFileSync(path.join(out, file + '.png'), Buffer.from(url.split(',')[1], 'base64'));
    }
  }
  await b.close();
})();
