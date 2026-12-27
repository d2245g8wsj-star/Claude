"""The range's panels, one function each. python designs.py [name]..."""
import math, random, sys
from kit import Panel, signed, MINUS

level_colour = lambda u: "red" if u > .93 else "orange" if u > .78 else "amber"
dark_knobs = lambda line, top=(0.050, 0.049, 0.050): dict(skirt=(0.085, 0.083, 0.085), line=line, top=top)


def signal(p, x, y, name, value, size, colour, unit=None):
    """A figure behind the glass, its name above it, to the right of the unit."""
    p.text(name, x, y, 9.5, "light", color=p.theme["dim"], align="right", ls=1.4, weight=700)
    if unit: p.text(unit, x - size * 2.3, y, 8.5, "light", color=p.theme["dim"], align="left", ls=.6)
    p.text(value, x, y + size * .66 + 3, size, "light", color=colour, align="right", stretch="semi-expanded")


def breakwater():
    p = Panel("breakwater", 1640, 780, dict(
        plate=dict(kind="metal", colour=(0.036, 0.058, 0.068), rough=.33), pocket=dict(kind="metal", colour=(0.021, 0.035, 0.041), rough=.45, brush=False),
        edge=(.62, .80, .82), ink="#d9e6e4", inkglow=.10, light=1.35, warm="#d4f3ec", amber="#46d6bd", dim="#6fa79f", red="#ff6a3c", key=[.03, .62, .50],
        cap=(.016, .020, .022), legend=(.62, .74, .72),
        knobs=dict(main=dark_knobs((.62, .82, .84), (.040, .048, .052)))))
    p.brand("Breakwater", "MASTERING LIMITER", size=30)
    T = p.theme
    p.window(290, 44, 1560, 408)
    # The history: what came in, what left, and what was taken off, hanging from the top.
    x0, x1, y0, y1 = 334, 1128, 84, 382; span = 24
    yy = lambda db: y0 + (y1 - y0) * min(span, max(0, -db)) / span
    p.text("BALANCED", x0, 64, 9, "light", color=T["warm"], align="left", ls=1.8, weight=700)
    p.text("GAIN REDUCTION", x1, 64, 9, "light", color=T["red"], align="right", ls=1.8, weight=700)
    for db in (0, 6, 12, 18, 24):
        p.line([[x0, yy(-db)], [x1, yy(-db)]], "light", color=T["dim"], w=.6, a=.35)
        p.text(MINUS * (db > 0) + str(db), x0 - 9, yy(-db), 9, "light", color=T["dim"], align="right")
        p.text(str(db), x1 + 9, yy(-db), 9, "light", color=T["red"], align="left", a=.8)
    rnd = random.Random(4); N = 794; inp, out, red = [], [], []; gr = 0
    for i in range(N):
        t = i / N * 13; b = t % 1; h = (t * 4) % 1
        lvl = -7.5 + 11.5 * math.exp(-b * 7) + 5.0 * math.exp(-h * 6) * (int(t * 4) % 2) + 2.2 * math.sin(t * .9) + rnd.uniform(-1.3, .6)
        want = max(0, 1.5 * (lvl + 1)); gr = want if want > gr else gr + (want - gr) * .06
        inp.append(lvl); red.append(gr); out.append(lvl - gr)
    pts = lambda v: [[x0 + i, yy(d)] for i, d in enumerate(v)]
    p.area([[x0, y1]] + pts(inp) + [[x1, y1]], color="#2c4a4b")
    p.area([[x0, y1]] + pts(out) + [[x1, y1]], color="#35bfa9", to="#0d3f3b", y0=y0, y1=y1)
    p.line(pts(out), "light", color="#7df0dd", w=1.1)
    p.area([[x0, y0]] + [[x0 + i, y0 + (y1 - y0) * g / span] for i, g in enumerate(red)] + [[x1, y0]], color="#d8481f", a=.62)
    p.line([[x0 + i, y0 + (y1 - y0) * g / span] for i, g in enumerate(red)], "light", color="#ff8a5c", w=1.5)
    p.line([[x0, yy(-1)], [x1, yy(-1)]], "light", color="#ffffff", w=1, dash=[5, 4])
    # The meters, segment by segment.
    lim = lambda u: "red" if u > .955 else "aqua"
    p.line([[1168, 62], [1168, 390]], "light", color=T["dim"], w=.8, a=.5)
    for x, v, h, c in ((1186, .93, .97, "ice"), (1203, .90, .97, "ice")): p.leds(x, 84, 14, 276, 46, v, c, True, h)
    p.leds(1236, 84, 18, 276, 46, .30, "coral", True, .36, reverse=True)
    for x, v in ((1273, .88), (1290, .86)): p.leds(x, 84, 14, 276, 46, v, lim, True, .945)
    for x, t in ((1201, "IN"), (1245, "GR"), (1288, "OUT")): p.text(t, x, 376, 9.5, "light", color=T["warm"], weight=700, ls=1)
    p.line([[1322, 62], [1322, 390]], "light", color=T["dim"], w=.8, a=.5)
    signal(p, 1544, 72, "INTEGRATED  LUFS", MINUS + "12.0", 46, T["warm"])
    p.line([[1340, 141], [1544, 141]], "light", color=T["dim"], w=.8, a=.5)
    for i, (n, v, u, c) in enumerate((("SHORT TERM", "12.8", "LUFS", T["amber"]), ("MOMENTARY", "11.0", "LUFS", T["amber"]), ("RANGE", None, "LU", T["amber"]),
                                      ("TRUE PEAK", "1.05", "dBTP", T["warm"]), ("REDUCTION", "6.7", "dB", T["red"]), ("TO TARGET", None, "LU", T["red"]))):
        y = 168 + i * 38
        p.text(n, 1340, y, 9, "light", color=T["dim"], align="left", ls=1.2, weight=700)
        p.text(MINUS + v if v else ("2.1" if n == "RANGE" else "+2.0"), 1510, y, 20, "light", color=c, align="right", stretch="semi-expanded")
        p.text(u, 1544, y + 2, 8.5, "light", color=T["dim"], align="right")
    p.row(80, 444, 94, 32, 4, ["MODERN", "ANALOG"], 0, "ENGINE")
    p.row(290, 444, 155.25, 32, 4, ["CLEAN", "PUNCH", "OPEN", "LOUD", "BALANCED", "GLUE", "SAFE", "SMOOTH"], 4, "STYLE")
    p.pocket(80, 500, 530, 692, "LIMIT"); p.pocket(548, 500, 1092, 692, "SHAPE"); p.pocket(1110, 500, 1560, 692, "TARGET")
    p.knob(205, 590, 46, 21 / 42, "GAIN", [(0, MINUS + "12"), (1, "+30")], 29)
    p.knob(405, 590, 46, 23 / 24, "CEILING", [(0, MINUS + "24"), (1, "0")], 25)
    for x, n, f in ((660, "TRANSIENTS", .675), (820, "LOW PUNCH", .65), (980, "DETAIL", .2)):
        p.knob(x, 588, 34, f, n, [(0, "0" if n == "DETAIL" else MINUS), (.5, "50" if n == "DETAIL" else "0"), (1, "100" if n == "DETAIL" else "+")], 21, gap=36, size=8.6)
    p.knob(1335, 598, 40, 3 / 7, "", [(i / 7, t) for i, t in enumerate(["OFF", "CLUB  " + MINUS + "9", "CD  " + MINUS + "11", "STREAM  " + MINUS + "14", MINUS + "16  APPLE", MINUS + "18  PODCAST", MINUS + "23  EBU", MINUS + "24  ATSC"])], steps=True, sweep=125, size=8.6)
    p.text("LUFS", 1335, 672, 8.5, ls=2)
    p.row(80, 716, 150, 32, 8, ["TRUE PEAK", "GAIN MATCH", "DELTA"], {"TRUE PEAK"}); p.row(1260, 716, 146, 32, 8, ["ADVANCED", "BYPASS"], set())
    return p


def rack_compressor(name, theme, brand, left, meter, right, pockets):
    """Beacon's and Anchor's panel: two knobs, the meter, the mix, four pockets."""
    p = Panel(name, 1640, 640, theme); p.brand(*brand); T = p.theme
    for x, k in zip((338, 482), left): p.knob(x, 160, 46, **k)
    p.window(566, 40, 1086, 318, depth=.24)
    for x, t, v, h in ((582, "IN", .66, .80), (1046, "OUT", .58, .74)):
        p.leds(x, 60, 24, 212, 26, v, lambda u: "red" if u > .9 else T["bars"], True, h)
        p.text(t, x + 12, 290, 10, "light", color=T["warm"], weight=700, ls=1)
    p.vu(624, 60, 404, 238, **meter)
    p.knob(1176, 160, 46, **right)
    p.row(1290, 72, 86, 32, 6, ["STEREO", "DUAL", "M/S"], 0, "MODE")
    p.row(1290, 144, 132, 38, 6, ["IRON"], {"IRON"}, colour=[1.0, .035, .012]); p.row(1428, 144, 132, 38, 6, ["BYPASS"], set())
    p.text("OUTPUT STAGE", 1356, 194, 7.6, ls=1.4)
    p.window(1290, 218, 1560, 318)
    p.text("GAIN REDUCTION", 1306, 238, 9.5, "light", color=T["dim"], align="left", ls=1.4, weight=700); p.text("dB", 1544, 238, 8.5, "light", color=T["dim"], align="right")
    p.text(MINUS + "4.2", 1544, 278, 48, "light", color=T["amber"], align="right", stretch="semi-expanded")
    p.text("MAX " + MINUS + "5.8", 1306, 290, 10, "light", color=T["dim"], align="left", ls=.8)
    pockets(p)
    return p


def pocket_knobs(p, x0, x1, title, knobs, keys, on, w=74):
    p.pocket(x0, 346, x1, 584, title)
    n = len(knobs); step = (x1 - x0) / n
    for i, k in enumerate(knobs): p.knob(x0 + step * (i + .5), 432, 30, gap=34, **k)
    if keys:
        gap = 8; total = len(keys) * w + (len(keys) - 1) * gap
        p.row((x0 + x1 - total) / 2, 530, w, 30, gap, keys, on, size=9.2)


def beacon():
    theme = dict(plate=dict(kind="metal", colour=(.120, .014, .014), rough=.31), pocket=dict(kind="metal", colour=(.072, .009, .009), rough=.44, brush=False), edge=(.95, .70, .46),
                 ink="#f4e3c8", inkglow=.10, light=1.25, bars="amber", key=[1.0, .36, .06], legend=(.86, .76, .60), knobs=dict(main=dark_knobs((.95, .72, .42))))

    def pockets(p):
        pocket_knobs(p, 80, 470, "TIME", [dict(f=.42, name="ATTACK", marks=[(0, ".5"), (1, "100 ms")]), dict(f=.38, name="RELEASE", marks=[(0, ".1"), (1, "3 s")])], ["LIMIT", "FEED FWD", "LINK"], set(), 88)
        pocket_knobs(p, 488, 812, "SATURATION", [dict(f=.3, name="THD", marks=[(0, "0"), (1, "8 %")]), dict(f=.62, name="TUBE", marks=[(0, MINUS + "15"), (1, "+15")])], ["TUBE IN"], {"TUBE IN"}, 88)
        pocket_knobs(p, 830, 1154, "OUTPUT", [dict(f=.55, name="OUTPUT", marks=[(0, MINUS + "15"), (1, "+15")]), dict(f=.2, name="IRON PAD", marks=[(0, "0"), (1, "15")], ticks=16)], ["LINK"], set(), 88)
        pocket_knobs(p, 1172, 1560, "SIDECHAIN", [dict(f=.4, name="HIGH PASS", marks=[(0, "20"), (1, "500 Hz")]), dict(f=.6, name="BELL", marks=[(0, "2"), (1, "20 kHz")])], ["HPF IN", "BELL IN", "LISTEN"], {"HPF IN"}, 88)
    return rack_compressor("beacon", theme, ("Beacon", "VARI-MU COMPRESSOR"),
        [dict(f=.55, name="INPUT", marks=[(0, MINUS + "15"), (.5, "0"), (1, "+15")], ticks=31), dict(f=.5, name="THRESHOLD", marks=[(0, MINUS + "40"), (1, "0")], ticks=21)],
        dict(marks=[(0, "20"), (.22, "10"), (.48, "6"), (.70, "3"), (.86, "1"), (1, "0")], minor=[.09, .16, .30, .39, .56, .63, .78, .93], value=.61, title="GAIN REDUCTION", sub="VARIABLE MU",
             stops=["#fff0c4", "#ffd68a", "#e8a24c", "#a8622a"]),
        dict(f=.8, name="MIX", marks=[(0, "DRY"), (1, "WET")], ticks=21), pockets)


def anchor():
    theme = dict(plate=dict(kind="metal", colour=(.098, .122, .150), rough=.30), pocket=dict(kind="metal", colour=(.058, .073, .090), rough=.44, brush=False), edge=(.82, .88, .94),
                 ink="#eef2f5", inkglow=.10, light=1.2, warm="#eaf4ff", amber="#a9d4ff", dim="#87a3ba", bars="ice", key=[.55, .78, 1.0], legend=(.78, .82, .86),
                 knobs=dict(main=dark_knobs((.84, .90, .96), (.046, .049, .054))))
    times = lambda names: [(i / (len(names) - 1), n) for i, n in enumerate(names)]

    def pockets(p):
        pocket_knobs(p, 80, 470, "TIME", [dict(f=5 / 7, name="ATTACK", marks=times([".1", ".3", "1", "3", "5", "10", "15", "30"]), steps=True), dict(f=1, name="RELEASE", marks=times([".05", ".1", ".3", ".5", ".6", ".9", "1.2", "AUTO"]), steps=True)], ["FEED BACK"], set(), 96)
        pocket_knobs(p, 488, 700, "SATURATION", [dict(f=.3, name="THD", marks=[(0, "0"), (1, "100")])], [], set())
        pocket_knobs(p, 718, 1154, "OUTPUT", [dict(f=.3, name="MAKE UP", marks=[(0, "0"), (1, "20")], ticks=21), dict(f=.2, name="IRON PAD", marks=[(0, "0"), (1, "15")], ticks=16)], ["LINK", "MUTE"], set(), 88)
        pocket_knobs(p, 1172, 1560, "SIDECHAIN", [dict(f=.4, name="FILTER", marks=times(["OFF", "60", "90", "150", "T1", "T2"]), steps=True)], ["LISTEN", "EXT KEY"], set(), 96)
    return rack_compressor("anchor", theme, ("Anchor", "VCA BUS COMPRESSOR"),
        [dict(f=.4, name="THRESHOLD", marks=[(0, MINUS + "20"), (.5, "0"), (1, "+20")], ticks=21), dict(f=.5, name="RATIO", marks=times(["1.5", "2", "4", "10", "INF"]), steps=True, sweep=60)],
        dict(marks=[(0, "20"), (.25, "16"), (.46, "12"), (.66, "8"), (.84, "4"), (1, "0")], minor=[.08, .16, .32, .39, .53, .60, .72, .78, .89, .94], value=.83, title="COMPRESSION", sub="DECIBELS",
             stops=["#ffffff", "#eef4f6", "#c9d8de", "#8199a6"], dark="#10161b"),
        dict(f=.8, name="MIX", marks=[(0, "DRY"), (1, "WET")], ticks=21), pockets)


def lantern():
    p = Panel("lantern", 1640, 800, dict(plate=dict(kind="metal", colour=(.135, .088, .052), rough=.32), pocket=dict(kind="metal", colour=(.080, .052, .031), rough=.45, brush=False),
              edge=(.96, .68, .36), ink="#f3dcb6", inkglow=.10, light=1.3, legend=(.86, .74, .54), knobs=dict(main=dark_knobs((.98, .70, .34)))))
    p.brand("Lantern", "PASSIVE TUBE EQUALISER"); T = p.theme
    p.window(290, 44, 1250, 262)
    x0, x1, y0, y1 = 330, 1176, 62, 236; fx = lambda f: x0 + (x1 - x0) * math.log(f / 20) / math.log(2000); gy = lambda d: (y0 + y1) / 2 - d * (y1 - y0) / 24
    for f, t in ((20, "20"), (50, "50"), (100, "100"), (200, "200"), (500, "500"), (1000, "1k"), (2000, "2k"), (5000, "5k"), (10000, "10k"), (20000, "20k"), (40000, "40k")):
        p.line([[fx(f), y0], [fx(f), y1]], "light", color=T["dim"], w=.6, a=.28); p.text(t, fx(f), 249, 9, "light", color=T["dim"])
    for d in (-12, -6, 0, 6, 12):
        p.line([[x0, gy(d)], [x1, gy(d)]], "light", color=T["dim"], w=.6, a=.6 if d == 0 else .28); p.text(signed(d), x0 - 8, gy(d), 9, "light", color=T["dim"], align="right")
    bands = [(100, 6, "shelf", 1), (620, -3.5, "bell", .9), (2800, 3.0, "bell", 1.1), (10000, 7, "top", 1)]

    def one(f, b):
        F, g, k, q = b; r = math.log2(f / F)
        return g / (1 + math.exp(2.6 * r)) if k == "shelf" else g / (1 + math.exp(-2.6 * r)) if k == "top" else g * math.exp(-(r * q) ** 2)
    fs = [20 * 2000 ** (i / 300) for i in range(301)]; curve = [[fx(f), gy(sum(one(f, b) for b in bands) - 9 * math.exp(-(f / 24) ** 2))] for f in fs]
    p.area([[x0, gy(0)]] + curve + [[x1, gy(0)]], color="#7a3c0c", a=.55)
    p.line(curve, "light", color=T["amber"], w=2.8)
    for i, b in enumerate(bands):
        x, y = fx(b[0]), gy(sum(one(b[0], c) for c in bands)); p.dot(x, y, 5, "light", color=T["warm"]); p.text(["LF", "LMF", "HMF", "HF"][i], x, y + (17 if b[1] > 0 else -15), 9, "light", color=T["warm"], weight=700)
    p.leds(1208, 62, 24, 174, 22, .62, level_colour, True, .8); p.text("OUT", 1220, 249, 9, "light", color=T["warm"], weight=700)
    p.row(1290, 72, 86, 32, 6, ["STEREO", "DUAL", "M/S"], 0, "MODE")
    p.row(1290, 134, 132, 38, 6, ["IRON"], {"IRON"}, colour=[1.0, .035, .012]); p.row(1428, 134, 132, 38, 6, ["BYPASS"], set())
    p.row(1290, 216, 86, 32, 6, ["15 dB", "PROP Q", "MUTE"], {"15 dB", "PROP Q"}, "RANGE")
    freqs = dict(LF="22 33 60 100 150 220 300 410 500 730 860 1k", LMF="90 120 180 290 430 620 1k 1k2 1k9 2k7 3k9 4k8", HMF="260 380 550 970 1k2 1k7 2k8 3k8 5k5 7k8 9k 11k", HF="600 800 1k2 1k8 2k8 4k1 6k 8k2 10k 13k 18k 28k")
    where = dict(LF=3, LMF=5, HMF=6, HF=8); gain = dict(LF=.7, LMF=.38, HMF=.6, HF=.73)
    for i, (n, t) in enumerate(freqs.items()):
        x = 80 + i * 373.4; p.pocket(x, 290, x + 360, 540, dict(LF="LOW", LMF="LOW MID", HMF="HIGH MID", HF="HIGH")[n])
        p.knob(x + 100, 396, 42, gain[n], "GAIN", [(0, MINUS), (.5, "0"), (1, "+")], 31, gap=34)
        p.knob(x + 262, 368, 30, where[n] / 11, "FREQ", [(j / 11, s) for j, s in enumerate(t.split())], steps=True, sweep=140, size=7.8, gap=32)
        p.knob(x + 262, 476, 21, .3, "Q", [(0, "WIDE"), (1, "NARROW")], 9, gap=27, size=7)
        p.row(x + 16, 494, 54, 30, 5, ["IN", "SHELF", "LISTEN"], {"IN", "SHELF"} if n in ("LF", "HF") else {"IN"}, size=8.6)
    p.pocket(80, 558, 620, 742, "FILTERS"); p.pocket(638, 558, 878, 742, "SATURATION"); p.pocket(896, 558, 1560, 742, "OUTPUT STAGE")
    for x, n, m, on in ((210, "HIGH PASS", ("12", "300 Hz"), {"IN"}), (470, "LOW PASS", ("8", "50 kHz"), set())):
        p.knob(x - 32, 640, 30, .3 if on else .6, n, [(0, m[0]), (1, m[1])], gap=36); p.key(x + 46, 608, 58, 28, "IN", bool(on), size=9); p.key(x + 46, 644, 58, 28, "24 dB", size=9)
    p.knob(758, 640, 30, .25, "THD", [(0, "0"), (1, "100 %")], gap=36)
    p.knob(1096, 640, 30, .5, "OUTPUT", [(0, MINUS + "15"), (.5, "0"), (1, "+15")], 21, gap=36); p.key(1208, 626, 76, 28, "LINK", size=9.2); p.knob(1396, 640, 30, .2, "IRON PAD", [(0, "0"), (1, "15")], 16, gap=36)
    return p


def strip(name, theme, brand):
    """The two compact equalisers: one row, folded out only for dual and M/S."""
    p = Panel(name, 1640, 340, theme, [(36, 60), (36, 280), (1604, 60), (1604, 280)]); p.brand(*brand, cy=70)
    p.row(1290, 226, 86, 28, 6, ["STEREO", "DUAL", "M/S"], 0, size=9.2)
    return p


def swell():
    p = strip("swell", dict(plate=dict(kind="metal", colour=(.022, .055, .112), rough=.31), pocket=dict(kind="metal", colour=(.012, .032, .068), rough=.44, brush=False), edge=(.74, .84, .96),
              ink="#e8f0fa", inkglow=.10, light=1.3, warm="#e6f2ff", amber="#8cc6ff", dim="#7f9fc4", key=[.10, .42, 1.0], legend=(.74, .80, .88), screw=(.10, .10, .11),
              knobs=dict(main=dict(skirt=(.25, .26, .28), line=(.85, .88, .92), top=(.40, .42, .45), dark=True))), ("Swell", "HARMONIC EQUALISER"))
    T = p.theme
    p.knob(346, 150, 30, .6, "INPUT", [(0, MINUS + "20"), (1, "+20")], gap=34)
    for x, n, c, rgb, g, f, d, lo, hi in ((410, "LOW", "coral", [1, .085, .035], .82, .22, .62, "20", "420 Hz"), (666, "MID", "amber", [1, .30, .022], .35, .3, .2, "200", "6k2 Hz"), (922, "HIGH", "aqua", [.02, .62, .50], .9, .5, .74, "5", "25 kHz")):
        p.pocket(x, 40, x + 244, 288, n); p.window(x + 86, 54, x + 230, 78, r=4, depth=.07)
        p.text("DRIVE", x + 94, 66, 7.4, "light", color=T["dim"], align="left", ls=1, weight=700); p.leds(x + 130, 61, 93, 10, 12, d, c)
        p.knob(x + 80, 158, 42, g, "LEVEL", [(0, MINUS + "10"), (.5, "0"), (1, "+10")], 21, gap=42); p.knob(x + 181, 148, 26, f, "FREQ", [(0, lo), (1, hi)], gap=30, size=7.4)
        p.key(x + 151, 246, 60, 28, "IN", True, rgb, 9.2)
    p.knob(1226, 150, 30, .5, "OUTPUT", [(0, MINUS + "20"), (1, "+20")], gap=34)
    p.window(1290, 40, 1560, 196)
    for y, t, v, h in ((62, "L", .72, .88), (90, "R", .64, .82)): p.leds(1324, y, 220, 20, 34, v, lambda u: "red" if u > .92 else "orange" if u > .8 else "blue", hold=h); p.text(t, 1308, y + 10, 11, "light", color=T["warm"], weight=700)
    for u, t in ((0, MINUS + "48"), (.33, MINUS + "24"), (.6, MINUS + "12"), (.8, MINUS + "6"), (1, "0")): p.text(t, 1324 + 220 * u - (5 if u == 1 else 0) + (6 if u == 0 else 0), 124, 9, "light", color=T["dim"])
    p.line([[1308, 140], [1544, 140]], "light", color=T["dim"], w=.8, a=.5); p.text("PEAK", 1308, 168, 9.5, "light", color=T["dim"], align="left", ls=1.4, weight=700); p.text(MINUS + "3.1", 1544, 168, 27, "light", color=T["warm"], align="right", stretch="semi-expanded")
    p.row(1290, 262, 132, 28, 6, ["EQ IN", "BYPASS"], {"EQ IN"}, size=9.2)
    return p


def hinge():
    p = strip("hinge", dict(plate=dict(kind="paint", colour=(.84, .71, .49), rough=.42, coat=.15, grain=.10), pocket=dict(kind="paint", colour=(.73, .60, .39), rough=.55, grain=.12), edge=(.93, .66, .34),
              ink="#241c14", light=.74, key=[1.0, .29, .02], screw=(.55, .40, .22), knobs=dict(main=dark_knobs((.96, .70, .36)))), ("Hinge", "BAXANDALL EQUALISER"))
    cuts = lambda t: [(i / 7, s) for i, s in enumerate(t.split())]
    for x, n, order in ((282, "LOW", 1), (656, "HIGH", 0)):
        p.pocket(x, 40, x + 362, 288, n); small = ((58, 172) if order else (183, 306)); big = 296 if order else 66
        cut, shelf = ("OUT 12 18 24 30 36 43 54", "74 84 98 116 131 166 230 361") if order else ("OUT 70k 28k 18k 12k6 11k1 9k 7k5", "18k 7k1 4k8 3k4 2k5 2k1 1k8 1k6")
        a, b = (("CUT Hz", cut, 0), ("SHELF Hz", shelf, 2 / 7)) if order else (("SHELF Hz", shelf, 2 / 7), ("CUT Hz", cut, 0))
        for dx, (t, m, f) in zip(small, (a, b)): p.knob(x + dx, 168, 24, f, t, cuts(m), steps=True, size=7.4, gap=44, sweep=125)
        p.knob(x + big, 164, 41, .68 if order else .6, "LEVEL dB", [(0, MINUS + "5"), (.5, "0"), (1, "+5")], 21, gap=50)
    p.pocket(1030, 40, 1276, 288, "DYNAMIC"); p.window(1182, 54, 1264, 78, r=4, depth=.07); p.leds(1190, 61, 66, 10, 10, .45, "amber")
    for x, t, f, m in ((1071, "THRESHOLD", .5, (MINUS + "48", "0")), (1153, "LOW dB", .4, (MINUS + "5", "+5")), (1235, "HIGH dB", .62, (MINUS + "5", "+5"))): p.knob(x, 168, 20, f, t, [(0, m[0]), (1, m[1])], gap=44, size=7.4)
    p.knob(1340, 118, 28, .5, "OUTPUT", [(0, MINUS), (.5, "0"), (1, "+")], 21, gap=32)
    p.window(1404, 40, 1560, 200); T = p.theme
    for y, t, v, h in ((60, "L", .70, .86), (84, "R", .62, .8)): p.leds(1434, y, 112, 17, 18, v, level_colour, hold=h); p.text(t, 1420, y + 8.5, 10, "light", color=T["warm"], weight=700)
    for u, t in ((.1, MINUS + "24"), (.55, MINUS + "12"), (.95, "0")): p.text(t, 1434 + 112 * u, 113, 9, "light", color=T["dim"])
    p.line([[1418, 128], [1546, 128]], "light", color=T["dim"], w=.8, a=.5); p.text("PEAK", 1418, 146, 9, "light", color=T["dim"], align="left", ls=1.2, weight=700); p.text(MINUS + "3.4", 1546, 172, 30, "light", color=T["warm"], align="right", stretch="semi-expanded")
    p.row(1290, 262, 132, 28, 6, ["ENGAGE", "BYPASS"], {"ENGAGE"}, size=9.2)
    return p


def lacquer():
    p = Panel("lacquer", 1640, 540, dict(plate=dict(kind="paint", colour=(.0045, .0042, .0045), rough=.16, coat=1.0, shine=.30), pocket=dict(kind="paint", colour=(.004, .004, .004), rough=.4), edge=(.98, .74, .38),
              ink="#e6c48c", inkglow=.16, light=.95, key=[1.0, .36, .06], legend=(.86, .72, .48), screw=(.70, .50, .24), knobs=dict(main=dict(skirt=(.30, .20, .085), line=(1.0, .78, .42), top=(.040, .038, .038)))),
              [(36, 66), (36, 474), (1604, 66), (1604, 474)])
    p.brand("Lacquer", "INDUCTOR EQUALISER"); T = p.theme
    bands = [("BASS", 346, [("BOOST", "47 70 100 160 200 340", .4, .45, "#ff5a3c"), ("CUT", "27 50 80 140 220 480", .2, .2, "#c8452f")]),
             ("MID", 658, [("BOOST", "310 470 680 820 1k 1k8 2k5 3k 4k 6k3 8k2", .4, .3, "#ffb03a"), ("CUT", "OUT 260 470 820 1k 1k3 2k1 3k 4k5 6k3 9k3", .3, .25, "#59c98a")]),
             ("TREBLE", 970, [("BOOST", "2k5 4k2 8k 10L 10H 13k9 18k 18S 15S 10S 6S", .7, .5, "#5a9cff"), ("CUT", "4k 6k 10k 12k 18k 24k", .6, .1, "#3fc7c9")])]
    for n, x, cols in bands:
        p.heading(x - 62, x + (218 if n != "TREBLE" else 322), 56, n)
        for i, (t, fr, f, a, c) in enumerate(cols):
            cx = x + (i * 156 if n != "TREBLE" else i * 260); fr = fr.split()
            p.knob(cx, 148, 29, round(f * (len(fr) - 1)) / (len(fr) - 1), "", [(j / (len(fr) - 1), s) for j, s in enumerate(fr)], steps=True, size=8, dots=c)
            p.knob(cx, 312, 45, a, t, [(0, "0"), (.5, "10"), (1, "20")], 21, dots=c, gap=48)
        if n != "TREBLE": p.line([[x + 234, 84], [x + 234, 410]], w=.8, a=.7)
    p.knob(1100, 232, 21, .5, "Q", [(0, "WIDE"), (1, "SHARP")], 11, dots="#5a9cff", gap=28, size=7.2)
    p.line([[1310, 84], [1310, 410]], w=.8, a=.7)
    for x, y, up, t in ((1376, 128, True, "SHIFT"), (1488, 128, True, "BUFFER"), (1376, 246, True, "IRON"), (1488, 246, True, "EQ IN")): p.toggle(x, y, up and t != "SHIFT", t); 
    p.knob(1432, 352, 30, .5, "OUTPUT", [(0, MINUS + "12"), (.5, "0"), (1, "+12")], 25, gap=36)
    p.row(284, 456, 96, 32, 6, ["STEREO", "DUAL", "M/S"], 0, "MODE"); p.row(658, 456, 96, 32, 6, ["BLACK", "WHITE"], 0, "FINISH"); p.row(1220, 456, 110, 32, 6, ["LINK", "BYPASS"], {"LINK"})
    return p


def tide():
    p = Panel("tide", 1640, 440, dict(plate=dict(kind="metal", colour=(.60, .62, .64), rough=.30), pocket=dict(kind="metal", colour=(.47, .49, .51), rough=.45, brush=False), edge=(.96, .97, .98),
              ink="#101417", light=.92, key=[.03, .62, .50], legend=(.80, .86, .85), knobs=dict(main=dark_knobs((.90, .95, .97), (.044, .046, .050)))), [(36, 66), (36, 374), (1604, 66), (1604, 374)])
    p.brand("Tide", "MASTERING EQUALISER")
    gains = [(i / 10, s) for i, s in enumerate(["4", "3", "2", "1", ".5", "0", ".5", "1", "2", "3", "4"])]
    for x, title, fs, gs in ((290, "LEFT  /  MID", (2, 3, 2, 1), (6, 4, 7, 5)), (992, "RIGHT  /  SIDE", (1, 2, 3, 2), (4, 5, 8, 6))):
        p.pocket(x, 40, x + 568, 398, title)
        for i, (n, t) in enumerate((("LOW", "28 48 72 132 195 255"), ("MID", "400 630 870 1k3 2k4 4k8"), ("HIGH", "4k 7k2 12k 16k 20k 25k"), ("LEVEL", "20 25 30 35 40 45"))):
            cx = x + 74 + i * 140
            p.knob(cx, 126, 24, fs[i] / 5, "", [(j / 5, s) for j, s in enumerate(t.split())], steps=True, sweep=100, size=8)
            p.text("HPF Hz" if n == "LEVEL" else "Hz", cx, 164, 7.6, ls=1)
            p.knob(cx, 300, 38, gs[i] / 10, n, gains, steps=True, size=8.4, gap=40)
            p.text(MINUS, cx - 40, 300 + 78, 11); p.text("+", cx + 40, 300 + 78, 11)
        for cx, up, a in ((x + 74, True, "SHELF"), (x + 354, x > 900, "SHELF"), (x + 470, True, "IN"), (x + 520, False, "x5")): p.key(cx - (27 if a == "SHELF" else 22), 194, 54 if a == "SHELF" else 44, 25, a, up, size=8.6)
    for y, t, on in ((56, "EQ IN", True), (98, "M/S", False), (140, "LINK", False), (256, "CUE L/M", False), (298, "CUE R/S", False), (354, "BYPASS", False)): p.key(882, y, 86, 32, t, on, size=9.4)
    p.text("CUE", 925, 240, 8.5, ls=2.2)
    return p


ALL = dict(breakwater=breakwater, beacon=beacon, swell=swell, hinge=hinge, lacquer=lacquer, tide=tide, anchor=anchor, lantern=lantern)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: ALL[n]().save()
