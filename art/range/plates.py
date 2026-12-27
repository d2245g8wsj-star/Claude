"""
Renders the editors' plates: for each unit one picture with every lamp out and
one with every lamp on, as JPEGs in the plugin's resources/panel/.
python plates.py [name]...  (needs bpy, Pillow, node with playwright)
Of the lit picture only what can light up is kept; the rest is black.
"""
import json, os, subprocess, sys
from PIL import Image
import designs

HERE = os.path.dirname(os.path.abspath(__file__))
WIDTH, SAMPLES = 3280, dict(off=40, lit=28)


def target(name, state):
    base, white = name.replace("-white", ""), "white_" if "-white" in name else ""
    plugin = base.rstrip("2")
    return os.path.join(HERE, "../../plugins", plugin, "resources/panel", f"{white}{state}{'2' if base != plugin else ''}.jpg")


def lit_areas(L):
    """The editor's units; as the editor draws them, and a little over."""
    for k in L["keys"]: yield k["x"] - 4, k["y"] - 7, k["x"] + k["w"] + 4, k["y"] + k["h"] + 7
    for w in L["rows"]: yield w["x"] - 6, w["y"] - 6, w["x"] + w["w"] + 6, w["y"] + w["h"] + 6
    for l in L["lamps"]: yield l["x"] - 4 * l["r"], l["y"] - 4 * l["r"], l["x"] + 4 * l["r"], l["y"] + 4 * l["r"]
    for t in L["toggles"]: yield t["x"] - 34, t["y"] - 60, t["x"] + 78, t["y"] + 94


for name in sys.argv[1:] or designs.ALL:
    designs.ALL[name]().save()
    subprocess.run(["node", "prints.js", "--plates", name], cwd=HERE, check=True)
    L = json.load(open(os.path.join(HERE, "out", name, "layout.json")))
    for state in ("off", "lit"):
        png = os.path.join(HERE, "out", name, state + ".png")
        subprocess.run([sys.executable, "-W", "ignore", "scene.py", name, png, "--state", state, "--width", str(WIDTH), "--samples", str(SAMPLES[state])], cwd=HERE, check=True, stdout=subprocess.DEVNULL)
        image = Image.open(png).convert("RGB")
        if state == "lit":
            kept = Image.new("RGB", image.size); s = WIDTH / L["W"]
            for x0, y0, x1, y1 in lit_areas(L):
                box = [max(0, int(x0 * s) // 16 * 16), max(0, int(y0 * s) // 16 * 16), min(image.width, -(-int(x1 * s) // 16) * 16), min(image.height, -(-int(y1 * s) // 16) * 16)]
                kept.paste(image.crop(box), box[:2])
            image = kept
        out = target(name, state); os.makedirs(os.path.dirname(out), exist_ok=True)
        image.save(out, quality=90, subsampling=0, optimize=True)
        print(os.path.relpath(out, HERE), os.path.getsize(out) // 1024, "KB", flush=True)
