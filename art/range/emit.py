"""
Writes src/gui/Layout.h of each plugin from its designs: where everything that
moves or lights up sits on the rendered plates. python emit.py [plugin]...
"""
import json, os, sys
import designs

HERE = os.path.dirname(os.path.abspath(__file__))
n = lambda v: (f"{v:.2f}".rstrip("0").rstrip(".") or "0").replace("-0", "0" if abs(v) < .005 else "-0")
f = lambda v: (lambda t: t + ("f" if "." in t else ".0f"))(n(v))
fs = lambda *v: ", ".join(f(x) for x in v)
q = lambda t: '"' + t + '"'
flag = lambda b: "true" if b else "false"
box = lambda d: "{ " + fs(d["x"], d["y"], d["w"], d["h"]) + " }"
argb = lambda c: "0xff" + c.lstrip("#")


def group(lines): return "{\n" + "".join(f"            {{ {l} }},\n" for l in lines) + "        }" if lines else "{}"


def unit(function, L):
    T = L["theme"]
    parts = [
        group([f'{q(i)}, {fs(k["x"], k["y"], k["r"], k["sweep"])}' for k in L["knobs"] for i in k["ids"]]),
        group([f'{q(k["id"])}, {k["choice"]}, {k["rest"]}, {box(k)}' for k in L["keys"]]),
        group([f'{q(t["id"])}, {fs(t["x"], t["y"])}' for t in L["toggles"]]),
        group([f'{q(l["id"])}, {fs(l["x"], l["y"], l["r"])}' for l in L["lamps"]]),
        group([f'{q(r["id"])}, {box(r)}, {r["n"]}, {flag(r["vertical"])}, {flag(r["reverse"])}' for r in L["rows"]]),
        group([f'{q(t["id"])}, {fs(t["x"], t["y"], t["size"])}, \'{t["align"][0]}\', {argb(t["colour"])}' for t in L["figures"]]),
        group([f'{q(m["id"])}, {fs(m["cx"], m["cy"], m["r0"], m["r1"], m["span"])}, {{ {fs(*m["face"])} }}, {fs(m["cover"][1], m["cover"][2])},\n              {{ '
               + ", ".join(f"{{ {fs(u, v)} }}" for u, v in m["marks"]) + " }" for m in L["needles"]]),
        group([f'{q(k)}, {{ {fs(*b)} }}' for k, b in L["places"].items()])]
    dark = L["theme"]["knobs"]["main"].get("dark", False)
    return (f"inline const indiewave::rendered::Unit& {function}()\n{{\n    static const indiewave::rendered::Unit unit {{\n        {L['W']}, {L['H']},\n"
            f"        {{ {argb(T['warm'])}, {argb(T['amber'])}, {argb(T['dim'])}, {argb(T['red'])}, {flag(dark)} }},\n        " + ",\n        ".join(parts) + "\n    };\n    return unit;\n}\n")


for plugin in sys.argv[1:] or [k for k in designs.ALL if not k.endswith("2") and "-" not in k]:
    text = f'#pragma once\n\n#include "indiewave/rendered/Layout.h"\n\n/** Written by art/range/emit.py from designs.py; do not edit. */\nnamespace {plugin}::layout\n{{\n\n'
    for name, function in ((plugin, "first"), (plugin + "2", "second")):
        if name in designs.ALL:
            p = designs.ALL[name](); text += unit(function, json.loads(json.dumps(p.__dict__))) + "\n"
    out = os.path.join(HERE, "../../plugins", plugin, "src/gui"); os.makedirs(out, exist_ok=True)
    open(os.path.join(out, "Layout.h"), "w").write(text + "} // namespace " + plugin + "::layout\n")
