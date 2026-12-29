"""
The display's glass without the grids and titles printed on it, for when a view
is hidden and the other takes its place. Taken from the rendered plate: what is
printed is filled in from the glass around it. python glass.py (numpy, scipy, pillow)
"""
import json, os
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

HERE = os.path.dirname(os.path.abspath(__file__))
exec(open(os.path.join(HERE, "layout.py")).read().split("if __name__")[0])

plate = np.asarray(Image.open(os.path.join(HERE, "../resources/panel/plate_off.jpg"))).astype(float)
S = plate.shape[1] / W
x0, y0, w, h = GLASS["x"], GLASS["y"], GLASS["w"], GLASS["h"]
part = plate[round(y0 * S):round((y0 + h) * S), round(x0 * S):round((x0 + w) * S)]
known = np.ones(part.shape[:2])


def cover(ax, ay, bx, by, pad=1.6):
    known[max(0, int((ay - y0 - pad) * S)):int((by - y0 + pad) * S) + 1, max(0, int((ax - x0 - pad) * S)):int((bx - x0 + pad) * S) + 1] = 0


for v, columns, rows in ((WAVE, 8, 4), (CURVE, 4, 4)):
    for i in range(columns + 1): x = v["x"] + v["w"] * i / columns; cover(x, v["y"], x, v["y"] + v["h"])
    for i in range(rows + 1): y = v["y"] + v["h"] * i / rows; cover(v["x"], y, v["x"] + v["w"], y)
    cover(v["x"], SCREEN["y"] + 12, v["x"] + 72, SCREEN["y"] + 24)

out, todo = part * known[..., None], known == 0
for sigma in (3, 6, 12, 24):          # from the nearest glass that is clean
    weight = gaussian_filter(known, sigma)
    good = todo & (weight > 0.12)
    for c in range(3): out[..., c][good] = (gaussian_filter(part[..., c] * known, sigma)[good] / weight[good])
    todo &= ~good
assert not todo.any()
smooth = np.stack([gaussian_filter(out[..., c], 2.5) for c in range(3)], -1)
grain = np.random.default_rng(1).normal(0, 0.45, out.shape[:2])[..., None]   # keeps the gradient from banding
Image.fromarray(np.clip(np.round(smooth + grain), 0, 255).astype(np.uint8)).save(os.path.join(HERE, "../resources/panel/glass.jpg"), quality=95, subsampling=0)
