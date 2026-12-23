# Renders the pictures of the virtual pedal from the 3D model in
# hardware/enclosure:
#   blender -b -P render.py -- <hardware/enclosure folder> <out folder>
# Writes pedal.webp (switches up), one small pressed-<switch>.webp per switch
# (held down) and geometry.json (where everything is in the picture, 0..1).
# The display is left dark and the knob has no pointer: the page draws both.
import json
import math
import os
import sys
import tempfile

import bmesh
import bpy
import numpy as np
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

enclosure, out = (os.path.abspath(p) for p in sys.argv[sys.argv.index("--") + 1:][:2])
os.makedirs(out, exist_ok=True)
sys.path.insert(0, enclosure)
import layout as L  # noqa: E402

L.TITLE = "LOOM"
WIDTH, HEIGHT = 1600, 1340
TRAVEL = 2.2  # mm a switch moves down

# a black picture for the model's display
dark = bpy.data.images.new("dark", 8, 4)
dark_path = os.path.join(tempfile.mkdtemp(), "dark.png")  # Blender clears its own temp folder
dark.filepath_raw, dark.file_format = dark_path, "PNG"
dark.save()

# build the model with its own script, but stop before it renders and exports
model = os.path.join(enclosure, "model.py")
source, marker, _ = open(model).read().partition("for fname, (cam, (rx, ry)) in cams.items():")
assert marker, "model.py has changed: render loop not found"
sys.argv = ["blender", "--", out, dark_path]
m = {"__file__": model, "__name__": "model"}
exec(compile(source, model, "exec"), m)
S, TOP, scene = m["S"], m["TOP"], bpy.context.scene

bpy.data.objects.remove(bpy.data.objects["pointer"])
bpy.data.objects["label LOOM"].data.offset = 0.0  # the bold outline would fill the M
# The bevel leaves a tiny folded triangle in one corner of the flat top, which
# shows as a faint line. Fill the top again, cleanly, with normals straight up.
body = bpy.data.objects["enclosure"].data
bm = bmesh.new()
bm.from_mesh(body)
top = [f for f in bm.faces if all(abs(v.co.z - TOP * S) < 1e-6 for v in f.verts)]
bmesh.ops.delete(bm, geom=top, context="FACES")
rim = [v for v in bm.verts if v.is_boundary and abs(v.co.z - TOP * S) < 1e-6]
bmesh.ops.remove_doubles(bm, verts=rim, dist=0.2 * S)
rim = [e for e in bm.edges if e.is_boundary and all(abs(v.co.z - TOP * S) < 1e-6 for v in e.verts)]
bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=rim, normal=(0, 0, 1))
bm.to_mesh(body)
bm.free()
normals = [tuple(n.vector) for n in body.corner_normals]
for poly in body.polygons:
    if poly.normal.z > 0.999:
        for i in poly.loop_indices:
            normals[i] = (0.0, 0.0, 1.0)
body.normals_split_custom_set(normals)
# transparent background, only the shadow of the ground stays
bpy.data.objects["ground"].is_shadow_catcher = True
scene.render.film_transparent = True

cam = m["camera"]("web", (0.0, -0.262, 0.60), (0.0, -0.002, 0.018), lens=122)
scene.camera = cam
scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
scene.render.image_settings.file_format = "WEBP"
scene.render.image_settings.quality = 88
scene.render.image_settings.color_mode = "RGBA"
bpy.context.view_layer.update()


def at(x, y, z):  # mm in the model -> 0..1 in the picture, from the top left
    p = world_to_camera_view(scene, cam, Vector((x * S, y * S, z * S)))
    return [round(p.x, 5), round(1.0 - p.y, 5)]


def quad(x, y, w, h, z):  # top left, top right, bottom right, bottom left
    return [at(x + sx * w / 2, y + sy * h / 2, z) for sx, sy in ((-1, 1), (1, 1), (1, -1), (-1, -1))]


def box(x, y, r, z0, z1):  # left, top, width, height around a cylinder
    pts = [at(x + r * math.cos(a), y + r * math.sin(a), z)
           for z in (z0, z1) for a in (i * math.pi / 16 for i in range(32))]
    xs, ys = [p[0] for p in pts], [p[1] for p in pts]
    return [round(v, 5) for v in (min(xs), min(ys), max(xs) - min(xs), max(ys) - min(ys))]


geometry = {
    "width": WIDTH,
    "height": HEIGHT,
    "display": quad(L.DISPLAY_X, L.DISPLAY_Y, *L.DISPLAY_ACTIVE, m["floor"] + 0.06),
    "knobTop": quad(L.KNOB_X, L.KNOB_Y, L.KNOB_D, L.KNOB_D, TOP + 1.2 + L.KNOB_H),
    "knob": box(L.KNOB_X, L.KNOB_Y, L.KNOB_D / 2, TOP, TOP + 1.2 + L.KNOB_H),
    "switches": {name.lower().replace(" ", "-"): box(x, y, 11.0, TOP, TOP + 14.0) for name, x, y, _ in L.SWITCHES},
}


def shoot(name):
    scene.render.filepath = os.path.join(out, name + ".webp")
    bpy.ops.render.render(write_still=True)


def fade_shadow(name):
    """Let the shadow run out towards the edges of the picture instead of being cut off."""
    path = os.path.join(out, name + ".webp")
    img = bpy.data.images.load(path)
    px = np.empty(WIDTH * HEIGHT * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(HEIGHT, WIDTH, 4)
    x = np.minimum(np.arange(WIDTH), np.arange(WIDTH)[::-1]) / 130
    y = np.minimum(np.arange(HEIGHT), np.arange(HEIGHT)[::-1]) / 130
    x, y = (t * t * (3 - 2 * t) for t in (np.clip(x, 0, 1), np.clip(y, 0, 1)))
    shadow = px[..., :3].max(axis=2) < 0.02  # the ground: black, partly transparent
    shadow &= px[..., 3] < 0.97
    px[..., 3] = np.where(shadow, px[..., 3] * np.outer(y, x), px[..., 3])
    img.pixels.foreach_set(px.ravel())
    img.filepath_raw, img.file_format = path, "WEBP"
    img.save(quality=88)


shoot("pedal")
fade_shadow("pedal")
for o in scene.objects:
    if o.name.startswith("actuator"):
        o.location.z -= TRAVEL * S
r = scene.render
r.use_border = r.use_crop_to_border = True
for name, b in geometry["switches"].items():
    # whole pixels, so that the small picture lies exactly on the big one
    x0, y0 = round(b[0] * WIDTH), round(b[1] * HEIGHT)
    x1, y1 = round((b[0] + b[2]) * WIDTH), round((b[1] + b[3]) * HEIGHT)
    r.border_min_x, r.border_max_x = x0 / WIDTH, x1 / WIDTH
    r.border_min_y, r.border_max_y = 1 - y1 / HEIGHT, 1 - y0 / HEIGHT
    b[:] = [round(v, 6) for v in (x0 / WIDTH, y0 / HEIGHT, (x1 - x0) / WIDTH, (y1 - y0) / HEIGHT)]
    shoot("pressed-" + name)
json.dump(geometry, open(os.path.join(out, "geometry.json"), "w"), indent=1)
