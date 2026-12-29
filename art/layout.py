"""
Crest's gold panel, in the editor's units (y down). The prints and the Blender
scene both read layout.json and the editor compiles src/gui/Layout.h, so the picture
and the controls cannot drift apart. python3 layout.py writes both.
"""
import json, os

W, H = 1640, 640


def rect(x0, y0, x1, y1, r):
    return dict(x=x0, y=y0, w=x1 - x0, h=y1 - y0, r=r)


METER = rect(290, 44, 1560, 262, 10)
SCREEN = rect(548, 290, 964, 532, 10)
POCKETS = dict(CLIP=rect(80, 290, 530, 532, 12), TONE=rect(982, 290, 1272, 532, 12),
               OUTPUT=rect(1290, 290, 1560, 532, 12))

# Meter: scale positions, denser towards 0 where a clipper is worked.
SCALE = [(-60, 0), (-40, .09), (-30, .17), (-20, .30), (-12, .46), (-6, .64), (-3, .78), (-1, .92), (0, 1)]
X0, X1, SEGMENTS = 372, 1252, 88


def position(db):
    db = max(-60, min(0, db))
    for (a, p), (b, q) in zip(SCALE, SCALE[1:]):
        if db <= b:
            return p + (q - p) * (db - a) / (b - a)
    return 1.0


def db_at(p):
    for (a, s), (b, q) in zip(SCALE, SCALE[1:]):
        if p <= q:
            return a + (b - a) * (p - s) / (q - s)
    return 0.0


CLIP_MAX = 12.0
ROWS = [dict(id="inL", y=70, h=9, value=-4.4, hold=-3.1), dict(id="inR", y=84, h=9, value=-5.2, hold=-3.4),
        dict(id="outL", y=136, h=26, value=-0.9, hold=-0.3), dict(id="outR", y=167, h=26, value=-1.6, hold=-0.3),
        dict(id="clip", y=214, h=11, value=3.2, hold=4.4)]


def segments():
    out = []
    pitch = (X1 - X0) / SEGMENTS
    for row in ROWS:
        for i in range(SEGMENTS):
            p = (i + 0.5) / SEGMENTS
            if row["id"] == "clip":                      # grows from the right, away from the ceiling
                db = (1 - p) * CLIP_MAX
                lit, colour = db <= row["value"], "red"
                hold = abs(db - row["hold"]) < CLIP_MAX / SEGMENTS / 2
            else:
                db = db_at(p)
                lit = p <= position(row["value"])
                hold = int(position(row["hold"]) * SEGMENTS - 1e-6) == i
                colour = "red" if db > -0.5 else "orange" if db > -3 else "amber"
            out.append(dict(x=X0 + i * pitch + 1.1, y=row["y"], w=pitch - 2.2, h=row["h"],
                            colour=colour, on=bool(lit or hold), thin=row["id"][:2] == "in"))
    return out


def knob(id, x, y, r, value, lo, hi, name, marks, ticks=11, steps=0):
    f = (value - lo) / (hi - lo)
    return dict(id=id, x=x, y=y, r=r, angle=-135 + 270 * f if not steps else -60 + 120 * f, name=name, ticks=ticks, steps=steps,
                marks=[[-135 + 270 * (v - lo) / (hi - lo) if not steps else -60 + 120 * (v - lo) / (hi - lo), t] for v, t in marks])


KNOBS = [
    knob("input", 176, 408, 50, 6, -12, 18, "INPUT", [(-12, "−12"), (0, "0"), (18, "+18")], 31),
    knob("mode", 395, 362, 28, 1, 0, 3, "CHARACTER", [(0, "GLASS"), (1, "EDGE"), (2, "SILK"), (3, "TUBE")], 0, 4),
    knob("knee", 306, 465, 23, 6, 0, 24, "KNEE", [(0, "0"), (24, "24")]),
    knob("adapt", 395, 465, 23, 25, 0, 100, "ADAPT", [(0, "0"), (100, "100")]),
    knob("bias", 484, 465, 23, 0, -100, 100, "BIAS", [(-100, "−"), (100, "+")]),
    knob("colour", 1030, 362, 23, 35, 0, 100, "COLOUR", [(0, "0"), (100, "100")]),
    knob("harmonics", 1124, 362, 23, 25, 0, 100, "HARMONICS", [(0, "0"), (100, "100")]),
    knob("series", 1225, 362, 23, 20, -100, 100, "SERIES", [(-100, "EVEN"), (100, "ODD")]),
    knob("sclpf", 1078, 465, 23, 180, 15, 800, "SC LPF", [(15, "OFF"), (800, "800")]),
    knob("mix", 1176, 465, 23, 100, 0, 100, "MIX", [(0, "0"), (100, "100")]),
    knob("ceiling", 1360, 408, 46, -0.3, -24, 0, "CEILING", [(-24, "−24"), (-12, "−12"), (0, "0")], 25),
    knob("output", 1490, 408, 46, 0, -24, 12, "OUTPUT", [(-24, "−24"), (0, "0"), (12, "+12")], 37),
]

KEY_Y, KEY_H = 570, 32
KEYS = []


def keys(x, w, gap, labels, lit):
    for i, label in enumerate(labels):
        KEYS.append(dict(x=x + i * (w + gap), y=KEY_Y, w=w, h=KEY_H, label=label, on=label in lit if isinstance(lit, set) else i == lit))


keys(80, 48, 4, ["OFF", "2x", "4x", "8x", "16x"], 2)
keys(430, 48, 4, ["OFF", "24", "20", "16"], 1)
keys(728, 64, 4, ["OFF", "TPDF", "SHAPED"], 1)
keys(1028, 98, 10.5, ["AUTO", "TP SAFE", "DELTA", "LINK", "BYPASS"], {"TP SAFE", "LINK"})
HEADINGS = [(80, 336, "OVERSAMPLING"), (430, 634, "WORD"), (728, 928, "DITHER")]

SCREWS = [(36, 66), (36, H - 66), (W - 36, 66), (W - 36, H - 66)]
LAMP = (176, 238)

# The two views behind the display's glass, side by side; one alone takes the whole of it.
GLASS = rect(SCREEN["x"] + 10, SCREEN["y"] + 11, SCREEN["x"] + SCREEN["w"] - 10, SCREEN["y"] + SCREEN["h"] - 10, 0)
_y, _h = SCREEN["y"] + 34, SCREEN["h"] - 48
WAVE = rect(SCREEN["x"] + 14, _y, SCREEN["x"] + 246, _y + _h, 0)
CURVE = rect(SCREEN["x"] + 264, _y + (_h - 138) / 2, SCREEN["x"] + 402, _y + (_h + 138) / 2, 0)
WAVE_ALONE = rect(SCREEN["x"] + 14, _y, SCREEN["x"] + SCREEN["w"] - 14, _y + _h, 0)
CURVE_ALONE = rect(SCREEN["x"] + (SCREEN["w"] - _h) / 2, _y, SCREEN["x"] + (SCREEN["w"] + _h) / 2, _y + _h, 0)

if __name__ == "__main__":
    data = dict(W=W, H=H, meter=METER, screen=SCREEN, pockets=POCKETS, rows=ROWS, segments=segments(), knobs=KNOBS,
                keys=KEYS, headings=HEADINGS, screws=SCREWS, lamp=LAMP, x0=X0, x1=X1, clipMax=CLIP_MAX,
                ticks=[[X0 + (X1 - X0) * position(d), d] for d in (-60, -50, -40, -30, -25, -20, -16, -12, -9, -6, -4, -3, -2, -1, -0.5, 0)],
                ceiling=X0 + (X1 - X0) * position(-0.3))
    json.dump(data, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "layout.json"), "w"), indent=1)

    row, out = 0, []
    for k in KEYS:
        if k["label"] == "OFF" and out: row += 1
        if k["label"] == "AUTO": row = 3
        out.append((row, k))
    f = lambda v: f"{v:.2f}f"
    area = lambda r: "{ " + ", ".join(f(r[k]) for k in "xywh") + " }"
    head = f"""#pragma once

// Written by art/layout.py, which also lays out the rendered plate. Do not edit.

#include <array>

namespace crest::layout
{{

struct Knob {{ const char* id; float x, y, radius, sweep; }};   // sweep: degrees either side of the top
struct Key  {{ int row; float x, y, w, h; }};                    // row 0 oversampling, 1 word, 2 dither, 3 the switches
struct Mark {{ float db, position; }};
struct Box  {{ float x, y, w, h; }};

inline constexpr int width = {W}, height = {H};

inline constexpr std::array<Knob, {len(KNOBS)}> knobs {{{{
""" + ",\n".join(f'    {{ "{k["id"]}", {f(k["x"])}, {f(k["y"])}, {f(k["r"])}, {f(60 if k["steps"] else 135)} }}' for k in KNOBS) + f"""
}}}};

inline constexpr std::array<Key, {len(KEYS)}> keys {{{{
""" + ",\n".join(f'    {{ {r}, {f(k["x"])}, {f(k["y"])}, {f(k["w"])}, {f(k["h"])} }}' for r, k in out) + f"""
}}}};

// The meter: where a level sits along the rows, 0 to 1.
inline constexpr std::array<Mark, {len(SCALE)}> scale {{{{ {", ".join(f"{{ {f(a)}, {f(b)} }}" for a, b in SCALE)} }}}};
inline constexpr int segments = {SEGMENTS};
inline constexpr float meterLeft = {f(X0)}, meterRight = {f(X1)}, clipRange = {f(CLIP_MAX)};
inline constexpr std::array<Box, {len(ROWS)}> rows {{{{   // in left, in right, out left, out right, clip
""" + ",\n".join(f'    {{ {f(X0)}, {f(r["y"])}, {f(X1 - X0)}, {f(r["h"])} }}' for r in ROWS) + f"""
}}}};

inline constexpr Box meter {area(METER)}, screen {area(SCREEN)};
inline constexpr Box glass {area(GLASS)};
inline constexpr Box waveform {area(WAVE)}, waveformAlone {area(WAVE_ALONE)};
inline constexpr Box transfer {area(CURVE)}, transferAlone {area(CURVE_ALONE)};
inline constexpr Box lamp {{ {f(LAMP[0] - 14)}, {f(LAMP[1] - 14)}, 28.00f, 28.00f }};

}} // namespace crest::layout
"""
    open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../src/gui/Layout.h"), "w").write(head)
