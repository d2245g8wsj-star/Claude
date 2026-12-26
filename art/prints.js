// Draws the panel's artwork from layout.json into textures/, at 4x the editor's
// units: ink.png (paint filled engraving, a mask), caps.png (legends on the
// keys, a mask) and light.png (everything that glows behind the glass).
const fs = require('fs'), path = require('path'), { chromium } = require('playwright');
const dir = __dirname, L = JSON.parse(fs.readFileSync(path.join(dir, 'layout.json')));
const font = fs.readFileSync(path.join(dir, 'fonts/Archivo.woff2')).toString('base64');

function draw([L, layer, S, live]) {
  const c = document.createElement('canvas'); c.width = L.W * S; c.height = L.H * S;
  const g = c.getContext('2d'); g.scale(S, S); g.fillStyle = '#000'; g.fillRect(0, 0, L.W, L.H);
  const text = (t, x, y, size, o = {}) => {
    g.font = `${o.weight || 600} ${size}px Archivo`; g.fontStretch = o.stretch || 'normal';
    g.letterSpacing = (o.ls || 0) + 'px'; g.textAlign = o.align || 'center'; g.textBaseline = 'middle';
    g.fillStyle = o.color || '#fff'; g.globalAlpha = o.a ?? 1;
    g.fillText(t, x + (g.textAlign === 'center' ? (o.ls || 0) / 2 : 0), y + size * 0.05); g.globalAlpha = 1;
  };
  const line = (x0, y0, x1, y1, w, o = {}) => { g.strokeStyle = o.color || '#fff'; g.globalAlpha = o.a ?? 1; g.lineWidth = w;
    g.beginPath(); g.moveTo(x0, y0); g.lineTo(x1, y1); g.stroke(); g.globalAlpha = 1; };
  const at = (k, r, a) => [k.x + r * Math.sin(a * Math.PI / 180), k.y - r * Math.cos(a * Math.PI / 180)];

  if (layer === 'ink') {
    const cx = 176, cy = 74, s = 1.0;
    g.strokeStyle = '#fff'; g.lineWidth = 1.7; g.beginPath(); g.arc(cx, cy, 21, 0, 7); g.stroke();
    g.lineWidth = 2.1; g.lineCap = 'round'; g.lineJoin = 'round'; g.beginPath();
    for (let i = 0; i <= 60; i++) { const t = i / 60, x = cx - 14.5 + 29 * t, y = cy - 6.4 * Math.sin(t * 2 * Math.PI) * (0.4 + 0.6 * t); i ? g.lineTo(x, y) : g.moveTo(x, y); }
    g.stroke(); g.lineCap = 'butt';
    text('INDIEWAVE', cx, 110, 8.5, { ls: 3.2, stretch: 'expanded' });
    text('Crest', cx, 152, 47, { weight: 500, stretch: 'expanded', ls: -0.8 });
    text('CONVERTER CLIPPER', cx, 187, 8, { ls: 2.6, stretch: 'expanded' });
    text('POWER', cx, 256, 7, { ls: 2 });
    for (const [n, p] of Object.entries(L.pockets)) text(n, p.x + 16, p.y + 18, 11, { align: 'left', ls: 3.4, weight: 700, stretch: 'expanded' });
    for (const k of L.knobs) {
      const big = k.r > 40, r = k.r + (big ? 11 : 9);
      const angles = k.steps ? k.marks.map(m => m[0]) : [...Array(k.ticks).keys()].map(i => -135 + 270 * i / (k.ticks - 1));
      angles.forEach((a, i) => { const major = k.steps || k.marks.some(m => Math.abs(m[0] - a) < 0.6);
        const [x0, y0] = at(k, r, a), [x1, y1] = at(k, r + (major ? 7 : 4), a); line(x0, y0, x1, y1, major ? 1.7 : 1.0); });
      for (const [a, t] of k.marks) {
        const wide = t.length > 3 || k.steps, [x, y] = at(k, r + (big ? 18 : 16) , a);
        if (k.steps) text(t, x + (a < 0 ? 6 : -6), y + (Math.abs(a) > 40 ? 4 : -2), 8, { ls: 0.8, align: a < 0 ? 'right' : 'left' });
        else text(t, x + (wide ? (a < 0 ? 5 : -4) : 0), y + 1, big ? 9.5 : 7.8, { ls: 0.2 });
      }
      text(k.name, k.x, k.y + k.r + (big ? 47 : k.steps ? 16 : 26), big ? 11 : 9, { ls: big ? 2.4 : 1.6, weight: 700 });
    }
    for (const [x0, x1, t] of L.headings) {
      g.font = '600 8.5px Archivo'; g.letterSpacing = '2.2px'; const w = g.measureText(t).width / 2 + 9, m = (x0 + x1) / 2;
      text(t, m, 555, 8.5, { ls: 2.2 }); line(x0 + 1, 555, m - w, 555, 0.9); line(m + w, 555, x1 - 1, 555, 0.9);
      line(x0 + 1.4, 555, x0 + 1.4, 561, 0.9); line(x1 - 1.4, 555, x1 - 1.4, 561, 0.9);
    }
  }
  if (layer === 'caps') for (const k of L.keys) text(k.label, k.x + k.w / 2, k.y + k.h / 2, 11, { ls: 0.8, weight: 800 });

  if (layer === 'light') {
    const warm = '#ffdfae', amber = '#ffa63d', dim = '#d0a873', red = '#ff5a36';
    // The scale between the two pairs of rows, for both.
    for (const [x, d] of L.ticks) {
      const major = [-60, -40, -30, -20, -12, -6, -3, -1, 0].includes(d);
      line(x, 98, x, major ? 105 : 102, major ? 1.5 : 1, { color: major ? warm : dim });
      line(x, 131, x, major ? 124 : 127, major ? 1.5 : 1, { color: major ? warm : dim });
      if (major) text(String(d).replace('-', '−'), x, 114.5, 12, { color: warm, weight: 600 });
    }
    const mid = (a, b) => (a.y + b.y + b.h) / 2, R = Object.fromEntries(L.rows.map(r => [r.id, r]));
    text('IN', 326, mid(R.inL, R.inR), 14, { color: warm, weight: 700, ls: 1 });
    text('OUT', 326, mid(R.outL, R.outR), 19, { color: warm, weight: 700, ls: 1 });
    text('CLIP', 326, R.clip.y + R.clip.h / 2, 14, { color: red, weight: 700, ls: 1 });
    for (const [r, t] of [[R.inL, 'L'], [R.inR, 'R'], [R.outL, 'L'], [R.outR, 'R']]) text(t, 359, r.y + r.h / 2, r.h > 20 ? 12 : 8.5, { color: dim });
    for (const d of [0, 1, 2, 3, 6, 9, 12]) {
      const x = L.x1 - (L.x1 - L.x0) * d / L.clipMax;
      line(x, 230, x, 235, 1.2, { color: dim }); text(d + '', x, 243, 10, { color: dim });
    }
    // The ceiling, on the output rows.
    if (live) { const c0 = L.ceiling; g.fillStyle = '#fff'; g.beginPath(); g.moveTo(c0 - 5, 199.5); g.lineTo(c0 + 5, 199.5); g.lineTo(c0, 194.6); g.fill(); }
    // Figures.
    line(1284, 62, 1284, 246, 0.8, { color: dim, a: 0.6 });
    const fig = (name, v, right, y, size, color, unit) => { text(name, right, y, 9.5, { color: dim, align: 'right', ls: 1.4, weight: 700 });
      if (unit) text(unit, right - 104, y, 8.5, { color: dim, align: 'left', ls: 0.6 });
      if (live) text(v, right, y + size * 0.66 + 3, size, { color, align: 'right', weight: 600, stretch: 'semi-expanded' }); };
    fig('OUT', '−0.3', 1412, 72, 46, warm, 'dBTP'); fig('CLIP', '3.2', 1544, 72, 46, red, 'dB');
    line(1304, 141, 1544, 141, 0.8, { color: dim, a: 0.6 });
    text('LUFS', 1308, 156, 8.5, { color: dim, align: 'left', ls: 1 });
    fig('M', '−8.4', 1376, 156, 25, amber); fig('S', '−8.9', 1460, 156, 25, amber); fig('I', '−9.2', 1544, 156, 25, amber);
    line(1304, 212, 1544, 212, 0.8, { color: dim, a: 0.6 });
    if (live) text('48.0 kHz', 1304, 230, 10, { color: dim, align: 'left', ls: 0.4 }); if (live) text('LATENCY 61', 1544, 230, 10, { color: dim, align: 'right', ls: 0.4 });

    // Waveform and transfer curve.
    const s = L.screen, pad = 14, wx = s.x + pad, wy = s.y + 34, ww = 232, wh = s.h - 34 - pad, my = wy + wh / 2;
    const tx = wx + ww + 18, tw = s.x + s.w - pad - tx;
    text('WAVEFORM', wx, s.y + 18, 9, { color: warm, align: 'left', ls: 1.8, weight: 700 });
    text('TRANSFER', tx, s.y + 18, 9, { color: warm, align: 'left', ls: 1.8, weight: 700 });
    for (let i = 0; i <= 8; i++) line(wx + ww * i / 8, wy, wx + ww * i / 8, wy + wh, 0.6, { color: dim, a: 0.22 });
    for (let i = 0; i <= 4; i++) line(wx, wy + wh * i / 4, wx + ww, wy + wh * i / 4, 0.6, { color: dim, a: 0.22 });
    if (live) {
    let seed = 7; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
    const ceil = wh * 0.36, N = ww * 2;
    for (let i = 0; i < N; i++) {
      const t = i / N, beat = (t * 4.0) % 1, env = 0.34 + 1.0 * Math.exp(-beat * 4.2) + 0.32 * Math.exp(-(((t * 8) + 0.5) % 1) * 7);
      for (const side of [-1, 1]) {
        const h = wh * 0.40 * env * (0.72 + 0.28 * rnd()), body = Math.min(h, ceil), x = wx + i / 2;
        g.globalAlpha = 0.9; g.fillStyle = amber; g.fillRect(x, side > 0 ? my : my - body, 0.52, body);
        if (h > ceil) { const over = Math.min(h - ceil, wh / 2 - ceil - 1); g.fillStyle = red; g.fillRect(x, side > 0 ? my + ceil : my - ceil - over, 0.52, over); }
      }
    }
    g.globalAlpha = 1;
    for (const k of [-1, 1]) line(wx, my + k * ceil, wx + ww, my + k * ceil, 1, { color: warm });
    line(wx, my, wx + ww, my, 0.6, { color: '#000', a: 0.6 });
    }
    const th = tw, ty = wy + (wh - th) / 2;
    for (let i = 0; i <= 4; i++) { line(tx + tw * i / 4, ty, tx + tw * i / 4, ty + th, 0.6, { color: dim, a: 0.3 }); line(tx, ty + th * i / 4, tx + tw, ty + th * i / 4, 0.6, { color: dim, a: 0.3 }); }
    if (!live) { document.body.replaceChildren(c); return c.toDataURL('image/png'); }
    g.setLineDash([2, 3]); line(tx, ty + th, tx + tw, ty, 1, { color: dim }); g.setLineDash([]);
    const f = x => 0.7 * Math.tanh(x / 0.7 + 0.5 * x * x * x), px = u => tx + tw * (u + 1) / 2, py = v => ty + th * (1 - v) / 2;
    g.strokeStyle = amber; g.lineWidth = 2.4; g.lineJoin = 'round'; g.beginPath();
    for (let i = 0; i <= 120; i++) { const u = -1 + i / 60; i ? g.lineTo(px(u), py(f(u))) : g.moveTo(px(u), py(f(u))); } g.stroke();
    for (const u of [-0.82, 0.82]) { g.fillStyle = warm; g.beginPath(); g.arc(px(u), py(f(u)), 3.6, 0, 7); g.fill(); }
  }
  document.body.replaceChildren(c);
  return c.toDataURL('image/png');
}

(async () => {
  fs.mkdirSync(path.join(dir, 'textures'), { recursive: true });
  const b = await chromium.launch(), p = await b.newPage();
  await p.setContent(`<style>@font-face{font-family:Archivo;src:url(data:font/woff2;base64,${font});font-weight:100 900;font-stretch:62% 125%}</style><p style="font-family:Archivo">x`);
  await p.evaluate(() => document.fonts.ready);
  // board.png is the light without anything the editor draws itself.
  for (const layer of ['ink', 'caps', 'light', 'board']) {
    const url = await p.evaluate(draw, [L, layer === 'board' ? 'light' : layer, 4, layer !== 'board']);
    fs.writeFileSync(path.join(dir, 'textures', layer + '.png'), Buffer.from(url.split(',')[1], 'base64'));
  }
  await b.close();
})();
