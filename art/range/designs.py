"""
The range's panels, one function each. python designs.py [name]...
A name that ends in 2 is the unit that folds out below the first: the second
channel's controls, or Breakwater's advanced ones.
"""
import math, random, sys
from kit import Panel, signed, MINUS

level_colour = lambda u: "red" if u > .93 else "orange" if u > .78 else "amber"
dark_knobs = lambda line, top=(0.050, 0.049, 0.050): dict(skirt=(0.085, 0.083, 0.085), line=line, top=top)


def figures_scale(p, x, y, h, marks, size=7.5, align="center"):
    """Levels beside a column; the marks are (place 0 to 1, text)."""
    for u, t in marks: p.text(t, x, y + h * (1 - u), size, "light", color=p.theme["dim"], align=align)


def second(name, theme, H, screws=None):
    """The unit below: which channel it is glows on its two keys."""
    return Panel(name + "2", 1640, H, theme, screws or [(36, 50), (36, H - 50), (1604, 50), (1604, H - 50)])


def which(p, x, y, w, h, gap, size=10.5, down=False):
    for i, (t, k) in enumerate((("RIGHT", 1), ("SIDE", 2))):
        p.key(x + (0 if down else i * (w + gap)), y + (i * (h + gap) if down else 0), w, h, t, i == 1, size=size, id="!which", choice=k)


def breakwater_theme():
    return dict(
        plate=dict(kind="metal", colour=(0.036, 0.058, 0.068), rough=.33), pocket=dict(kind="metal", colour=(0.021, 0.035, 0.041), rough=.45, brush=False),
        edge=(.62, .80, .82), ink="#d9e6e4", inkglow=.10, light=1.35, warm="#d4f3ec", amber="#46d6bd", dim="#6fa79f", red="#ff6a3c", key=[.03, .62, .50],
        cap=(.016, .020, .022), legend=(.62, .74, .72),
        knobs=dict(main=dark_knobs((.62, .82, .84), (.040, .048, .052))))


def breakwater():
    p = Panel("breakwater", 1640, 780, breakwater_theme())
    p.brand("Breakwater", "MASTERING LIMITER", size=30)
    T = p.theme
    p.window(290, 44, 1560, 408)
    # The history: what came in, what left, and what was taken off, hanging from the top.
    x0, x1, y0, y1 = 334, 1128, 84, 382; span = 24
    yy = lambda db: y0 + (y1 - y0) * min(span, max(0, -db)) / span
    p.place("scope", x0, y0, x1, y1)
    p.figure("caption", "BALANCED", x0, 64, 9, T["warm"], "left", ls=.6)
    p.figure("reduction now", "GR " + MINUS + "5.2 dB   MAX " + MINUS + "6.7", x1, 64, 9, T["red"], ls=.6)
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
    p.area([[x0, y1]] + pts(inp) + [[x1, y1]], color="#2c4a4b", demo=True)
    p.area([[x0, y1]] + pts(out) + [[x1, y1]], color="#35bfa9", to="#0d3f3b", y0=y0, y1=y1, demo=True)
    p.line(pts(out), "light", color="#7df0dd", w=1.1, demo=True)
    p.area([[x0, y0]] + [[x0 + i, y0 + (y1 - y0) * g / span] for i, g in enumerate(red)] + [[x1, y0]], color="#d8481f", a=.62, demo=True)
    p.line([[x0 + i, y0 + (y1 - y0) * g / span] for i, g in enumerate(red)], "light", color="#ff8a5c", w=1.5, demo=True)
    p.line([[x0, yy(-1)], [x1, yy(-1)]], "light", color="#ffffff", w=1, dash=[5, 4], demo=True)
    # The meters, segment by segment.
    lim = lambda u: "red" if u > .955 else "aqua"
    p.line([[1168, 62], [1168, 390]], "light", color=T["dim"], w=.8, a=.5)
    for x, v, h, c, n in ((1182, .93, .97, "ice", "inL"), (1198, .90, .97, "ice", "inR")): p.leds(x, 84, 13, 276, 46, v, c, True, h, id=n)
    figures_scale(p, 1224, 84, 276, [(1 + d / 48, f"{-d}") for d in (0, -6, -12, -18, -24, -36, -48)])
    p.leds(1237, 84, 18, 276, 46, .30, "coral", True, .36, reverse=True, id="reduction")
    for x, v, n in ((1275, .88, "outL"), (1291, .86, "outR")): p.leds(x, 84, 13, 276, 46, v, lim, True, .945, id=n)
    for x, t in ((1196, "IN"), (1246, "GR"), (1289, "OUT")): p.text(t, x, 376, 9.5, "light", color=T["warm"], weight=700, ls=1)
    p.line([[1322, 62], [1322, 390]], "light", color=T["dim"], w=.8, a=.5)
    for x, t, n, c in ((1196, MINUS + "0.4", "in max", T["warm"]), (1246, "6.7", "reduction max", T["red"]), (1289, MINUS + "1.0", "out max", T["warm"])): p.figure(n, t, x, 68, 11, c, "center")
    p.place("loudness", 1330, 50, 1552, 400)
    p.text("INTEGRATED", 1340, 68, 9.5, "light", color=T["dim"], align="left", ls=1.4, weight=700); p.text("LUFS", 1544, 68, 8.5, "light", color=T["dim"], align="right", ls=.6)
    p.figure("INTEGRATED", MINUS + "12.0", 1544, 102, 44, T["warm"])
    p.line([[1340, 139], [1544, 139]], "light", color=T["dim"], w=.8, a=.5)
    for i, (n, v, u, c) in enumerate((("SHORT TERM", MINUS + "12.8", "LUFS", "amber"), ("MOMENTARY", MINUS + "11.0", "LUFS", "amber"), ("RANGE", "2.1", "LU", "amber"), ("TRUE PEAK", MINUS + "1.05", "dBTP", "warm"),
                                      ("REDUCTION", MINUS + "6.7", "dB", "red"), ("TO TARGET", "+2.0", "LU", "red"), ("VU", "+1.2", "VU", "warm"), ("MATCH", MINUS + "3.0", "dB", "warm"))):
        y = 160 + i * 29.4
        p.text(n, 1340, y, 9, "light", color=T["dim"], align="left", ls=1.2, weight=700)
        p.figure(n, v, 1510, y, 18, T[c])
        p.text(u, 1544, y + 2, 8.5, "light", color=T["dim"], align="right")
    p.row(80, 444, 94, 32, 4, ["MODERN", "ANALOG"], 0, "ENGINE", ids="engine")
    p.row(290, 444, 155.25, 32, 4, ["CLEAN", "PUNCH", "OPEN", "LOUD", "BALANCED", "GLUE", "SAFE", "SMOOTH"], 4, "STYLE", ids="style")
    p.pocket(80, 500, 530, 692, "LIMIT"); p.pocket(548, 500, 1092, 692, "SHAPE"); p.pocket(1110, 500, 1560, 692, "TARGET")
    p.knob(205, 590, 46, 21 / 42, "GAIN", [(0, MINUS + "12"), (1, "+30")], 29, id="gain")
    p.knob(405, 590, 46, 23 / 24, "CEILING", [(0, MINUS + "24"), (1, "0")], 25, id="ceiling")
    for x, n, f in ((660, "TRANSIENTS", .675), (820, "LOW PUNCH", .65), (980, "DETAIL", .2)):
        p.knob(x, 588, 34, f, n, [(0, "0" if n == "DETAIL" else MINUS), (.5, "50" if n == "DETAIL" else "0"), (1, "100" if n == "DETAIL" else "+")], 21, gap=36, size=8.6, id=n.lower().replace(" ", "_"))
    p.knob(1335, 598, 40, 3 / 7, "", [(i / 7, t) for i, t in enumerate(["OFF", "CLUB  " + MINUS + "9", "CD  " + MINUS + "11", "STREAM  " + MINUS + "14", MINUS + "16  APPLE", MINUS + "18  PODCAST", MINUS + "23  EBU", MINUS + "24  ATSC"])], steps=True, sweep=125, size=8.6, id="target")
    p.text("LUFS", 1335, 672, 8.5, ls=2)
    p.row(80, 716, 150, 32, 8, ["TRUE PEAK", "GAIN MATCH", "DELTA"], {"TRUE PEAK"}, ids=["true_peak", "match", "delta"]); p.row(1260, 716, 146, 32, 8, ["ADVANCED", "BYPASS"], set(), ids=["!open", "bypass"])
    return p


def breakwater2():
    """The advanced settings: the limiter's timing, tone, compressor, output."""
    p = Panel("breakwater2", 1640, 432, breakwater_theme()); T = p.theme
    p.pocket(80, 24, 1010, 208, "LIMITER"); p.pocket(1028, 24, 1560, 208, "TONE"); p.pocket(80, 224, 1010, 408, "COMPRESSOR"); p.pocket(1028, 224, 1560, 408, "OUTPUT")
    k = lambda x, y, f, id, name, lo, hi, **o: p.knob(x, y, 30, f, name, [(0, lo), (1, hi)], gap=36, id=id, **o)
    for x, f, id, n, lo, hi in ((150, .45, "lookahead", "LOOKAHEAD", "0", "10 ms"), (280, .15, "attack", "ATTACK", ".01", "10 ms"), (410, .08, "release", "RELEASE", "1 ms", "1 s"),
                                (670, .75, "link_transients", "LINK TRANS", "0", "100 %"), (800, 1, "link_release", "LINK REL", "0", "100 %")): k(x, 112, f, id, n, lo, hi)
    p.knob(540, 112, 30, 0, "WINDOW", [(i / 5, t) for i, t in enumerate("OFF C4 C3 C2 C1 C0".split())], steps=True, sweep=125, gap=36, id="window")
    p.key(880, 96, 112, 32, "ADAPT LINK", id="adaptive_link", size=9.6)
    k(1105, 112, .5, "balance", "BALANCE", "LOWS", "HIGHS"); k(1245, 112, .2, "clip", "CLIP", "0", "100 %")
    for y, t, id in ((76, "DC FILTER", "dc_filter"), (118, "EXT SIDECHAIN", "sidechain")): p.key(1340, y, 196, 32, t, id=id, size=9.6)
    p.key(100, 272, 118, 32, "COMP IN", True, id="comp_on", size=9.6); p.row(100, 346, 56, 32, 6, ["ST", "M/S"], 0, "MODE", ids="comp_mode", size=9.6)
    for i, (f, id, n, lo, hi) in enumerate(((.66, "comp_threshold", "THRESHOLD", MINUS + "30", "+6"), (.11, "comp_ratio", "RATIO", "1", "10"), (.1, "comp_attack", "ATTACK", ".1", "100 ms"), (.08, "comp_release", "RELEASE", "10 ms", "2 s"), (0, "comp_highpass", "SC HIGH PASS", "20", "300 Hz"))):
        k(290 + i * 117, 312, f, id, n, lo, hi)
    p.window(822, 268, 994, 390, r=6, depth=.09)
    p.text("REDUCTION", 836, 288, 8.5, "light", color=T["dim"], align="left", ls=1.2, weight=700); p.text("dB", 980, 288, 8.5, "light", color=T["dim"], align="right")
    p.figure("comp reduction", MINUS + "1.8", 980, 324, 34, T["red"]); p.leds(836, 360, 144, 12, 24, .15, "coral", id="comp")
    p.row(1048, 282, 77, 30, 6, ["OFF", "2x", "4x", "8x", "16x", "32x"], 2, "OVERSAMPLING", ids="oversampling")
    p.row(1048, 358, 58, 30, 5, ["OFF", "24", "20", "16"], 1, "WORD LENGTH", ids="word_length", size=9.6); p.row(1321, 358, 69.6, 30, 5, ["NONE", "TPDF", "SHAPED"], 2, "DITHER", ids="dither", size=9.6)
    return p


# A level's place on the bars of the three valve units, in dBu: 1.5 dB a segment.
DBU = [((d + 13) / 39, str(d).replace("-", MINUS)) for d in (24, 16, 8, 0, -8)]


def rack_compressor(name, theme, brand, left, meter, right, pockets):
    """Beacon's and Anchor's panel: two knobs, the meter, the mix, four pockets."""
    p = Panel(name, 1640, 640, theme); p.brand(*brand); T = p.theme
    for x, k in zip((338, 482), left): p.knob(x, 160, 46, **k)
    p.window(566, 40, 1086, 318, depth=.24)
    for x, t, v, h, s in ((580, "IN", .66, .80, 25), (1054, "OUT", .58, .74, -7)):
        p.leds(x, 60, 18, 212, 26, v, lambda u: "red" if u > .9 else T["bars"], True, h, id=t.lower())
        figures_scale(p, x + s + (6 if s > 0 else -4), 60, 212, DBU)
        p.text(t, x + 9, 290, 10, "light", color=T["warm"], weight=700, ls=1)
    p.vu(628, 60, 396, 238, **meter)
    p.knob(1176, 160, 46, **right)
    mode_keys(p); p.key(1290, 144, 132, 38, "IRON", True, [1.0, .035, .012], id="iron"); p.key(1428, 144, 132, 38, "BYPASS", id="bypass")
    p.text("OUTPUT STAGE", 1356, 194, 7.6, ls=1.4)
    p.window(1290, 218, 1560, 318)
    p.text("GAIN REDUCTION", 1306, 238, 9.5, "light", color=T["dim"], align="left", ls=1.4, weight=700); p.text("dB", 1544, 238, 8.5, "light", color=T["dim"], align="right")
    p.figure("reduction", MINUS + "4.2", 1544, 278, 48, T["amber"])
    p.figure("max", "MAX " + MINUS + "5.8", 1306, 290, 10, T["dim"], "left")
    pockets(p)
    return p


def mode_keys(p):
    """How the channels work together, and the second unit out or away."""
    p.row(1290, 72, 63, 32, 6, ["STEREO", "DUAL", "M/S"], 0, "MODE", 9.4, ids="mode", choices=[1, 0, 2]); p.key(1497, 72, 63, 32, "SPLIT", size=9.4, id="!open")


def pocket_knobs(p, x0, x1, title, knobs, keys, on, w=74, y=346, ids=(), heat=False, r=30):
    p.pocket(x0, y, x1, y + 238, title)
    if heat: p.lamp(x1 - 18, y + 18, "orange", True, id="!heat")
    n = len(knobs); step = (x1 - x0) / n
    for i, k in enumerate(knobs): p.knob(x0 + step * (i + .5), y + 86, r, gap=34, **k)
    if keys:
        gap = 8; total = len(keys) * w + (len(keys) - 1) * gap
        p.row((x0 + x1 - total) / 2, y + 184, w, 30, gap, keys, on, size=9.2, ids=ids)


def rack_second(name, theme, pockets):
    """The second channel in one row under the first unit."""
    p = second(name, theme, 294); T = p.theme
    p.window(80, 28, 390, 190)
    for y, t, v, h, hold in ((46, "IN", .6, 14, .7), (80, "GR", .3, 20, .4), (120, "OUT", .55, 14, .66)):
        p.text(t, 96, y + h / 2, 9.5, "light", color=T["warm"], align="left", weight=700, ls=1)
        p.leds(134, y, 240, h, 39 if t != "GR" else 40, v, (lambda u: "red" if u > .92 else T["bars"]) if t != "GR" else "coral", hold=hold, id=t.lower() + "2")
    for u, t in ((d / 20, f"{d}") for d in (0, 5, 10, 15, 20)): p.text(t, 134 + 240 * u, 108, 7.5, "light", color=T["dim"])
    for u, t in DBU: p.text(t, 134 + 240 * u, 142, 7.5, "light", color=T["dim"])
    p.text("GAIN REDUCTION", 96, 170, 9, "light", color=T["dim"], align="left", ls=1.2, weight=700)
    p.figure("reduction2", MINUS + "3.1", 374, 169, 20, T["amber"])
    which(p, 80, 214, 151, 36, 8)
    pockets(p)
    return p


def beacon_theme():
    return dict(plate=dict(kind="metal", colour=(.120, .014, .014), rough=.31), pocket=dict(kind="metal", colour=(.072, .009, .009), rough=.44, brush=False), edge=(.95, .70, .46),
                ink="#f4e3c8", inkglow=.10, light=1.25, bars="amber", key=[1.0, .36, .06], legend=(.86, .76, .60), knobs=dict(main=dark_knobs((.95, .72, .42))))


def beacon_knobs(s=""):
    K = lambda id, name, f, lo, hi, **o: dict(id=s + id, name=name, f=f, marks=[(0, lo), (1, hi)], **o)
    return dict(input=K("input", "INPUT", .55, MINUS + "15", "+15", ticks=31), threshold=K("threshold", "THRESHOLD", .5, MINUS + "40", "OFF", ticks=21), mix=K("mix", "MIX", .8, "DRY", "WET", ticks=21),
                attack=K("attack", "ATTACK", .42, ".5", "100 ms"), release=K("release", "RELEASE", .38, ".1", "3 s"), thd=K("thd", "THD", .3, "0", "8 %"), tube=K("tube", "TUBE", .62, MINUS + "15", "+15"),
                output=K("output", "OUTPUT", .55, MINUS + "15", "+15"), hpf=K("sc_hpf", "HIGH PASS", .4, "20", "500 Hz"), bell=K("sc_bell", "BELL", .6, "2", "20 kHz"), pad=K("iron_pad", "IRON PAD", .2, "0", "15", ticks=16))


def beacon():
    k = beacon_knobs()

    def pockets(p):
        pocket_knobs(p, 80, 470, "TIME", [k["attack"], k["release"]], ["LIMIT", "FEED FWD", "LINK"], set(), 88, ids=["limit", "feed_forward", "dynamic_link"])
        pocket_knobs(p, 488, 812, "SATURATION", [k["thd"], k["tube"]], ["TUBE IN"], {"TUBE IN"}, 88, ids=["tube_in"], heat=True)
        pocket_knobs(p, 830, 1154, "OUTPUT", [k["output"], k["pad"]], ["LINK"], set(), 88, ids=["iron_link"])
        pocket_knobs(p, 1172, 1560, "SIDECHAIN", [k["hpf"], k["bell"]], ["HPF IN", "BELL IN", "LISTEN"], {"HPF IN"}, 88, ids=["sc_hpf_in", "sc_bell_in", "sc_listen"])
    return rack_compressor("beacon", beacon_theme(), ("Beacon", "VARI-MU COMPRESSOR"), [k["input"], k["threshold"]],
        dict(marks=[(0, "20"), (.22, "10"), (.48, "6"), (.70, "3"), (.86, "1"), (1, "0")], minor=[.09, .16, .30, .39, .56, .63, .78, .93], value=.61, title="GAIN REDUCTION", sub="VARIABLE MU",
             stops=["#fff0c4", "#ffd68a", "#e8a24c", "#a8622a"]), k["mix"], pockets)


def beacon2():
    s = "side_"; k = beacon_knobs(s)

    def pockets(p):
        pocket_knobs(p, 408, 728, "LEVEL", [k["input"], k["threshold"], k["mix"]], [], set(), y=28)
        pocket_knobs(p, 744, 990, "TIME", [k["attack"], k["release"]], ["LIMIT", "FEED FWD", "LINK"], set(), 68, 28, [s + "limit", s + "feed_forward", s + "dynamic_link"])
        pocket_knobs(p, 1006, 1310, "SATURATION", [k["thd"], k["tube"], k["output"]], ["TUBE IN"], {"TUBE IN"}, 88, 28, [s + "tube_in"], True)
        pocket_knobs(p, 1326, 1560, "SIDECHAIN", [k["hpf"], k["bell"]], ["HPF IN", "BELL IN", "LISTEN"], {"HPF IN"}, 64, 28, [s + "sc_hpf_in", s + "sc_bell_in", s + "sc_listen"])
    return rack_second("beacon", beacon_theme(), pockets)


def anchor_theme():
    return dict(plate=dict(kind="metal", colour=(.098, .122, .150), rough=.30), pocket=dict(kind="metal", colour=(.058, .073, .090), rough=.44, brush=False), edge=(.82, .88, .94),
                ink="#eef2f5", inkglow=.10, light=1.2, warm="#eaf4ff", amber="#a9d4ff", dim="#87a3ba", bars="ice", key=[.55, .78, 1.0], legend=(.78, .82, .86),
                knobs=dict(main=dark_knobs((.84, .90, .96), (.046, .049, .054))))


def anchor_knobs(s=""):
    times = lambda names: [(i / (len(names) - 1), n) for i, n in enumerate(names)]
    K = lambda id, name, f, lo, hi, **o: dict(id=s + id, name=name, f=f, marks=[(0, lo), (1, hi)], **o)
    S = lambda id, name, f, names, **o: dict(id=s + id, name=name, f=f, marks=times(names), steps=True, **o)
    return dict(threshold=K("threshold", "THRESHOLD", .4, MINUS + "20", "+20", ticks=21), ratio=S("ratio", "RATIO", .5, ["1.5", "2", "4", "10", "INF"], sweep=60), mix=K("mix", "MIX", .8, "DRY", "WET", ticks=21),
                attack=S("attack", "ATTACK", 5 / 7, [".1", ".3", "1", "3", "5", "10", "15", "30"]), release=S("release", "RELEASE", 1, [".05", ".1", ".3", ".5", ".6", ".9", "1.2", "AUTO"]),
                thd=K("thd", "THD", .3, "0", "100"), make_up=K("make_up", "MAKE UP", .3, "0", "20", ticks=21, also=s + "make_up_iron"), pad=K("iron_pad", "IRON PAD", .2, "0", "15", ticks=16),
                filter=S("sc_filter", "FILTER", .4, ["OFF", "60", "90", "150", "T1", "T2"]))


def anchor():
    k = anchor_knobs()

    def pockets(p):
        pocket_knobs(p, 80, 470, "TIME", [k["attack"], k["release"]], ["FEED BACK"], set(), 96, ids=["feedback"])
        pocket_knobs(p, 488, 700, "SATURATION", [k["thd"]], [], set(), heat=True)
        pocket_knobs(p, 718, 1154, "OUTPUT", [k["make_up"], k["pad"]], ["LINK", "MUTE"], set(), 88, ids=["iron_link", "mute"])
        pocket_knobs(p, 1172, 1560, "SIDECHAIN", [k["filter"]], ["LISTEN", "EXT KEY"], set(), 96, ids=["sc_listen", "sc_external"])
    return rack_compressor("anchor", anchor_theme(), ("Anchor", "VCA BUS COMPRESSOR"), [k["threshold"], k["ratio"]],
        dict(marks=[(0, "20"), (.25, "16"), (.46, "12"), (.66, "8"), (.84, "4"), (1, "0")], minor=[.08, .16, .32, .39, .53, .60, .72, .78, .89, .94], value=.83, title="COMPRESSION", sub="DECIBELS",
             stops=["#ffffff", "#eef4f6", "#c9d8de", "#8199a6"], dark="#10161b"), k["mix"], pockets)


def anchor2():
    s = "side_"; k = anchor_knobs(s)

    def pockets(p):
        pocket_knobs(p, 408, 750, "LEVEL", [k["threshold"], k["ratio"], k["mix"]], [], set(), y=28)
        pocket_knobs(p, 766, 1050, "TIME", [k["attack"], k["release"]], ["FEED BACK"], set(), 96, 28, [s + "feedback"])
        pocket_knobs(p, 1066, 1330, "SATURATION", [k["thd"], k["make_up"]], ["MUTE"], set(), 88, 28, [s + "mute"], True)
        pocket_knobs(p, 1346, 1560, "SIDECHAIN", [k["filter"]], ["LISTEN"], set(), 96, 28, [s + "sc_listen"])
    return rack_second("anchor", anchor_theme(), pockets)


def lantern_theme():
    return dict(plate=dict(kind="metal", colour=(.135, .088, .052), rough=.32), pocket=dict(kind="metal", colour=(.080, .052, .031), rough=.45, brush=False),
                edge=(.96, .68, .36), ink="#f3dcb6", inkglow=.10, light=1.3, legend=(.86, .74, .54), knobs=dict(main=dark_knobs((.98, .70, .34))))


LANTERN = dict(LF=("LOW", "22 33 60 100 150 220 300 410 500 730 860 1k", 3, .7), LMF=("LOW MID", "90 120 180 290 430 620 1k 1k2 1k9 2k7 3k9 4k8", 5, .38),
               HMF=("HIGH MID", "260 380 550 970 1k2 1k7 2k8 3k8 5k5 7k8 9k 11k", 6, .6), HF=("HIGH", "600 800 1k2 1k8 2k8 4k1 6k 8k2 10k 13k 18k 28k", 8, .73))


def lantern():
    p = Panel("lantern", 1640, 800, lantern_theme())
    p.brand("Lantern", "PASSIVE TUBE EQUALISER"); T = p.theme
    p.window(290, 44, 1250, 262)
    x0, x1, y0, y1 = 330, 1176, 62, 236; fx = lambda f: x0 + (x1 - x0) * math.log(f / 20) / math.log(2000); gy = lambda d: (y0 + y1) / 2 - d * (y1 - y0) / 36
    for f, t in ((20, "20"), (50, "50"), (100, "100"), (200, "200"), (500, "500"), (1000, "1k"), (2000, "2k"), (5000, "5k"), (10000, "10k"), (20000, "20k"), (40000, "40k")):
        p.line([[fx(f), y0], [fx(f), y1]], "light", color=T["dim"], w=.6, a=.28); p.text(t, fx(f), 249, 9, "light", color=T["dim"])
    for d in range(-18, 19, 6):
        p.line([[x0, gy(d)], [x1, gy(d)]], "light", color=T["dim"], w=.6, a=.6 if d == 0 else .28); p.text(signed(d), x0 - 8, gy(d), 9, "light", color=T["dim"], align="right")
    p.place("curve", x0, y0, x1, y1)
    bands = [(100, 6, "shelf", 1), (620, -3.5, "bell", .9), (2800, 3.0, "bell", 1.1), (10000, 7, "top", 1)]

    def one(f, b):
        F, g, k, q = b; r = math.log2(f / F)
        return g / (1 + math.exp(2.6 * r)) if k == "shelf" else g / (1 + math.exp(-2.6 * r)) if k == "top" else g * math.exp(-(r * q) ** 2)
    fs = [20 * 2000 ** (i / 300) for i in range(301)]; curve = [[fx(f), gy(sum(one(f, b) for b in bands) - 9 * math.exp(-(f / 24) ** 2))] for f in fs]
    p.area([[x0, gy(0)]] + curve + [[x1, gy(0)]], color="#7a3c0c", a=.55, demo=True)
    p.line(curve, "light", color=T["amber"], w=2.8, demo=True)
    for i, b in enumerate(bands):
        x, y = fx(b[0]), gy(sum(one(b[0], c) for c in bands)); p.dot(x, y, 5, "light", color=T["warm"], demo=True); p.text(["LF", "LMF", "HMF", "HF"][i], x, y + (17 if b[1] > 0 else -15), 9, "light", color=T["warm"], weight=700, demo=True)
    p.leds(1204, 62, 18, 174, 26, .62, level_colour, True, .8, id="out"); figures_scale(p, 1234, 62, 174, DBU); p.text("OUT", 1213, 249, 9, "light", color=T["warm"], weight=700)
    mode_keys(p); p.key(1290, 134, 132, 38, "IRON", True, [1.0, .035, .012], id="iron"); p.key(1428, 134, 132, 38, "BYPASS", id="bypass")
    p.row(1290, 216, 86, 32, 6, ["15 dB", "PROP Q", "MUTE"], {"15 dB", "PROP Q"}, "RANGE", ids=["range", "q_mode", "mute"])
    for i, (n, (title, freqs, where, gain)) in enumerate(LANTERN.items()):
        x = 80 + i * 373.4; id = n.lower() + "_"; p.pocket(x, 290, x + 360, 540, title)
        p.knob(x + 100, 396, 42, gain, "GAIN", [(0, MINUS), (.5, "0"), (1, "+")], 31, gap=34, id=id + "gain")
        p.knob(x + 262, 368, 30, where / 11, "FREQ", [(j / 11, t) for j, t in enumerate(freqs.split())], steps=True, sweep=140, size=7.8, gap=32, id=id + "freq")
        p.knob(x + 262, 476, 21, .3, "Q", [(0, "WIDE"), (1, "NARROW")], 9, gap=27, size=7, id=id + "q")
        band_keys(p, x + 16, 494, 54, 30, n, id, "listen", i)
    p.pocket(80, 558, 620, 742, "FILTERS"); p.pocket(638, 558, 878, 742, "SATURATION"); p.pocket(896, 558, 1560, 742, "OUTPUT STAGE"); p.lamp(860, 576, "orange", True, id="!heat")
    for x, n, m, on, id in ((210, "HIGH PASS", ("12", "300 Hz"), {"IN"}, "hpf"), (470, "LOW PASS", ("8", "50 kHz"), set(), "lpf")):
        p.knob(x - 32, 640, 30, .3 if on else .6, n, [(0, m[0]), (1, m[1])], gap=36, id=id); p.key(x + 46, 608, 58, 28, "IN", bool(on), size=9, id=id + "_in"); p.key(x + 46, 644, 58, 28, "24 dB", size=9, id=id + "_24")
    p.knob(758, 640, 30, .25, "THD", [(0, "0"), (1, "100 %")], gap=36, id="thd")
    p.knob(1096, 640, 30, .5, "OUTPUT", [(0, MINUS + "15"), (.5, "0"), (1, "+15")], 21, gap=36, id="output", also="output_iron"); p.key(1208, 626, 76, 28, "LINK", size=9.2, id="iron_link")
    p.knob(1396, 640, 30, .2, "IRON PAD", [(0, "0"), (1, "15")], 16, gap=36, id="iron_pad")
    return p


def band_keys(p, x, y, w, h, n, id, listen, i, size=8.6):
    shelf = n in ("LF", "HF")
    for j, (t, on, k) in enumerate((("IN", True, dict(id=id + "in")), ("SHELF", shelf, dict(id=id + "shelf")), ("LISTEN", False, dict(id=listen, choice=i + 1, rest=0)))):
        p.key(x + j * (w + 5), y, w, h, t, on, size=size, **k)


def lantern2():
    p = second("lantern", lantern_theme(), 300); s = "side_"; T = p.theme
    for i, (n, (title, freqs, where, gain)) in enumerate(LANTERN.items()):
        x = 80 + i * 272; id = s + n.lower() + "_"; p.pocket(x, 28, x + 262, 272, title)
        p.knob(x + 74, 126, 36, gain, "GAIN", [(0, MINUS), (.5, "0"), (1, "+")], 31, gap=34, id=id + "gain")
        p.knob(x + 192, 96, 25, where / 11, "FREQ", [(j / 11, t) for j, t in enumerate(freqs.split())], steps=True, sweep=140, size=7.4, gap=30, id=id + "freq")
        p.knob(x + 208, 208, 18, .3, "Q", [(0, "WIDE"), (1, "NARROW")], 9, gap=25, size=7, id=id + "q")
        band_keys(p, x + 14, 226, 46, 28, n, id, s + "listen", i, 8)
    p.pocket(1168, 28, 1560, 272)
    for i, (n, m, f, id, also) in enumerate((("HIGH PASS", ("12", "300"), .3, "hpf", None), ("LOW PASS", ("8k", "50k"), .6, "lpf", None), ("THD", ("0", "100"), .25, "thd", None), ("OUTPUT", (MINUS + "15", "+15"), .5, "output", s + "output_iron"))):
        p.knob(1217 + i * 98, 78, 24, f, n, [(0, m[0]), (1, m[1])], gap=30, size=7.4, id=s + id, also=also)
    p.lamp(1413 + 34, 46, "orange", True, id="!heat2")
    for x, id, on in ((1217, "hpf", True), (1315, "lpf", False)):
        p.key(x - 42, 158, 40, 28, "IN", on, size=8.6, id=s + id + "_in"); p.key(x + 2, 158, 40, 28, "24 dB", size=8.6, id=s + id + "_24")
    p.window(1370, 150, 1546, 192, r=6, depth=.08); p.leds(1398, 158, 138, 12, 26, .55, level_colour, hold=.7, id="out2"); p.text("OUT", 1386, 164, 7.4, "light", color=T["warm"], weight=700)
    for u, t in DBU[:4]: p.text(t, 1398 + 138 * u, 180, 7, "light", color=T["dim"])
    p.row(1182, 214, 58, 36, 5, ["15 dB", "PROP Q", "MUTE"], {"15 dB", "PROP Q"}, size=8.6, ids=[s + "range", s + "q_mode", s + "mute"]); which(p, 1386, 214, 78, 36, 5, 9.6)
    return p


def strip(name, theme, brand, **mode):
    """The two compact equalisers: one row, a second only for dual and M/S."""
    p = Panel(name, 1640, 340, theme, [(36, 60), (36, 280), (1604, 60), (1604, 280)]); p.brand(*brand, cy=70)
    p.row(1290, 226, 86, 28, 6, ["STEREO", "DUAL", "M/S"], 0, size=9.2, **mode)
    return p


def strip_second(name, theme):
    p = second(name, theme, 300, [(36, 50), (36, 250), (1604, 50), (1604, 250)])
    which(p, 96, 104, 160, 40, 12, 11.5, True)
    return p


def swell_theme():
    return dict(plate=dict(kind="metal", colour=(.022, .055, .112), rough=.31), pocket=dict(kind="metal", colour=(.012, .032, .068), rough=.44, brush=False), edge=(.74, .84, .96),
                ink="#e8f0fa", inkglow=.10, light=1.3, warm="#e6f2ff", amber="#8cc6ff", dim="#7f9fc4", key=[.10, .42, 1.0], legend=(.74, .80, .88), screw=(.10, .10, .11),
                knobs=dict(main=dict(skirt=(.25, .26, .28), line=(.85, .88, .92), top=(.40, .42, .45), dark=True)))


def swell_row(p, s, y):
    """The controls of one channel; `y` moves them up in the second unit."""
    T = p.theme
    p.knob(346, 150 + y, 30, .6, "INPUT", [(0, MINUS + "20"), (1, "+20")], gap=34, id=s + "input")
    for x, n, c, rgb, g, f, d, lo, hi, id in ((410, "LOW", "coral", [1, .085, .035], .82, .22, .62, "20", "420 Hz", "lo"), (666, "MID", "amber", [1, .30, .022], .35, .3, .2, "200", "6k2 Hz", "mid"), (922, "HIGH", "aqua", [.02, .62, .50], .9, .5, .74, "5", "25 kHz", "hi")):
        p.pocket(x, 40 + y, x + 244, 288 + y, n); p.window(x + 86, 54 + y, x + 230, 78 + y, r=4, depth=.07)
        p.text("DRIVE", x + 94, 66 + y, 7.4, "light", color=T["dim"], align="left", ls=1, weight=700); p.leds(x + 130, 61 + y, 93, 10, 12, d, c, id=s + id)
        p.knob(x + 80, 158 + y, 42, g, "LEVEL", [(0, MINUS + "10"), (.5, "0"), (1, "+10")], 21, gap=42, id=s + id + "_gain"); p.knob(x + 181, 148 + y, 26, f, "FREQ", [(0, lo), (1, hi)], gap=30, size=7.4, id=s + id + "_freq")
        p.key(x + 151, 246 + y, 60, 28, "IN", True, rgb, 9.2, id=s + id + "_in")
    p.knob(1226, 150 + y, 30, .5, "OUTPUT", [(0, MINUS + "20"), (1, "+20")], gap=34, id=s + "output")


def swell():
    p = strip("swell", swell_theme(), ("Swell", "HARMONIC EQUALISER"), ids="mode", choices=[1, 0, 2]); T = p.theme
    swell_row(p, "a_", 0)
    p.window(1290, 40, 1560, 196)
    for y, t, v, h, n in ((62, "L", .72, .88, "1"), (90, "R", .64, .82, "2")): p.leds(1324, y, 220, 20, 34, v, lambda u: "red" if u > .92 else "orange" if u > .8 else "blue", hold=h, id="out" + n); p.figure("name" + n, t, 1308, y + 10, 11, T["warm"], "center")
    for u, t in ((0, MINUS + "48"), (.33, MINUS + "24"), (.6, MINUS + "12"), (.8, MINUS + "6"), (1, "0")): p.text(t, 1324 + 220 * u - (5 if u == 1 else 0) + (6 if u == 0 else 0), 124, 9, "light", color=T["dim"])
    p.line([[1308, 140], [1544, 140]], "light", color=T["dim"], w=.8, a=.5); p.text("PEAK", 1308, 168, 9.5, "light", color=T["dim"], align="left", ls=1.4, weight=700); p.figure("peak", MINUS + "3.1", 1544, 168, 27, T["warm"])
    p.row(1290, 262, 132, 28, 6, ["EQ IN", "BYPASS"], {"EQ IN"}, size=9.2, ids=["a_in", "bypass"])
    return p


def swell2():
    p = strip_second("swell", swell_theme()); swell_row(p, "b_", -14); p.key(1290, 248, 132, 28, "EQ IN", True, size=9.2, id="b_in")
    return p


def hinge_theme():
    return dict(plate=dict(kind="paint", colour=(.84, .71, .49), rough=.42, coat=.15, grain=.10), pocket=dict(kind="paint", colour=(.73, .60, .39), rough=.55, grain=.12), edge=(.93, .66, .34),
                ink="#241c14", light=.74, key=[1.0, .29, .02], screw=(.55, .40, .22), knobs=dict(main=dark_knobs((.96, .70, .36))))


def hinge_row(p, s, y):
    cuts = lambda t: [(i / 7, s) for i, s in enumerate(t.split())]
    for x, n, order, id in ((282, "LOW", 1, "lo"), (656, "HIGH", 0, "hi")):
        p.pocket(x, 40 + y, x + 362, 288 + y, n); small = ((58, 172) if order else (183, 306)); big = 296 if order else 66
        cut, shelf = ("OUT 12 18 24 30 36 43 54", "74 84 98 116 131 166 230 361") if order else ("OUT 70k 28k 18k 12k6 11k1 9k 7k5", "18k 7k1 4k8 3k4 2k5 2k1 1k8 1k6")
        a, b = (("CUT Hz", cut, 0, "cut"), ("SHELF Hz", shelf, 2 / 7, "shelf"))[::1 if order else -1]
        for dx, (t, m, f, what) in zip(small, (a, b)): p.knob(x + dx, 168 + y, 24, f, t, cuts(m), steps=True, size=7.4, gap=44, sweep=125, id=f"{s}{id}_{what}")
        p.knob(x + big, 164 + y, 41, .68 if order else .6, "LEVEL dB", [(0, MINUS + "5"), (.5, "0"), (1, "+5")], 21, gap=50, id=f"{s}{id}_level")
    # How far the dynamics move each shelf: low above, high below.
    p.pocket(1030, 40 + y, 1276, 288 + y, "DYNAMIC"); p.window(1176, 52 + y, 1264, 82 + y, r=4, depth=.07)
    for dy, c, v, id in ((58, "coral", .45, "lo"), (69, "aqua", .3, "hi")): p.leds(1184, dy + y, 72, 7, 10, v, c, id=s + id)
    for x, t, f, m, id in ((1071, "THRESHOLD", .5, (MINUS + "48", "0"), "dyn_threshold"), (1153, "LOW dB", .4, (MINUS + "5", "+5"), "lo_dyn"), (1235, "HIGH dB", .62, (MINUS + "5", "+5"), "hi_dyn")): p.knob(x, 168 + y, 20, f, t, [(0, m[0]), (1, m[1])], gap=44, size=7.4, id=s + id)
    p.knob(1340, 118 + y, 28, .5, "OUTPUT", [(0, MINUS + "10"), (.5, "0"), (1, "+10")], 21, gap=32, size=7.8, id=s + "output")


def hinge():
    p = strip("hinge", hinge_theme(), ("Hinge", "BAXANDALL EQUALISER"), ids="!mode")
    hinge_row(p, "a_", 0)
    p.window(1404, 40, 1560, 200); T = p.theme
    for y, t, v, h, n in ((60, "L", .70, .86, "1"), (84, "R", .62, .8, "2")): p.leds(1434, y, 112, 17, 18, v, level_colour, hold=h, id="out" + n); p.figure("name" + n, t, 1420, y + 8.5, 10, T["warm"], "center")
    for u, t in ((.05, MINUS + "36"), (.33, MINUS + "18"), (.6, MINUS + "9"), (.96, "0")): p.text(t, 1434 + 112 * u, 113, 9, "light", color=T["dim"])
    p.line([[1418, 128], [1546, 128]], "light", color=T["dim"], w=.8, a=.5); p.text("PEAK", 1418, 146, 9, "light", color=T["dim"], align="left", ls=1.2, weight=700); p.figure("peak", MINUS + "3.4", 1546, 172, 30, T["warm"])
    p.row(1290, 262, 86, 28, 6, ["ENGAGE", "LINK", "BYPASS"], {"ENGAGE", "LINK"}, size=9.2, ids=["a_engage", "link", "bypass"])
    return p


def hinge2():
    p = strip_second("hinge", hinge_theme()); hinge_row(p, "b_", -14); p.key(1290, 248, 86, 28, "ENGAGE", True, size=9.2, id="b_engage")
    return p


def lacquer_theme(white=False):
    black = dict(plate=dict(kind="paint", colour=(.0045, .0042, .0045), rough=.16, coat=1.0, shine=.30), pocket=dict(kind="paint", colour=(.004, .004, .004), rough=.4), edge=(.98, .74, .38),
                 ink="#e6c48c", inkglow=.16, light=.95, key=[1.0, .36, .06], legend=(.86, .72, .48), screw=(.70, .50, .24), knobs=dict(main=dict(skirt=(.30, .20, .085), line=(1.0, .78, .42), top=(.040, .038, .038))))
    return black | dict(plate=dict(kind="paint", colour=(.74, .72, .67), rough=.20, coat=.6, shine=.6), ink="#2a2420", inkglow=0, light=.80) if white else black


def lacquer_row(p, s):
    bands = [("BASS", 346, [("BOOST", "47 70 100 160 200 340", .4, .45, "#ff5a3c", "lb"), ("CUT", "27 50 80 140 220 480", .2, .2, "#c8452f", "lc")]),
             ("MID", 658, [("BOOST", "310 470 680 820 1k 1k8 2k5 3k 4k 6k3 8k2", .4, .3, "#ffb03a", "mb"), ("CUT", "OUT 260 470 820 1k 1k3 2k1 3k 4k5 6k3 9k3", .3, .25, "#59c98a", "mc")]),
             ("TREBLE", 970, [("BOOST", "2k5 4k2 8k 10L 10H 13k9 18k 18S 15S 10S 6S", .7, .5, "#5a9cff", "tb"), ("CUT", "4k 6k 10k 12k 18k 24k", .6, .1, "#3fc7c9", "tc")])]
    dark = p.theme["inkglow"] == 0          # on white the same colours, deeper
    shade = lambda c: "#" + "".join(f"{int(int(c[i:i + 2], 16) * .72):02x}" for i in (1, 3, 5)) if dark else c
    for n, x, cols in bands:
        p.heading(x - 62, x + (218 if n != "TREBLE" else 322), 56, n)
        for i, (t, fr, f, a, c, id) in enumerate(cols):
            cx = x + (i * 156 if n != "TREBLE" else i * 260); fr = fr.split()
            p.knob(cx, 148, 29, round(f * (len(fr) - 1)) / (len(fr) - 1), "", [(j / (len(fr) - 1), t) for j, t in enumerate(fr)], steps=True, size=8, dots=shade(c), id=f"{s}{id}_freq")
            p.knob(cx, 312, 45, a, t, [(0, "0"), (.5, "10"), (1, "20")], 21, dots=shade(c), gap=48, id=f"{s}{id}_amount")
        if n != "TREBLE": p.line([[x + 234, 84], [x + 234, 410]], w=.8, a=.7)
    p.knob(1100, 232, 21, .5, "Q", [(0, "WIDE"), (1, "SHARP")], 11, dots=shade("#5a9cff"), gap=28, size=7.2, id=s + "tb_q")
    p.line([[1310, 84], [1310, 410]], w=.8, a=.7)
    for x, y, t, id in ((1376, 128, "SHIFT", "shift"), (1488, 128, "BUFFER", "buffer"), (1376, 246, "IRON", "transformer"), (1488, 246, "EQ IN", "eq_in")): p.toggle(x, y, t != "SHIFT", t, id=s + id)


def lacquer(white=False):
    p = Panel("lacquer" + "-white" * white, 1640, 540, lacquer_theme(white), [(36, 66), (36, 474), (1604, 66), (1604, 474)])
    p.brand("Lacquer", "INDUCTOR EQUALISER"); lacquer_row(p, "c1_")
    p.knob(1432, 352, 30, .5, "OUTPUT", [(0, MINUS + "12"), (.5, "0"), (1, "+12")], 25, gap=36, id="output")
    p.row(284, 456, 96, 32, 6, ["STEREO", "DUAL", "M/S"], 0, "MODE", ids="!mode"); p.row(658, 456, 96, 32, 6, ["BLACK", "WHITE"], int(white), "FINISH", ids="!finish", choices=[1, 0]); p.row(1220, 456, 110, 32, 6, ["LINK", "BYPASS"], {"LINK"}, ids=["link", "bypass"])
    return p


def lacquer2(white=False):
    p = Panel("lacquer2" + "-white" * white, 1640, 430, lacquer_theme(white), [(36, 60), (36, 370), (1604, 60), (1604, 370)])
    lacquer_row(p, "c2_"); which(p, 80, 178, 164, 40, 12, 11.5, True)
    return p


def tide():
    p = Panel("tide", 1640, 440, dict(plate=dict(kind="metal", colour=(.60, .62, .64), rough=.30), pocket=dict(kind="metal", colour=(.47, .49, .51), rough=.45, brush=False), edge=(.96, .97, .98),
              ink="#101417", light=.92, key=[.03, .62, .50], legend=(.80, .86, .85), knobs=dict(main=dark_knobs((.90, .95, .97), (.044, .046, .050)))), [(36, 66), (36, 374), (1604, 66), (1604, 374)])
    p.brand("Tide", "MASTERING EQUALISER")
    gains = [(i / 10, s) for i, s in enumerate(["4", "3", "2", "1", ".5", "0", ".5", "1", "2", "3", "4"])]
    for x, title, fs, gs, c in ((290, "LEFT  /  MID", (2, 3, 2, 1), (6, 4, 7, 5), "a_"), (992, "RIGHT  /  SIDE", (1, 2, 3, 2), (4, 5, 8, 6), "b_")):
        p.pocket(x, 40, x + 568, 398, title)
        for i, (n, t, id, by) in enumerate((("LOW", "28 48 72 132 195 255", "lo_freq", "lo_gain"), ("MID", "400 630 870 1k3 2k4 4k8", "mid_freq", "mid_gain"), ("HIGH", "4k 7k2 12k 16k 20k 25k", "hi_freq", "hi_gain"), ("LEVEL", "20 25 30 35 40 45", "hpf_freq", "level"))):
            cx = x + 74 + i * 140
            p.knob(cx, 126, 24, fs[i] / 5, "", [(j / 5, s) for j, s in enumerate(t.split())], steps=True, sweep=100, size=8, id=c + id)
            p.text("HPF Hz" if n == "LEVEL" else "Hz", cx, 164, 7.6, ls=1)
            p.knob(cx, 300, 38, gs[i] / 10, n, gains, steps=True, size=8.4, gap=40, id=c + by)
            p.text(MINUS, cx - 40, 300 + 78, 11); p.text("+", cx + 40, 300 + 78, 11)
        for cx, up, a, id in ((x + 74, True, "SHELF", "lo_shelf"), (x + 354, x > 900, "SHELF", "hi_shelf"), (x + 470, True, "IN", "hpf_in"), (x + 520, False, "x5", "hpf_x5")): p.key(cx - (27 if a == "SHELF" else 22), 194, 54 if a == "SHELF" else 44, 25, a, up, size=8.6, id=c + id)
    for y, t, on, id in ((56, "EQ IN", True, "eq_in"), (98, "M/S", False, "mid_side"), (140, "LINK", False, "link"), (354, "BYPASS", False, "bypass")): p.key(882, y, 86, 32, t, on, size=9.4, id=id)
    for y, t, c in ((256, "L/M", 0), (298, "R/S", 2)): p.key(882, y, 86, 32, t, size=9.4, id="cue", choice=c, rest=1)
    p.text("CUE", 925, 240, 8.5, ls=2.2)
    return p


ALL = dict(breakwater=breakwater, beacon=beacon, swell=swell, hinge=hinge, lacquer=lacquer, tide=tide, anchor=anchor, lantern=lantern, breakwater2=breakwater2, beacon2=beacon2, swell2=swell2,
           hinge2=hinge2, lacquer2=lacquer2, anchor2=anchor2, lantern2=lantern2) | {"lacquer-white": lambda: lacquer(True), "lacquer2-white": lambda: lacquer2(True)}
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: ALL[n]().save()
