"""
The typeface of the figures the editor draws itself: Archivo at the weight and
width of the printed ones, with figures of one width so readings do not jitter.
python figures.py (needs fonttools and brotli)
"""
import os
from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

HERE = os.path.dirname(os.path.abspath(__file__))
font = instancer.instantiateVariableFont(TTFont(os.path.join(HERE, "fonts/Archivo.woff2")), dict(wght=600, wdth=112.5))
gsub = font["GSUB"].table
tabular = {}
for record in gsub.FeatureList.FeatureRecord:
    if record.FeatureTag == "tnum":
        for i in record.Feature.LookupListIndex:
            for t in gsub.LookupList.Lookup[i].SubTable: tabular.update(getattr(t, "ExtSubTable", t).mapping)
for table in font["cmap"].tables:
    for code in range(0x30, 0x3a): table.cmap[code] = tabular.get(table.cmap[code], table.cmap[code])
s = subset.Subsetter(subset.Options(layout_features=["kern"], name_IDs=["*"], hinting=False))
s.populate(unicodes=list(range(0x20, 0x7f)) + [0xb7, 0x2212, 0x221e]); s.subset(font)
for n in font["name"].names:
    if n.nameID in (1, 4, 16): n.string = "Crest Figures"
    if n.nameID == 6: n.string = "CrestFigures"
font.flavor = None
font.save(os.path.join(HERE, "../resources/panel/figures.ttf"))
