"""
Renders Crest's gold panel with Blender's Cycles.
python scene.py <out.png> [--view front|hero|meter|knobs] [--width 3280] [--samples 160] [--state mock|off|lit]
`off` and `lit` are the editor's two plates: every lamp out, every lamp on, and
without the pointers and readings, which the editor draws.
One scene unit is 100 of the editor's units; the plate's face is z = 0.
"""
import bpy, bmesh, json, math, os, sys
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
L = json.load(open(os.path.join(HERE, "layout.json")))
arg = lambda n, d: type(d)(sys.argv[sys.argv.index(n) + 1]) if n in sys.argv else d
VIEW, WIDTH, SAMPLES = arg("--view", "front"), arg("--width", 3280), arg("--samples", 160)
STATE = arg("--state", "mock")
if STATE != "mock":
    for s in L["segments"] + L["keys"]: s["on"] = STATE == "lit"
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
        i.image = bpy.data.images.load(os.path.join(HERE, "textures", file + ".png"), check_existing=True)
        if file not in ("light", "board"): i.image.colorspace_settings.name = "Non-Color"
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


GOLD, INK = (0.76, 0.555, 0.315, 1), (0.012, 0.010, 0.008, 1)


def anodised(name, colour, rough, brush, ink=True, aniso=0.0):
    """Anodised aluminium: a fine brushed grain, engraving filled with black."""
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
        m.mix("Base Color", mask, h.outputs[0], INK)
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


PLATE = anodised("plate", GOLD, 0.30, True, aniso=0.55)
FLOOR = anodised("pocket", (0.66, 0.475, 0.262, 1), 0.42, False)
EDGE = simple("diamond cut edge", (0.95, 0.74, 0.45), 1.0, 0.13)
BLACK = simple("black anodised", (0.012, 0.012, 0.013), 0.6, 0.38)
KNURL = simple("knurled black", (0.085, 0.083, 0.085), 0.95, 0.28)
TOP = spun("spun black", (0.050, 0.049, 0.050), 0.25, 0.16)
WHITE = simple("white inlay", (0.92, 0.90, 0.85), 0.0, 0.35, Emission_Color=(1, .96, .88, 1), Emission_Strength=0.12)
STEEL = simple("screw", (0.05, 0.048, 0.046), 0.9, 0.28)
VOID = simple("void", (0.002, 0.002, 0.002), 0.0, 0.8)

screen = Mat("screen").set(Base_Color=(0.0035, 0.0033, 0.0032, 1), Roughness=0.5)
screen.link(screen.print("light" if STATE == "mock" else "board"), screen.b.inputs["Emission Color"]); screen.set(Emission_Strength=0.95)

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
rad = lambda k, g: (k["r"] + g) / 100
slots = [outline(X(x - 17), Y(y + 11), X(x + 17), Y(y - 11), 0.109) for x, y in L["screws"]]
lampx, lampy = X(L["lamp"][0]), Y(L["lamp"][1])
circle = lambda x, y, r, n=64: [(x + r * math.cos(2 * math.pi * i / n), y + r * math.sin(2 * math.pi * i / n)) for i in range(n)]
key_holes = [outline(X(k["x"] - 1.6), Y(k["y"] + k["h"] + 1.6), X(k["x"] + k["w"] + 1.6), Y(k["y"] - 1.6), 0.052) for k in L["keys"]]
slab("plate", outline(-W / 2, -H / 2, W / 2, H / 2, 0.05),
     [hole(L["meter"]), hole(L["screen"])] + [hole(p) for p in L["pockets"].values()] + slots + key_holes + [circle(lampx, lampy, 0.095)],
     0, 0.42, 0.022, PLATE, EDGE)
for n, p in L["pockets"].items():
    slab("floor " + n, hole(p, 3), [circle(X(k["x"]), Y(k["y"]), rad(k, -4), 48) for k in L["knobs"]
                                    if p["x"] < k["x"] < p["x"] + p["w"]], -0.07, 0.1, 0.004, FLOOR, EDGE)
for p in slots: slab("slot", outline(min(a for a, _ in p) - .05, min(b for _, b in p) - .05, max(a for a, _ in p) + .05, max(b for _, b in p) + .05, 0.05), [], -0.3, 0.05, 0.002, VOID)
slab("back", outline(-W / 2 + .1, -H / 2 + .1, W / 2 - .1, H / 2 - .1, 0.05), [], -0.45, 0.05, 0.002, VOID)

# Two windows: a black frame in the cut out, the printed board, the glass.
for name in ("meter", "screen"):
    r = L[name]
    slab(name + " frame", hole(r, 0.6), [hole(r, -4.5)], -0.035, 0.16, 0.014, BLACK)
    x0, y0, x1, y1 = box(r); z = -0.115
    obj(name + " board", [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], [(0, 1, 2, 3)], [screen.m])
    z = -0.055
    obj(name + " glass", [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], [(0, 1, 2, 3)], [glass.m]).visible_shadow = False

# The meter's segments: diffusers standing proud of the board.
LED = dict(amber=(1.0, 0.30, 0.022), orange=(1.0, 0.075, 0.003), red=(1.0, 0.016, 0.006))
for colour, rgb in LED.items():
    for on in (True, False):
        for thin in (True, False):
            rects = [(X(s["x"]), Y(s["y"] + s["h"]), X(s["x"] + s["w"]), Y(s["y"])) for s in L["segments"]
                     if s["colour"] == colour and s["on"] == on and s["thin"] == thin]
            if rects:
                power = dict(amber=0.86, orange=0.84, red=0.86)[colour] * (0.8 if thin else 1)
                mat = glow(f"{colour} lit", rgb, power) if on else simple(f"{colour} dark", tuple(0.006 + 0.022 * c for c in rgb), 0, 0.45)
                bars(f"{colour} {on} {thin}", rects, -0.115, 0.03, 0.008, mat)

# Knobs: a knurled black skirt, a diamond cut gold line, a spun top with an inlaid pointer.
for k in L["knobs"]:
    r = k["r"] / 100; at = (X(k["x"]), Y(k["y"]), -0.07); big = k["r"] > 40
    teeth = round(k["r"] * (3.4 if big else 4.2)); h = 0.62 * r + 0.06
    b = 0.014 if big else 0.010
    profile = [(r * 0.97, 0.012, 0), (r, 0.03, 0), (r, 0.07, 0), (r * 0.985, 0.075, 1),
               (r * 0.955, 0.09, 1), (r * 0.865, h - 0.045, 1), (r * 0.85, h - 0.035, 2),
               (r * 0.85 - b, h - 0.004, 2), (r * 0.85 - 1.8 * b, h, 3), (r * 0.70, h - 0.002, 3), (r * 0.2, h - 0.016, 3), (r * 0.004, h - 0.017, 3)]
    o = lathe("knob " + k["id"], profile, [BLACK, KNURL, EDGE, TOP], at, teeth * 2, (4, 5), 0.013 if big else 0.010)
    if STATE != "mock": continue
    a = math.radians(-k["angle"]); o.rotation_euler.z = a
    w = 0.019 if big else 0.0135
    def strip(y0, y1, z0, z1):
        return obj("pointer", [(-w, y0, z0), (w, y0, z0), (w, y1, z1), (-w, y1, z1)], [(0, 1, 2, 3)], [WHITE], None, at)
    strip(r * 0.30, r * 0.80, h + 0.001, h + 0.0025).rotation_euler.z = a
    strip(r * 0.872, r * 0.975, h - 0.040, 0.092).rotation_euler.z = a

# Keys: frosted glass caps, lit from inside.
for k in L["keys"]:
    m = Mat("key"); mask = m.print("caps")
    if k["on"]:
        m.set(Roughness=0.5, Specular_IOR_Level=0.25)
        m.mix("Base Color", mask, (0.35, 0.12, 0.015, 1), (0.01, 0.006, 0.003, 1))
        # Brighter in the middle, where the lamp sits.
        g = m.node("ShaderNodeNewGeometry"); d = m.node("ShaderNodeVectorMath", operation="DISTANCE"); m.link(g.outputs["Position"], d.inputs[0])
        d.inputs[1].default_value = (X(k["x"] + k["w"] / 2), Y(k["y"] + k["h"] / 2), 0.05)
        f = m.node("ShaderNodeMapRange"); f.inputs[1].default_value, f.inputs[2].default_value = 0, k["w"] / 170
        f.inputs[3].default_value, f.inputs[4].default_value = 0.80, 0.60; m.link(d.outputs["Value"], f.inputs[0])
        m.mix("Emission Color", mask, (1.0, 0.29, 0.02, 1), (0, 0, 0, 1)); m.link(f.outputs[0], m.b.inputs["Emission Strength"])
    else:
        m.set(Roughness=0.36, Metallic=0.5)
        m.mix("Base Color", mask, (0.022, 0.021, 0.021, 1), (0.80, 0.72, 0.58, 1)); m.mix("Metallic", mask, 0.6, 0.0, False)
        m.mix("Emission Color", mask, (0, 0, 0, 1), (0.9, 0.75, 0.5, 1)); m.set(Emission_Strength=0.10)
    slab("key", outline(X(k["x"]), Y(k["y"] + k["h"]), X(k["x"] + k["w"]), Y(k["y"]), 0.04), [], 0.035 if k["on"] else 0.06, 0.3, 0.018, m.m)

# Rack screws: black socket heads on washers.
for i, (x, y) in enumerate(L["screws"]):
    lathe("washer", [(0.150, 0.0, 0), (0.150, 0.014, 0), (0.143, 0.020, 0), (0.001, 0.020, 0)], [BLACK], (X(x), Y(y), 0), 96)
    lathe("screw", [(0.112, 0.02, 0), (0.115, 0.03, 0), (0.115, 0.10, 0), (0.105, 0.115, 0), (0.062, 0.117, 0), (0.060, 0.112, 0), (0.0585, 0.05, 1), (0.001, 0.05, 1)],
          [STEEL, VOID], (X(x), Y(y), 0), 96)
    hexa = [(0.0585 * math.cos(math.radians(60 * j + 17 * i)), 0.0585 * math.sin(math.radians(60 * j + 17 * i)), 0.1185) for j in range(6)]
    obj("socket", hexa, [tuple(range(6))], [VOID], None, (X(x), Y(y), 0))

# The power lamp, a jewel in a gold bezel.
lathe("bezel", [(0.115, 0, 0), (0.115, 0.03, 0), (0.105, 0.042, 0), (0.082, 0.042, 0), (0.074, 0.02, 0), (0.074, -0.1, 0)], [EDGE], (lampx, lampy, 0), 96)
lathe("jewel", [(0.074 * math.cos(math.radians(t)), 0.012 + 0.045 * math.sin(math.radians(t)), 0) for t in range(0, 90, 6)], [simple("jewel out", (0.09, 0.018, 0.004), 0, 0.15) if STATE == "off" else glow("jewel", (1.0, 0.24, 0.015), 1.0)], (lampx, lampy, 0), 64)


# ------------------------------------------------------------- light and camera

def softbox(name, at, size, power, colour=(1, 1, 1), look=(0, 0, 0)):
    l = bpy.data.lights.new(name, "AREA"); l.shape = "RECTANGLE"; l.size, l.size_y = size; l.energy = power; l.color = colour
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
        meter=((5.6, -4.4, 5.6), (3.9, 1.0, 0), 46, 9, 0.5625),
        knobs=((-8.4, -4.6, 3.2), (-5.6, -1.05, 0), 48, 7, 0.5625))[VIEW]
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

r.filepath = os.path.abspath(sys.argv[1]); r.image_settings.file_format = "PNG"; r.image_settings.color_depth = "8"
if "--blend" in sys.argv: bpy.ops.wm.save_as_mainfile(filepath=arg("--blend", ""))
bpy.ops.render.render(write_still=True)
