# 1:1 drilling template (A4, PDF and SVG) for the top face and the back wall,
# with every hole measured from the edges.
# usage: python template.py out_dir
# Print at 100 % ("actual size", no scaling) and check the 50 mm bar first.
import math
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.patches import Circle, FancyBboxPatch, Rectangle  # noqa: E402

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from layout import *  # noqa: E402,F403

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
PAGE_W, PAGE_H = 210.0, 297.0
fig = plt.figure(figsize=(PAGE_W / 25.4, PAGE_H / 25.4))
ax = fig.add_axes([0, 0, 1, 1])
ax.set_xlim(0, PAGE_W)
ax.set_ylim(0, PAGE_H)
ax.set_aspect("equal")
ax.axis("off")
LW = 0.35  # pt


def rounded(x, y, w, h, r, **kw):
    ax.add_patch(FancyBboxPatch((x + r, y + r), w - 2 * r, h - 2 * r,
                                boxstyle=f"round,pad={r}", fill=False, lw=LW, **kw))


def hole(cx, cy, d, text):
    ax.add_patch(Circle((cx, cy), d / 2, fill=False, lw=LW))
    ax.plot([cx - d / 2 - 2, cx + d / 2 + 2], [cy, cy], lw=0.2, color="k")
    ax.plot([cx, cx], [cy - d / 2 - 2, cy + d / 2 + 2], lw=0.2, color="k")
    ax.text(cx, cy - d / 2 - 2.6, text, ha="center", va="top", fontsize=5.5)


def text(x, y, s, size=7, **kw):
    ax.text(x, y, s, fontsize=size, va="top", **kw)


# ---- top face, seen from above (player at the bottom)
ox, oy = (PAGE_W - BOX_W) / 2, PAGE_H - 22 - BOX_D  # lower left corner of the face
cx0, cy0 = ox + BOX_W / 2, oy + BOX_D / 2
text(ox, PAGE_H - 8, "Infinity Drone – drilling template, top face (seen from above, jacks at the top)", 8, weight="bold")
text(ox, PAGE_H - 13, "Box 145 x 121 x 39.5 mm (1590XX size). Print at 100 %. Centre-punch, pilot-drill 3 mm, then step-drill.", 6.5)
rounded(ox, oy, BOX_W, BOX_D, CORNER_R)
ax.plot([cx0, cx0], [oy, oy + BOX_D], lw=0.15, ls=(0, (6, 3)), color="0.5")
ax.plot([ox, ox + BOX_W], [cy0, cy0], lw=0.15, ls=(0, (6, 3)), color="0.5")

rows = []
for name, x, y, what in SWITCHES:
    hole(cx0 + x, cy0 + y, SWITCH_HOLE, f"{name} Ø{SWITCH_HOLE:g}")
    rows.append((f"{name} ({what})", f"Ø {SWITCH_HOLE:g}", BOX_W / 2 + x, BOX_D / 2 - y))
hole(cx0 + KNOB_X, cy0 + KNOB_Y, KNOB_HOLE, f"VOLUME Ø{KNOB_HOLE:g}")
rows.append(("Volume pot", f"Ø {KNOB_HOLE:g}", BOX_W / 2 + KNOB_X, BOX_D / 2 - KNOB_Y))

ww, wh = DISPLAY_WIN
dx, dy = cx0 + DISPLAY_X - ww / 2, cy0 + DISPLAY_Y - wh / 2
rounded(dx, dy, ww, wh, DISPLAY_WIN_R)
mw, mh = DISPLAY_MODULE
ax.add_patch(Rectangle((cx0 + DISPLAY_X - mw / 2, cy0 + DISPLAY_Y - mh / 2), mw, mh,
                       fill=False, lw=0.2, ls=(0, (2, 2)), color="0.4"))
ax.text(cx0 + DISPLAY_X, cy0 + DISPLAY_Y, f"display window\n{ww:g} x {wh:g}, corners r {DISPLAY_WIN_R:g}\n"
        f"(dashed: module {mw:g} x {mh:g}, inside)", ha="center", va="center", fontsize=5.5)
rows.append(("Display window (centre)", f"{ww:g} x {wh:g}", BOX_W / 2 + DISPLAY_X, BOX_D / 2 - DISPLAY_Y))

# ---- back wall, seen from behind (outside)
bx, by = ox, oy - 30 - BOX_H
text(bx, by + BOX_H + 9, "Back wall (seen from behind, top face at the top). Lid side at the bottom.", 7, weight="bold")
rounded(bx, by, BOX_W, BOX_H, 1.5)
ax.plot([bx, bx + BOX_W], [by + LID_H, by + LID_H], lw=0.2, ls=(0, (3, 2)), color="0.4")
ax.text(bx + BOX_W - 1, by + LID_H + 0.6, "lid", ha="right", va="bottom", fontsize=5, color="0.4")
for name, x, z, h in BACK:
    hx = bx + BOX_W / 2 - x  # mirrored: seen from behind
    hy = by + BOX_H - z
    if isinstance(h, tuple):
        w, hh = h
        rounded(hx - w / 2, hy - hh / 2, w, hh, 1.2)
        ax.text(hx, hy - hh / 2 - 2.6, f"{name} {w:g} x {hh:g}", ha="center", va="top", fontsize=5.5)
        size = f"{w:g} x {hh:g}"
    else:
        hole(hx, hy, h, f"{name} Ø{h:g}")
        size = f"Ø {h:g}"
    rows.append((f"Back: {name}", size, BOX_W / 2 - x, z))

# ---- table: positions from the edges
ty = by - 12
text(ox, ty, "Hole centres, measured from the edges", 7, weight="bold")
text(ox, ty - 4.5, "top face: from the LEFT edge / from the BACK (jack) edge;   back wall: from the LEFT edge seen from behind / down from the top face", 5.8)
ty -= 10
for i, (name, size, a, b) in enumerate(rows):
    y = ty - i * 4.2
    text(ox, y, name, 6.2)
    text(ox + 62, y, size, 6.2)
    text(ox + 88, y, f"{a:6.1f} mm", 6.2, family="monospace")
    text(ox + 112, y, f"{b:6.1f} mm", 6.2, family="monospace")

# ---- scale check
sy = 12
ax.plot([ox, ox + 50], [sy, sy], lw=0.8, color="k")
for xx in (ox, ox + 50):
    ax.plot([xx, xx], [sy - 2, sy + 2], lw=0.8, color="k")
ax.text(ox + 55, sy, "50 mm – measure this before drilling", va="center", fontsize=6.5)
ax.text(ox + BOX_W, 6, "Check all sizes against your parts (switches, jacks, display) before drilling.",
        ha="right", fontsize=5.5, color="0.3")

fig.savefig(os.path.join(out, "drilling_template.pdf"))
fig.savefig(os.path.join(out, "drilling_template.svg"))
fig.savefig(os.path.join(out, "drilling_template.png"), dpi=150)
