"""The parts the range's panels are laid out from. A design makes a Panel, adds
to it in the editor's units (y down) and saves out/<name>/layout.json, which
prints.js and scene.py read; emit.py makes the editor's Layout.h from the same.

An `id` is the parameter a control moves; one that starts with "!" is the
editor's own. What only the preview shows (figures, curves, levels) is marked
`demo`: the editor draws that live, so its plates are printed without it."""
import json, math, os

HERE = os.path.dirname(os.path.abspath(__file__))
MINUS = "\u2212"


def signed(v): return "0" if v == 0 else (f"+{v:g}" if v > 0 else f"{MINUS}{-v:g}")


class Panel:
    def __init__(self, name, W, H, theme, screws=None):
        self.places, self.figures, self.rows = {}, [], []
        self.name, self.W, self.H = name, W, H
        self.theme = dict(warm="#ffdfae", amber="#ffa63d", dim="#d0a873", red="#ff5a36", key=[1.0, 0.29, 0.02]) | theme
        self.ink, self.caps, self.light = [], [], []
        self.windows, self.pockets, self.knobs, self.keys, self.toggles, self.lamps, self.segments, self.needles = ([] for _ in range(8))
        self.screws = screws or [(36, 66), (36, H - 66), (W - 36, 66), (W - 36, H - 66)]

    # ---- printing
    def text(self, t, x, y, size, layer="ink", **o): getattr(self, layer).append(["text", [t, x, y, size], o])
    def line(self, points, layer="ink", **o): getattr(self, layer).append(["line", points, o])
    def area(self, points, layer="light", **o): getattr(self, layer).append(["area", points, o])
    def dot(self, x, y, r, layer="ink", **o): getattr(self, layer).append(["dot", [x, y, r], o])

    def logo(self, cx, cy, s=1.0):
        self.dot(cx, cy, 21 * s, ring=True, w=1.7 * s)
        wave = [[cx + s * (-14.5 + 29 * t), cy - s * 6.4 * math.sin(t * 2 * math.pi) * (0.4 + 0.6 * t)] for t in (i / 60 for i in range(61))]
        self.line(wave, w=2.1 * s, cap="round")

    def brand(self, name, sub, cx=176, cy=74, size=42, lamp=True):
        self.logo(cx, cy)
        self.text("INDIEWAVE", cx, cy + 36, 8.5, ls=3.2, stretch="expanded")
        self.text(name, cx, cy + 76, size, weight=500, stretch="expanded", ls=-0.6)
        self.text(sub, cx, cy + 108, 7.6, ls=2.2, stretch="expanded")
        if lamp:
            self.lamps.append(dict(id="!power", x=cx, y=cy + 152, r=7.4, colour=self.theme["key"], on=True, bezel=True))
            self.text("POWER", cx, cy + 170, 7, ls=2)

    # ---- metalwork
    def pocket(self, x0, y0, x1, y1, title=None, r=12, **o):
        self.pockets.append(dict(x=x0, y=y0, w=x1 - x0, h=y1 - y0, r=r))
        if title: self.text(title, x0 + 16, y0 + 18, 11, **(dict(align="left", ls=3.4, weight=700, stretch="expanded") | o))

    def place(self, name, x0, y0, x1, y1): self.places[name] = [x0, y0, x1 - x0, y1 - y0]

    def figure(self, id, t, x, y, size, colour, align="right", **o):
        """Text behind the glass that the editor writes; `t` is the preview's."""
        self.figures.append(dict(id=id, x=x, y=y, size=size, align=align, colour=colour))
        self.text(t, x, y, size, "light", color=colour, align=align, demo=True, **(dict(stretch="semi-expanded") | o))

    def window(self, x0, y0, x1, y1, r=10, depth=0.115): self.windows.append(dict(x=x0, y=y0, w=x1 - x0, h=y1 - y0, r=r, depth=depth))

    def knob(self, x, y, r, f, name="", marks=(), ticks=11, sweep=135, steps=False, dots=None, gap=None, style="main", size=None, tick=True, id=None, also=None):
        """`f` and the marks' places run 0 to 1 along the travel. With `steps` a
        mark stands at each place, its text round the knob."""
        big = r > 38
        angle = lambda u: -sweep + 2 * sweep * u
        at = lambda rr, a: [x + rr * math.sin(math.radians(a)), y - rr * math.cos(math.radians(a))]
        self.knobs.append(dict(x=x, y=y, r=r, angle=angle(f), style=style, sweep=sweep, ids=[i for i in (id, also) if i]))
        r0 = r + (11 if big else 9)
        places = [m[0] for m in marks] if steps else [i / (ticks - 1) for i in range(ticks)]
        if tick:
            for i, u in enumerate(places):
                major = steps or any(abs(m[0] - u) < 0.004 for m in marks)
                if dots: self.dot(*at(r0 + 3, angle(u)), (2.2 + 1.1 * u) if big else 2.1, color=dots)
                else: self.line([at(r0, angle(u)), at(r0 + (6.5 if major else 4), angle(u))], w=1.6 if major else 1.0)
        size = size or (9.5 if big else 7.8)
        for u, t in marks:
            a = angle(u); s, c = math.sin(math.radians(a)), math.cos(math.radians(a))
            wide = 0.29 * size * len(t)
            px, py = at(r0 + (15 if big else 13), a)
            px += math.copysign(wide - 3, s) if len(t) > 6 and abs(s) > .1 else s * max(0, wide - 3) * (abs(s) > .3)
            self.text(t, px, py + (1 if c < 0 else 0), size, ls=0.2)
        if name: self.text(name, x, y + r + (gap if gap is not None else 45 if big else 26), 11 if big else 9, ls=2.2 if big else 1.6, weight=700)

    def key(self, x, y, w, h, label, on=False, colour=None, size=10.5, id=None, choice=-1, rest=-1):
        """With `choice` the key picks that one of a parameter's choices, and
        pressed again goes back to `rest`; without, it is a switch."""
        self.keys.append(dict(x=x, y=y, w=w, h=h, on=on, colour=colour or self.theme["key"], id=id, choice=choice, rest=rest, label=label))
        self.text(label, x + w / 2, y + h / 2, size, "caps", ls=0.7, weight=800)

    def row(self, x, y, w, h, gap, labels, on, heading=None, size=10.5, colour=None, ids=(), choices=None):
        """`ids`: one parameter whose choices these are, or a switch for each."""
        for i, t in enumerate(labels):
            pick = dict(id=ids, choice=choices[i] if choices else i) if isinstance(ids, str) else dict(id=ids[i])
            self.key(x + i * (w + gap), y, w, h, t, i == on if isinstance(on, int) else t in on, colour, size, **pick)
        if heading: self.heading(x, x + len(labels) * (w + gap) - gap, y - 15, heading)

    def heading(self, x0, x1, y, t, **o):
        half, m = len(t) * 4.1 + 9, (x0 + x1) / 2
        self.text(t, m, y, 8.5, ls=2.2, **o)
        for pts in ([[x0 + 1.4, y + 6], [x0 + 1.4, y], [m - half, y]], [[m + half, y], [x1 - 1.4, y], [x1 - 1.4, y + 6]]): self.line(pts, w=0.9)

    def toggle(self, x, y, up, above=None, below=None, id=None):
        self.toggles.append(dict(x=x, y=y, up=up, id=id))
        if above: self.text(above, x, y - 46, 7.8, ls=0.9)
        if below: self.text(below, x, y + 32, 7.8, ls=0.9)

    def lamp(self, x, y, colour, on, r=4.2, id=None): self.lamps.append(dict(id=id, x=x, y=y, r=r, colour=colour, on=on, bezel=False))

    # ---- behind the glass
    def leds(self, x, y, w, h, n, level, colour, vertical=False, hold=None, reverse=False, gap=0.22, id=None):
        """A row of segments, or a column that grows upwards. `colour` is a name
        or a function of the place, 0 to 1."""
        self.rows.append(dict(id=id, x=x, y=y, w=w, h=h, n=n, vertical=vertical, reverse=reverse))
        for i in range(n):
            u = (i + 0.5) / n
            on = u <= level or (hold is not None and i == min(n - 1, int(hold * n)))
            v = 1 - u if (vertical != reverse) else u
            long = h if vertical else w; p = long / n; g = p * gap / 2 + 0.3
            c = colour(u) if callable(colour) else colour
            a = (v * n - 0.5) * p
            self.segments.append(dict(x=x if vertical else x + a + g, y=y + a + g if vertical else y, w=w if vertical else p - 2 * g,
                                      h=p - 2 * g if vertical else h, colour=c, on=bool(on)))

    def vu(self, x, y, w, h, marks, value, title, stops, dark="#1c130c", zone="#b3241a", minor=(), sub=None, span=46, id="gr"):
        """A moving coil meter. The marks are (place 0 to 1, text)."""
        self.light.append(["face", [x, y, w, h], dict(stops=stops)])
        cx, cy, R = x + w / 2, y + h * 1.12, h * 0.86
        ang = lambda u: math.radians(-span + 2 * span * u)
        at = lambda rr, u: [cx + rr * math.sin(ang(u)), cy - rr * math.cos(ang(u))]
        self.light.append(["arc", [cx, cy, R, ang(0) - math.pi / 2, ang(1) - math.pi / 2], dict(color=dark, w=1.6)])
        self.light.append(["arc", [cx, cy, R - 6, ang(0) - math.pi / 2, ang(1) - math.pi / 2], dict(color=dark, w=0.7)])
        for u in minor: self.line([at(R, u), at(R + 7, u)], "light", color=dark, w=1.0)
        for u, t in marks:
            self.line([at(R, u), at(R + 12, u)], "light", color=dark, w=2.0)
            self.text(t, *at(R + 24, u), h * 0.075, "light", color=dark, weight=700)
        self.text(title, cx, y + h * 0.60, h * 0.052, "light", color=dark, weight=700, ls=2.4)
        if sub: self.text(sub, cx, y + h * 0.68, h * 0.045, "light", color=dark, weight=500, ls=1.2)
        self.needles.append(dict(id=id, span=span, marks=[[u, float(t)] for u, t in marks], cx=cx, cy=cy, r0=h * 0.24, r1=R + 8, angle=math.degrees(ang(value)), cover=[cx, y + h, h * 0.25], face=[x, y, w, h]))

    def save(self):
        out = os.path.join(HERE, "out", self.name); os.makedirs(out, exist_ok=True)
        json.dump(self.__dict__, open(os.path.join(out, "layout.json"), "w"))
