"""
Renders a panel of the range with Blender's Cycles, from out/<name>/.
python scene.py <name> <out.png> [--view front|hero] [--width 2460] [--samples 64] [--state mock|off|lit]
`off` and `lit` are the editor's two plates: every lamp out or on, toggles down
or up, and nothing that moves (prints.js --plates first).
One scene unit is 100 of the editor's units; the plate's face is z = 0.
Follows ../scene.py, which draws Crest.
"""
import bpy, bmesh, json, math, os, sys
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out", sys.argv[1])
L = json.load(open(os.path.join(OUT, "layout.json"))); T = L["theme"]
arg = lambda n, d: type(d)(sys.argv[sys.argv.index(n) + 1]) if n in sys.argv else d
VIEW, WIDTH, SAMPLES = arg("--view", "front"), arg("--width", 2460), arg("--samples", 64)
STATE = arg("--state", "mock")
if STATE != "mock":
    for k, on in (("segments", "on"), ("keys", "on"), ("lamps", "on"), ("toggles", "up")):
        for s in L[k]: s[on] = STATE == "lit"
W, H = L["W"] / 100, L["H"] / 100
X = lambda x: x / 100 - W / 2
Y = lambda y: H / 2 - y / 100

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


# ------------------------------------------------------------------ materials

class Mat:
    def __init__(self, name):
        self.m = bpy.data.materials.new(name); self.m.use_nodes = True
        self.t = self.m.node_tree
        self.b = next(n for n in self.t.nodes if n.type == "BSDF_PRINCIPLED")

    def node(self, kind, **values):
        n = self.t.nodes.new(kind)
        for k, v in values.items():
            if hasattr(n, k): setattr(n, k, v)
            else: n.inputs[k].default_value = v
        return n

    def link(self, a, b): self.t.links.new(a, b)

    def set(self, **v):
        for k, x in v.items(): self.b.inputs[k.replace("_", " ")].default_value = x
        return self

    def print(self, file):
        """A texture laid over the whole panel by world position."""
        g = self.node("ShaderNodeNewGeometry")
        m = self.node("ShaderNodeMapping", Location=(0.5, 0.5, 0), Scale=(1 / W, 1 / H, 0))
        i = self.node("ShaderNodeTexImage"); i.interpolation = "Cubic"; i.extension = "CLIP"
        i.image = bpy.data.images.load(os.path.join(OUT, file + ".png"), check_existing=True)
        if file not in ("light", "paint"): i.image.colorspace_settings.name = "Non-Color"
        self.link(g.outputs["Position"], m.inputs[0]); self.link(m.outputs[0], i.inputs[0])
        return i.outputs["Color"]

    def mix(self, socket, factor, a, b, colour=True):
        n = self.node("ShaderNodeMix"); n.data_type = "RGBA" if colour else "FLOAT"
        o = 6 if colour else 2
        n.inputs[0].default_value = 0
        self.link(factor, n.inputs[0])
        for s, v in ((n.inputs[o], a), (n.inputs[o + 1], b)):
            if isinstance(v, bpy.types.NodeSocket): self.link(v, s)
            else: s.default_value = v
        out = n.outputs[2 if colour else 0]
        if socket: self.link(out, self.b.inputs[socket])
        return out




def anodised(name, colour, rough, brush, ink=True, aniso=0.0):
    """Anodised aluminium: a fine brushed grain, engraving filled with paint."""
    m = Mat(name).set(Metallic=1.0, Roughness=rough, Base_Color=colour)
    g = m.node("ShaderNodeNewGeometry")
    # The grain: noise drawn out along x, at two widths; the pockets are bead blasted instead.
    scale = (0.5, 210, 1) if brush else (170, 170, 170)
    a = m.node("ShaderNodeMapping", Scale=scale); m.link(g.outputs["Position"], a.inputs[0])
    n = m.node("ShaderNodeTexNoise", Detail=3.0, Roughness=0.65, Scale=1.0); m.link(a.outputs[0], n.inputs["Vector"])
    b = m.node("ShaderNodeMapping", Scale=(0.22, 32, 1) if brush else (6, 6, 6)); m.link(g.outputs["Position"], b.inputs[0])
    n2 = m.node("ShaderNodeTexNoise", Detail=2.0, Scale=1.0); m.link(b.outputs[0], n2.inputs["Vector"])
    s = m.node("ShaderNodeMath", operation="MULTIPLY_ADD"); m.link(n2.outputs[0], s.inputs[0]); s.inputs[1].default_value = 0.35 if brush else 0.1
    m.link(n.outputs[0], s.inputs[2])
    v = m.node("ShaderNodeMapRange"); v.inputs[1].default_value, v.inputs[2].default_value = 0.35, 1.0
    v.inputs[3].default_value, v.inputs[4].default_value = (0.80, 1.12) if brush else (0.92, 1.05)
    m.link(s.outputs[0], v.inputs[0])
    h = m.node("ShaderNodeHueSaturation", Color=colour); m.link(v.outputs[0], h.inputs["Value"])
    r = m.node("ShaderNodeMapRange"); r.inputs[1].default_value, r.inputs[2].default_value = 0.35, 1.0
    r.inputs[3].default_value, r.inputs[4].default_value = rough - 0.05, rough + 0.09
    m.link(s.outputs[0], r.inputs[0])
    if aniso:
        m.set(Anisotropic=aniso)
        t = m.node("ShaderNodeCombineXYZ", X=0.0, Y=1.0); m.link(t.outputs[0], m.b.inputs["Tangent"])
    bump = m.node("ShaderNodeBump", Strength=0.10 if brush else 0.16, Distance=0.004); m.link(s.outputs[0], bump.inputs["Height"])
    if ink:
        mask = m.print("ink")
        m.mix("Base Color", mask, h.outputs[0], m.print("paint"))
        if T.get("inkglow"): m.mix("Emission Color", mask, (0, 0, 0, 1), m.print("paint")); m.set(Emission_Strength=T["inkglow"])
        m.mix("Metallic", mask, 1.0, 0.0, False)
        m.mix("Roughness", mask, r.outputs[0], 0.42, False)
        inv = m.node("ShaderNodeMath", operation="SUBTRACT"); inv.inputs[0].default_value = 1; m.link(mask, inv.inputs[1])
        cut = m.node("ShaderNodeBump", Strength=0.7, Distance=0.012); m.link(inv.outputs[0], cut.inputs["Height"])
        m.link(bump.outputs[0], cut.inputs["Normal"]); bump = cut
    else:
        m.link(h.outputs[0], m.b.inputs["Base Color"]); m.link(r.outputs[0], m.b.inputs["Roughness"])
    m.link(bump.outputs[0], m.b.inputs["Normal"])
    return m.m


def simple(name, colour, metallic=0.0, rough=0.4, **more):
    return Mat(name).set(Base_Color=(*colour, 1), Metallic=metallic, Roughness=rough, **more).m


def spun(name, colour, rough, strength):
    """A face turned on the lathe: grooves round the object's own axis."""
    m = Mat(name).set(Base_Color=(*colour, 1), Metallic=1.0, Roughness=rough, Anisotropic=0.85)
    t = m.node("ShaderNodeTangent"); t.direction_type = "RADIAL"; t.axis = "Z"; m.link(t.outputs[0], m.b.inputs["Tangent"])
    c = m.node("ShaderNodeTexCoord"); l = m.node("ShaderNodeVectorMath", operation="LENGTH"); m.link(c.outputs["Object"], l.inputs[0])
    n = m.node("ShaderNodeTexNoise", Detail=2.0, Scale=95.0); n.noise_dimensions = "1D"; m.link(l.outputs["Value"], n.inputs["W"])
    b = m.node("ShaderNodeBump", Strength=strength, Distance=0.004); m.link(n.outputs[0], b.inputs["Height"]); m.link(b.outputs[0], m.b.inputs["Normal"])
    return m.m


def glow(name, colour, power):
    m = Mat(name).set(Base_Color=(*[c * 0.3 for c in colour], 1), Roughness=0.35, Emission_Color=(*colour, 1), Emission_Strength=power)
    return m.m


def coated(name, colour, rough, coat, grain, shine=1.0):
    """Paint: smooth lacquer or a fine textured enamel, printed over."""
    m = Mat(name).set(Metallic=0.0, Roughness=rough, Coat_Weight=coat, Coat_Roughness=0.05, Coat_IOR=1 + 0.5 * shine, Specular_IOR_Level=0.5 * shine)
    mask = m.print("ink"); m.mix("Base Color", mask, (*colour, 1), m.print("paint"))
    if T.get("inkglow"): m.mix("Emission Color", mask, (0, 0, 0, 1), m.print("paint")); m.set(Emission_Strength=T["inkglow"])
    if grain:
        g = m.node("ShaderNodeNewGeometry"); n = m.node("ShaderNodeTexNoise", Detail=2.0, Scale=70.0); m.link(g.outputs["Position"], n.inputs["Vector"])
        b = m.node("ShaderNodeBump", Strength=grain, Distance=0.004); m.link(n.outputs[0], b.inputs["Height"]); m.link(b.outputs[0], m.b.inputs["Normal"])
    return m.m


def surface(name, t):
    if t["kind"] == "metal": return anodised(name, (*t["colour"], 1), t.get("rough", 0.30), t.get("brush", True), aniso=0.55 if t.get("brush", True) else 0)
    return coated(name, t["colour"], t.get("rough", 0.3), t.get("coat", 0.0), t.get("grain", 0.0), t.get("shine", 1.0))


PLATE, FLOOR = surface("plate", T["plate"]), surface("pocket", T["pocket"])
EDGE = simple("cut edge", T.get("edge", (0.95, 0.74, 0.45)), 1.0, 0.13)
BLACK = simple("black anodised", (0.012, 0.012, 0.013), 0.6, 0.38)
CHROME = simple("chrome", (0.86, 0.86, 0.88), 1.0, 0.08)
WHITE = simple("white inlay", (0.92, 0.90, 0.85), 0.0, 0.35, Emission_Color=(1, .96, .88, 1), Emission_Strength=0.12)
STEEL = simple("screw", T.get("screw", (0.05, 0.048, 0.046)), 0.9, 0.28)
INLAY = simple("dark inlay", (0.012, 0.012, 0.014), 0.0, 0.35)
# Skirt, line and top of each kind of knob, and its pointer.
def kind(skirt, line, top, pointer, rough=0.28):
    return ([BLACK, simple("skirt", skirt, 0.95, rough), simple("line", line, 1.0, 0.13), spun("top", top, 0.25 if max(top) < 0.3 else 0.30, 0.16)], pointer)
KNOBS = {n: kind(k["skirt"], k["line"], k["top"], INLAY if k.get("dark") else WHITE) for n, k in T["knobs"].items()}
VOID = simple("void", (0.002, 0.002, 0.002), 0.0, 0.8)

screen = Mat("screen").set(Base_Color=(0.0035, 0.0033, 0.0032, 1), Roughness=0.5)
lit = screen.print("light"); screen.link(lit, screen.b.inputs["Emission Color"]); screen.set(Emission_Strength=0.95)
paper = Mat("paper").set(Roughness=0.7)          # a meter's face is lit from below and by the room
paper.link(paper.print("light"), paper.b.inputs["Base Color"]); paper.link(paper.print("light"), paper.b.inputs["Emission Color"]); paper.set(Emission_Strength=0.62)

glass = Mat("glass")
clear = glass.node("ShaderNodeBsdfTransparent", Color=(0.93, 0.92, 0.90, 1)); shine = glass.node("ShaderNodeBsdfAnisotropic")
shine.inputs["Roughness"].default_value = 0.06
fres = glass.node("ShaderNodeFresnel", IOR=1.32); mx = glass.node("ShaderNodeMixShader")
dim = glass.node("ShaderNodeMath", operation="MULTIPLY"); dim.inputs[1].default_value = 0.22; glass.link(fres.outputs[0], dim.inputs[0]); glass.link(dim.outputs[0], mx.inputs[0]); glass.link(clear.outputs[0], mx.inputs[1]); glass.link(shine.outputs[0], mx.inputs[2])
glass.link(mx.outputs[0], next(n for n in glass.t.nodes if n.type == "OUTPUT_MATERIAL").inputs[0])


# ------------------------------------------------------------------- geometry

def obj(name, verts, faces, mats, index=None, at=(0, 0, 0), smooth=None):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.update()
    for m in mats: me.materials.append(m)
    if index: me.polygons.foreach_set("material_index", index)
    o = bpy.data.objects.new(name, me); o.location = at; scene.collection.objects.link(o)
    if smooth is not None:
        me.polygons.foreach_set("use_smooth", [True] * len(me.polygons)); me.set_sharp_from_angle(angle=math.radians(smooth))
    return o


def outline(x0, y0, x1, y1, r, n=12):
    pts = []
    for cx, cy, a in ((x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180), (x1 - r, y0 + r, 270)):
        pts += [(cx + r * math.cos(math.radians(a + 90 * i / n)), cy + r * math.sin(math.radians(a + 90 * i / n))) for i in range(n + 1)]
    return pts


def slab(name, outer, holes, top, thickness, bevel, mat, edge=None, steps=4):
    """A flat plate with holes and rounded edges, its face at `top`."""
    c = bpy.data.curves.new(name, "CURVE"); c.dimensions = "2D"; c.fill_mode = "BOTH"
    for pts in [outer] + holes:
        s = c.splines.new("POLY"); s.points.add(len(pts) - 1); s.use_cyclic_u = True
        for p, (x, y) in zip(s.points, pts): p.co = (x, y, 0, 1)
    c.extrude = thickness / 2 - bevel; c.bevel_depth = bevel; c.bevel_resolution = steps; c.offset = -bevel
    o = bpy.data.objects.new(name, c); o.location = (0, 0, top - thickness / 2); scene.collection.objects.link(o)
    me = bpy.data.meshes.new_from_object(o); bpy.data.objects.remove(o)
    me.materials.clear(); me.materials.append(mat); me.materials.append(edge or mat)
    for p in me.polygons:
        flat = abs(p.normal.z) > 0.999
        p.material_index = 0 if flat else 1; p.use_smooth = not flat
    o = bpy.data.objects.new(name, me); o.location = (0, 0, top - thickness / 2); scene.collection.objects.link(o)
    return o


def box(r, grow=0): return X(r["x"] - grow), Y(r["y"] + r["h"] + grow), X(r["x"] + r["w"] + grow), Y(r["y"] - grow)


def hole(r, grow=0): return outline(*box(r, grow), (r["r"] + grow) / 100)


def lathe(name, profile, mats, at, n=192, knurl=(), depth=0.0):
    """Turned about z. `profile` is (radius, z, material of the ring to the next
    point); points listed in `knurl` alternate in radius, tooth by tooth."""
    v, f, mi = [], [], []
    for k, (r, z, _) in enumerate(profile):
        for i in range(n):
            rr = r - (depth if k in knurl and i % 2 else 0)
            a = 2 * math.pi * i / n; v.append((rr * math.cos(a), rr * math.sin(a), z))
    for k in range(len(profile) - 1):
        for i in range(n):
            j = (i + 1) % n
            f.append((k * n + i, k * n + j, (k + 1) * n + j, (k + 1) * n + i)); mi.append(profile[k][2])
    f.append(tuple((len(profile) - 1) * n + i for i in range(n))); mi.append(profile[-1][2])
    return obj(name, v, f, mats, mi, at, 28)


def bars(name, rects, z, height, bevel, mat):
    """Many little chamfered blocks in one mesh."""
    v, f = [], []
    for x0, y0, x1, y1 in rects:
        b = len(v)
        for zz, i in ((z, 0), (z + height - bevel, 0), (z + height, bevel)):
            v += [(x0 + i, y0 + i, zz), (x1 - i, y0 + i, zz), (x1 - i, y1 - i, zz), (x0 + i, y1 - i, zz)]
        for k in (0, 4):
            f += [(b + k + i, b + k + (i + 1) % 4, b + k + 4 + (i + 1) % 4, b + k + 4 + i) for i in range(4)]
        f.append((b + 8, b + 9, b + 10, b + 11))
    return obj(name, v, f, [mat])


# The front plate, its windows and pockets cut through it, over a milled floor.
slots = [outline(X(x - 17), Y(y + 11), X(x + 17), Y(y - 11), 0.109) for x, y in L["screws"]]
circle = lambda x, y, r, n=64: [(x + r * math.cos(2 * math.pi * i / n), y + r * math.sin(2 * math.pi * i / n)) for i in range(n)]
inside = lambda p, x, y: p["x"] < x < p["x"] + p["w"] and p["y"] < y < p["y"] + p["h"]
DEEP = 0.07


def floor_of(x, y): return next((p for p in L["pockets"] if inside(p, x, y)), None)


cuts = [(None, hole(w)) for w in L["windows"] if not floor_of(w["x"] + 1, w["y"] + 1)] + [(None, hole(p)) for p in L["pockets"]] + [(None, s) for s in slots]
cuts += [(floor_of(w["x"] + 1, w["y"] + 1), hole(w)) for w in L["windows"] if floor_of(w["x"] + 1, w["y"] + 1)]
cuts += [(floor_of(k["x"], k["y"]), outline(X(k["x"] - 1.6), Y(k["y"] + k["h"] + 1.6), X(k["x"] + k["w"] + 1.6), Y(k["y"] - 1.6), 0.052)) for k in L["keys"]]
cuts += [(floor_of(k["x"], k["y"]), circle(X(k["x"]), Y(k["y"]), k["r"] / 100 - 0.04, 48)) for k in L["knobs"]]
cuts += [(floor_of(l["x"], l["y"]), circle(X(l["x"]), Y(l["y"]), l["r"] / 100 + 0.02, 48)) for l in L["lamps"]]
slab("plate", outline(-W / 2, -H / 2, W / 2, H / 2, 0.05), [c for p, c in cuts if p is None], 0, 0.42, 0.022, PLATE, EDGE)
for p in L["pockets"]: slab("floor", hole(p, 3), [c for q, c in cuts if q is p], -DEEP, 0.1, 0.004, FLOOR, EDGE)
for p in slots: slab("slot", outline(min(a for a, _ in p) - .05, min(b for _, b in p) - .05, max(a for a, _ in p) + .05, max(b for _, b in p) + .05, 0.05), [], -0.3, 0.05, 0.002, VOID)
slab("back", outline(-W / 2 + .1, -H / 2 + .1, W / 2 - .1, H / 2 - .1, 0.05), [], -0.52, 0.05, 0.002, VOID)
level = lambda x, y: -DEEP if floor_of(x, y) else 0.0
quad = lambda r, z: [(r[0], r[1], z), (r[2], r[1], z), (r[2], r[3], z), (r[0], r[3], z)]

# The windows: a black frame in the cut out, the printed board, the glass.
for r in L["windows"]:
    z = level(r["x"] + 1, r["y"] + 1); small = r["h"] < 60
    slab("frame", hole(r, 0.6), [hole(r, -2 if small else -4.5)], z - 0.035, r["depth"] + 0.045, 0.010 if small else 0.014, BLACK)
    obj("board", quad(box(r), z - r["depth"]), [(0, 1, 2, 3)], [screen.m])
    obj("glass", quad(box(r), z - 0.055), [(0, 1, 2, 3)], [glass.m]).visible_shadow = False

LED = dict(amber=(1.0, 0.30, 0.022), orange=(1.0, 0.075, 0.003), red=(1.0, 0.016, 0.006), aqua=(0.02, 0.62, 0.50), green=(0.08, 0.80, 0.10),
           blue=(0.03, 0.28, 1.0), white=(1.0, 0.72, 0.42), coral=(1.0, 0.085, 0.035), ice=(0.42, 0.66, 0.85))
seg_z = lambda s: next(level(w["x"] + 1, w["y"] + 1) - w["depth"] for w in L["windows"] if inside(w, s["x"] + s["w"] / 2, s["y"] + s["h"] / 2))
groups = {}
for s in L["segments"]: groups.setdefault((s["colour"], s["on"], seg_z(s)), []).append((X(s["x"]), Y(s["y"] + s["h"]), X(s["x"] + s["w"]), Y(s["y"])))
for (colour, on, z), rects in groups.items():
    rgb = LED[colour]; thin = min(min(c - a, d - b) for a, b, c, d in rects)
    mat = glow(colour + " lit", rgb, 0.84 if thin > 0.07 else 0.74) if on else simple(colour + " dark", tuple(0.006 + 0.022 * c for c in rgb), 0, 0.45)
    bars("leds", rects, z, 0.03, min(0.008, thin / 4), mat)

# Meters: paper, the needle over it, and the cover the needle comes out of.
for n in L["needles"]:
    w = next(w for w in L["windows"] if inside(w, *n["cover"][:2]) or inside(w, n["cover"][0], n["cover"][1] - 4)); z = -w["depth"]
    x, y, ww, hh = n["face"]
    obj("paper", quad((X(x), Y(y + hh), X(x + ww), Y(y)), z + 0.004), [(0, 1, 2, 3)], [paper.m])
    if STATE == "mock":
        a = math.radians(-n["angle"]); t = 0.012; c0 = (X(n["cx"]), Y(n["cy"]), 0)
        o = obj("needle", [(-t, n["r0"] / 100, z + 0.085), (t, n["r0"] / 100, z + 0.085), (t * 0.45, n["r1"] / 100, z + 0.085), (-t * 0.45, n["r1"] / 100, z + 0.085)], [(0, 1, 2, 3)], [INLAY], None, c0)
        o.rotation_euler.z = a
    cx, cy, cr = X(n["cover"][0]), Y(n["cover"][1]), n["cover"][2] / 100
    half = [(cx + cr * math.cos(math.pi * i / 48), cy + cr * math.sin(math.pi * i / 48)) for i in range(49)]
    slab("cover", half, [], z + 0.12, 0.1, 0.018, simple("cover", (0.010, 0.010, 0.011), 0.0, 0.25))

# Knobs: a knurled skirt, a diamond cut line, a spun top with an inlaid pointer.
for k in L["knobs"]:
    r = k["r"] / 100; at = (X(k["x"]), Y(k["y"]), level(k["x"], k["y"])); big = k["r"] > 38
    teeth = round(k["r"] * (3.4 if big else 4.2)); h = 0.62 * r + 0.06
    b = 0.014 if big else 0.010
    profile = [(r * 0.97, 0.012, 0), (r, 0.03, 0), (r, 0.07, 0), (r * 0.985, 0.075, 1),
               (r * 0.955, 0.09, 1), (r * 0.865, h - 0.045, 1), (r * 0.85, h - 0.035, 2),
               (r * 0.85 - b, h - 0.004, 2), (r * 0.85 - 1.8 * b, h, 3), (r * 0.70, h - 0.002, 3), (r * 0.2, h - 0.016, 3), (r * 0.004, h - 0.017, 3)]
    mats, pointer = KNOBS[k["style"]]
    o = lathe("knob", profile, mats, at, teeth * 2, (4, 5), 0.013 if big else 0.010)
    a = math.radians(-k["angle"]); o.rotation_euler.z = a
    if STATE != "mock": continue
    w = 0.019 if big else 0.0135
    def strip(y0, y1, z0, z1, m):
        return obj("pointer", [(-w, y0, z0), (w, y0, z0), (w, y1, z1), (-w, y1, z1)], [(0, 1, 2, 3)], [m], None, at)
    strip(r * 0.30, r * 0.80, h + 0.001, h + 0.0025, pointer).rotation_euler.z = a
    strip(r * 0.872, r * 0.975, h - 0.040, 0.092, pointer if max(T["knobs"][k["style"]]["skirt"]) > 0.4 else WHITE).rotation_euler.z = a

# Keys: frosted caps, lit from inside.
for k in L["keys"]:
    m = Mat("key"); mask = m.print("caps"); z = level(k["x"], k["y"]); rgb = k["colour"]
    if k["on"]:
        m.set(Roughness=0.5, Specular_IOR_Level=0.25)
        m.mix("Base Color", mask, (*[0.35 * c for c in rgb], 1), (0.01, 0.008, 0.006, 1))
        g = m.node("ShaderNodeNewGeometry"); d = m.node("ShaderNodeVectorMath", operation="DISTANCE"); m.link(g.outputs["Position"], d.inputs[0])
        d.inputs[1].default_value = (X(k["x"] + k["w"] / 2), Y(k["y"] + k["h"] / 2), z + 0.05)
        f = m.node("ShaderNodeMapRange"); f.inputs[1].default_value, f.inputs[2].default_value = 0, k["w"] / 170
        f.inputs[3].default_value, f.inputs[4].default_value = 0.80, 0.60; m.link(d.outputs["Value"], f.inputs[0])
        m.mix("Emission Color", mask, (*rgb, 1), (0, 0, 0, 1)); m.link(f.outputs[0], m.b.inputs["Emission Strength"])
    else:
        off = T.get("cap", (0.022, 0.021, 0.021)); legend = T.get("legend", (0.80, 0.72, 0.58))
        m.set(Roughness=0.36)
        m.mix("Base Color", mask, (*off, 1), (*legend, 1)); m.mix("Metallic", mask, 0.6, 0.0, False)
        m.mix("Emission Color", mask, (0, 0, 0, 1), (*legend, 1)); m.set(Emission_Strength=0.10 if max(off) < 0.2 else 0.0)
    slab("key", outline(X(k["x"]), Y(k["y"] + k["h"]), X(k["x"] + k["w"]), Y(k["y"]), 0.04), [], z + (0.035 if k["on"] else 0.06), 0.3, 0.018, m.m)

# Toggles: a nut, a ball joint and a bat leaning up or down.
for t in L["toggles"]:
    x, y = X(t["x"]), Y(t["y"]); z = level(t["x"], t["y"])
    six = [(x + 0.185 * math.cos(math.radians(60 * i + 30)), y + 0.185 * math.sin(math.radians(60 * i + 30))) for i in range(6)]
    slab("nut", six, [], z + 0.065, 0.065, 0.010, CHROME)
    lathe("collar", [(0.135, 0.06, 0), (0.135, 0.125, 0), (0.120, 0.14, 0), (0.082, 0.14, 0), (0.080, 0.10, 1), (0.001, 0.10, 1)], [CHROME, VOID], (x, y, z), 64)
    bat = lathe("bat", [(0.045, 0.0, 0), (0.050, 0.10, 0), (0.066, 0.28, 0), (0.079, 0.38, 0), (0.077, 0.42, 0), (0.062, 0.452, 0), (0.032, 0.470, 0), (0.001, 0.474, 0)], [CHROME], (x, y, z + 0.08), 48)
    bat.rotation_euler.x = math.radians(-48 if t["up"] else 48)

# Lamps: a jewel, the power lamp's in a bezel.
for l in L["lamps"]:
    x, y, r = X(l["x"]), Y(l["y"]), l["r"] / 100; z = level(l["x"], l["y"])
    if l["bezel"]: lathe("bezel", [(r * 1.55, 0, 0), (r * 1.55, 0.03, 0), (r * 1.42, 0.042, 0), (r * 1.11, 0.042, 0), (r, 0.02, 0), (r, -0.1, 0)], [EDGE], (x, y, z), 96)
    else: lathe("bezel", [(r * 1.5, 0, 0), (r * 1.5, 0.012, 0), (r * 1.3, 0.022, 0), (r * 1.1, 0.02, 0), (r, -0.1, 0)], [BLACK], (x, y, z), 64)
    rgb = LED[l["colour"]] if isinstance(l["colour"], str) else l["colour"]
    lathe("jewel", [(r * math.cos(math.radians(t)), 0.012 + 0.6 * r * math.sin(math.radians(t)), 0) for t in range(0, 90, 6)],
          [glow("jewel", rgb, 1.0) if l["on"] else simple("jewel out", tuple(0.01 + 0.06 * c for c in rgb), 0, 0.15)], (x, y, z), 64)

# Rack screws: black socket heads on washers.
for i, (x, y) in enumerate(L["screws"]):
    lathe("washer", [(0.150, 0.0, 0), (0.150, 0.014, 0), (0.143, 0.020, 0), (0.001, 0.020, 0)], [BLACK], (X(x), Y(y), 0), 96)
    lathe("screw", [(0.112, 0.02, 0), (0.115, 0.03, 0), (0.115, 0.10, 0), (0.105, 0.115, 0), (0.062, 0.117, 0), (0.060, 0.112, 0), (0.0585, 0.05, 1), (0.001, 0.05, 1)],
          [STEEL, VOID], (X(x), Y(y), 0), 96)
    hexa = [(0.0585 * math.cos(math.radians(60 * j + 17 * i)), 0.0585 * math.sin(math.radians(60 * j + 17 * i)), 0.1185) for j in range(6)]
    obj("socket", hexa, [tuple(range(6))], [VOID], None, (X(x), Y(y), 0))


# ------------------------------------------------------------- light and camera

def softbox(name, at, size, power, colour=(1, 1, 1), look=(0, 0, 0)):
    l = bpy.data.lights.new(name, "AREA"); l.shape = "RECTANGLE"; l.size, l.size_y = size; l.energy = power * T.get("light", 1.0); l.color = colour
    o = bpy.data.objects.new(name, l); o.location = at; o.rotation_euler = (Vector(look) - Vector(at)).to_track_quat("-Z", "Y").to_euler()
    o.visible_camera = False; scene.collection.objects.link(o)


world = bpy.data.worlds.new("studio"); scene.world = world; world.use_nodes = True
bg = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND"); bg.inputs[0].default_value = (0.85, 0.92, 1.0, 1); bg.inputs[1].default_value = 0.16
softbox("key", (-5.5, 7.5, 9), (3.6, 2.2), 1150, (1, 0.965, 0.91), (-1, 0.8, 0))
softbox("fill", (7.5, 2.0, 10), (4, 6), 170, (0.92, 0.96, 1), (2, 0, 0))
softbox("strip", (0, -8.5, 6.5), (16, 0.9), 200, (1, 0.95, 0.88))
softbox("top", (-1, 1.0, 13), (13, 2.4), 400, (1, 0.98, 0.95), (0, 0.4, 0))

cam = bpy.data.cameras.new("camera"); eye = bpy.data.objects.new("camera", cam); scene.collection.objects.link(eye); scene.camera = eye
r = scene.render; r.resolution_x = WIDTH; r.resolution_y = round(WIDTH * H / W)
if VIEW != "front":
    bpy.data.lights["top"].energy *= 0.55
if VIEW == "front":
    cam.type = "ORTHO"; cam.ortho_scale = W; eye.location = (0, 0, 20)
else:
    at, target, lens, stop, aspect = dict(  # where from, at what
        hero=((-4.6, -15.5, 16.0), (0.05, -0.35, 0), 50, 11, 0.5),
        detail=(tuple(T.get("eye", (-6.5, -5.5, 5.0))), tuple(T.get("target", (-3.2, -0.2, 0))), 46, 9, 0.5625))[VIEW]
    eye.location = at; eye.rotation_euler = (Vector(target) - Vector(at)).to_track_quat("-Z", "Y").to_euler()
    cam.lens = lens; r.resolution_y = round(WIDTH * aspect)
    cam.dof.use_dof = True; cam.dof.focus_distance = (Vector(target) - Vector(at)).length; cam.dof.aperture_fstop = stop / 40
    # A dark table under it, catching a little light.
    slab("chassis", outline(-W / 2 + .25, -H / 2 + .2, W / 2 - .25, H / 2 - .2, 0.1), [], -0.42, 2.2, 0.03, BLACK)
    obj("table", [(-60, -60, -2.6), (60, -60, -2.6), (60, 60, -2.6), (-60, 60, -2.6)], [(0, 1, 2, 3)], [simple("table", (0.018, 0.016, 0.015), 0, 0.32)])

scene.render.engine = "CYCLES"
c = scene.cycles; c.device = "CPU"; c.samples = SAMPLES; c.use_adaptive_sampling = True; c.adaptive_threshold = 0.012
c.use_denoising = True; c.denoiser = "OPENIMAGEDENOISE"; c.max_bounces = 7; c.sample_clamp_indirect = 6; c.caustics_reflective = False
scene.view_settings.view_transform = "Khronos PBR Neutral"; scene.view_settings.exposure = arg("--exposure", 0.0)

# A little bloom round the lamps, as a lens gives.
tree = bpy.data.node_groups.new("bloom", "CompositorNodeTree"); scene.compositing_node_group = tree
tree.interface.new_socket("Image", in_out="OUTPUT", socket_type="NodeSocketColor")
r.compositor_device = "CPU"
layer, glare, out = (tree.nodes.new(k) for k in ("CompositorNodeRLayers", "CompositorNodeGlare", "NodeGroupOutput"))
scene.view_layers[0].use_pass_emit = True
for k, v in dict(Type="Bloom", Threshold=0.25, Smoothness=0.4, Strength=1.0, Saturation=1.0, Size=0.32).items(): glare.inputs[k].default_value = v
# Only what glows blooms, so the metal stays crisp and the blacks black.
add = tree.nodes.new("ShaderNodeMix"); add.data_type = "RGBA"; add.blend_type = "ADD"; add.inputs[0].default_value = 0.20
tree.links.new(layer.outputs["Emission"], glare.inputs["Image"]); tree.links.new(layer.outputs["Image"], add.inputs[6])
tree.links.new(glare.outputs["Glare"], add.inputs[7]); tree.links.new(add.outputs[2], out.inputs[0])

r.filepath = os.path.abspath(sys.argv[2]); r.image_settings.file_format = "PNG"; r.image_settings.color_depth = "8"
if "--blend" in sys.argv: bpy.ops.wm.save_as_mainfile(filepath=arg("--blend", ""))
bpy.ops.render.render(write_still=True)
