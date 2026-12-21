# 3D model of the pedal, built and rendered in Blender:
#   blender -b -P model.py -- <out_dir> <display_texture.png>
# Writes pedal.blend, pedal.glb and three renders (front, top, back) to out_dir.
# The layout (all positions and sizes) comes from layout.py.
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from layout import *  # noqa: E402,F403

argv = sys.argv[sys.argv.index("--") + 1:]
OUT = os.path.abspath(argv[0])
TEXTURE = os.path.abspath(argv[1])
os.makedirs(OUT, exist_ok=True)

S = 0.001  # model in mm, Blender in metres
TOP = BOX_H

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


# ---------------------------------------------------------------- materials
def material(name, color, metal=0.0, rough=0.5, bump=0.0, coat=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*color, 1.0)
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = rough
    b.inputs["Coat Weight"].default_value = coat
    if bump > 0.0:  # fine cast / sandblasted texture
        tex = nt.nodes.new("ShaderNodeTexNoise")
        tex.inputs["Scale"].default_value = 900.0
        tex.inputs["Detail"].default_value = 8.0
        bn = nt.nodes.new("ShaderNodeBump")
        bn.inputs["Strength"].default_value = bump
        bn.inputs["Distance"].default_value = 0.0002
        nt.links.new(tex.outputs["Fac"], bn.inputs["Height"])
        nt.links.new(bn.outputs["Normal"], b.inputs["Normal"])
    return m


ALU = material("cast aluminium", (0.78, 0.78, 0.77), metal=1.0, rough=0.5, bump=0.5)
CHROME = material("chrome", (0.9, 0.9, 0.9), metal=1.0, rough=0.12)
STEEL = material("steel", (0.62, 0.62, 0.62), metal=1.0, rough=0.3)
BLACK = material("black plastic", (0.015, 0.015, 0.015), rough=0.45)
PRINT = material("print", (0.02, 0.02, 0.025), rough=0.6)
WHITE = material("white print", (0.9, 0.9, 0.9), rough=0.5)
GLASS = material("display glass", (0.003, 0.003, 0.004), rough=0.05, coat=1.0)
HOLE = material("dark", (0.004, 0.004, 0.004), rough=0.8)
GROUND = material("ground", (0.55, 0.55, 0.56), rough=0.9)

OLED = bpy.data.materials.new("oled")
OLED.use_nodes = True
nt = OLED.node_tree
nt.nodes.remove(nt.nodes["Principled BSDF"])
img = nt.nodes.new("ShaderNodeTexImage")
img.image = bpy.data.images.load(TEXTURE)
img.interpolation = "Closest"
em = nt.nodes.new("ShaderNodeEmission")
em.inputs["Strength"].default_value = 2.2
nt.links.new(img.outputs["Color"], em.inputs["Color"])
nt.links.new(em.outputs["Emission"], nt.nodes["Material Output"].inputs["Surface"])


# ---------------------------------------------------------------- geometry
def link(obj, mat=None):
    bpy.context.collection.objects.link(obj)
    if mat is not None:
        obj.data.materials.append(mat)
    return obj


def rrect(w, h, r, seg=10):
    pts = []
    cx, cy = w / 2 - r, h / 2 - r
    for sx, sy, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        for i in range(seg + 1):
            a = math.radians(a0 + 90.0 * i / seg)
            pts.append((sx * cx + r * math.cos(a), sy * cy + r * math.sin(a)))
    return pts


def circle(r, n=48):
    return [(r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n)) for i in range(n)]


def prism(name, pts, z0, z1, mat=None, x=0.0, y=0.0, smooth=0.0):
    """Extrude a 2D outline (mm) from z0 to z1 (mm)."""
    me = bpy.data.meshes.new(name)
    bm = bmesh.new()
    lo = [bm.verts.new(((x + px) * S, (y + py) * S, z0 * S)) for px, py in pts]
    hi = [bm.verts.new(((x + px) * S, (y + py) * S, z1 * S)) for px, py in pts]
    n = len(pts)
    bm.faces.new(list(reversed(lo)))
    bm.faces.new(hi)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((lo[i], lo[j], hi[j], hi[i]))
    bm.to_mesh(me)
    bm.free()
    obj = link(bpy.data.objects.new(name, me), mat)
    if smooth > 0.0:
        sharp_edges(obj, smooth)
    return obj


def sharp_edges(obj, angle=math.radians(35)):
    for p in obj.data.polygons:
        p.use_smooth = True
    obj.data.set_sharp_from_angle(angle=angle)


def bevel(obj, width_mm, segments=3, angle=50, harden=False):
    if harden:  # flat faces stay flat next to smooth rounded edges
        for p in obj.data.polygons:
            p.use_smooth = True
    m = obj.modifiers.new("bevel", "BEVEL")
    m.harden_normals = harden
    m.width = width_mm * S
    m.segments = segments
    m.limit_method = "ANGLE"
    m.angle_limit = math.radians(angle)
    apply(obj, m)


def apply(obj, mod):
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=mod.name)


def cut(obj, cutter):
    m = obj.modifiers.new("cut", "BOOLEAN")
    m.operation = "DIFFERENCE"
    m.solver = "EXACT"
    m.object = cutter
    apply(obj, m)
    bpy.data.objects.remove(cutter)


def label(text, x, y, z, size, mat=PRINT, rot=(0, 0, 0), bold=True):
    cu = bpy.data.curves.new(text, "FONT")
    cu.body = text
    cu.size = size * S
    cu.align_x = "CENTER"
    cu.align_y = "CENTER"
    cu.extrude = 0.0
    if bold:
        cu.offset = 0.012 * size * S  # a little bolder, like screen print
    obj = link(bpy.data.objects.new("label " + text, cu), mat)
    obj.location = (x * S, y * S, z * S)
    obj.rotation_euler = rot
    return obj


# box: body (upside down, lid underneath) and lid with a fine gap
body = prism("enclosure", rrect(BOX_W, BOX_D, CORNER_R, 12), LID_H, TOP, ALU)
lid = prism("lid", rrect(BOX_W, BOX_D, CORNER_R, 12), 0.0, LID_H - 0.35, ALU)
bevel(lid, 1.0, 3, 50, harden=True)
gap = prism("lid gap", rrect(BOX_W - 1.2, BOX_D - 1.2, CORNER_R - 0.6, 12), LID_H - 0.6, LID_H + 0.4, HOLE)

# display window
win = prism("win", rrect(*DISPLAY_WIN, DISPLAY_WIN_R, 6), TOP - WALL - 0.6, TOP + 1.0,
            x=DISPLAY_X, y=DISPLAY_Y)
cut(body, win)
floor = TOP - WALL - 0.6
prism("display glass", rrect(*DISPLAY_GLASS, 0.5, 2), floor - 0.6, floor + 0.05, GLASS,
      x=DISPLAY_X, y=DISPLAY_Y)
me = bpy.data.meshes.new("oled")
aw, ah = DISPLAY_ACTIVE
me.from_pydata([((DISPLAY_X + sx * aw / 2) * S, (DISPLAY_Y + sy * ah / 2) * S, (floor + 0.06) * S)
                for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))], [], [(0, 1, 2, 3)])
me.uv_layers.new().data.foreach_set("uv", (0, 0, 1, 0, 1, 1, 0, 1))
link(bpy.data.objects.new("oled pixels", me), OLED)

# USB slot in the back wall
uw, uh = BACK[2][3]
ux, uz = BACK[2][1], BACK[2][2]
usb = prism("usb cut", rrect(uw, uh, 1.2, 4), -WALL - 1, 1.0, x=0, y=0)
usb.rotation_euler = (math.radians(-90), 0, 0)
usb.location = (ux * S, (BOX_D / 2) * S, (TOP - uz) * S)
bpy.context.view_layer.update()
bpy.context.view_layer.objects.active = usb
usb.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True)
cut(body, usb)
bevel(body, 2.0, 5, 50, harden=True)
wn = body.modifiers.new("normals", "WEIGHTED_NORMAL")  # no shading streaks on the big flat top
wn.mode = "FACE_AREA"
wn.keep_sharp = True
apply(body, wn)

# ---------------------------------------------------------------- parts
def hexagon(across_flats):
    r = across_flats / math.sqrt(3)
    return [(r * math.cos(math.radians(30 + 60 * i)), r * math.sin(math.radians(30 + 60 * i))) for i in range(6)]


def footswitch(x, y):
    prism("washer", circle(9.0, 48), TOP, TOP + 0.8, STEEL, x, y, smooth=0.6)
    nut = prism("nut", hexagon(14.0), TOP + 0.8, TOP + 3.8, CHROME, x, y)
    bevel(nut, 0.4, 2, 40)
    prism("bushing", circle(6.0, 48), TOP + 3.8, TOP + 8.0, STEEL, x, y, smooth=0.6)
    prism("thread ring", circle(6.2, 48), TOP + 4.6, TOP + 5.0, STEEL, x, y, smooth=0.6)
    prism("thread ring", circle(6.2, 48), TOP + 5.8, TOP + 6.2, STEEL, x, y, smooth=0.6)
    cap = prism("actuator", circle(5.0, 48), TOP + 8.0, TOP + 12.5, CHROME, x, y, smooth=0.6)
    bevel(cap, 1.4, 5, 60)


def knob(x, y):
    prism("pot washer", circle(7.0, 48), TOP, TOP + 0.6, STEEL, x, y, smooth=0.6)
    ribs = []
    n = 36
    for i in range(2 * n):
        r = KNOB_D / 2 if i % 2 == 0 else KNOB_D / 2 - 0.55
        a = math.pi * i / n
        ribs.append((r * math.cos(a), r * math.sin(a)))
    k = prism("knob", ribs, TOP + 1.2, TOP + 1.2 + KNOB_H * 0.72, BLACK, x, y)
    top = prism("knob top", circle(KNOB_D / 2 - 0.3, 64), TOP + 1.2 + KNOB_H * 0.72, TOP + 1.2 + KNOB_H, BLACK, x, y)
    bevel(top, 2.5, 6, 30)
    sharp_edges(top)
    sharp_edges(k, math.radians(80))
    # pointer line
    prism("pointer", [(-0.6, 2.0), (0.6, 2.0), (0.6, KNOB_D / 2 - 3.2), (-0.6, KNOB_D / 2 - 3.2)],
          TOP + 1.2 + KNOB_H - 0.02, TOP + 1.2 + KNOB_H + 0.05, WHITE, x, y)
    # scale dots
    for i in range(11):
        a = math.radians(-135 + 27 * i) + math.pi / 2
        r = KNOB_D / 2 + 2.6
        prism("dot", circle(0.45 if i % 5 else 0.7, 12), TOP, TOP + 0.03, PRINT,
              x + r * math.cos(a), y + r * math.sin(a))


def back_jack(name, x, z, kind):
    # parts on the back wall: built facing +z, then turned to face +y
    objs = []
    if kind == "jack":
        objs.append(prism(name + " washer", circle(7.5, 40), 0, 0.8, STEEL, smooth=0.6))
        n = prism(name + " nut", hexagon(12.7), 0.8, 3.4, CHROME)
        bevel(n, 0.3, 2, 40)
        objs.append(n)
        objs.append(prism(name + " sleeve", circle(4.75, 40), 3.4, 4.4, STEEL, smooth=0.6))
        objs.append(prism(name + " opening", circle(3.25, 40), 4.41, 4.45, HOLE))
    elif kind == "dc":
        objs.append(prism(name + " nut", circle(7.0, 40), 0, 2.4, CHROME, smooth=0.6))
        objs.append(prism(name + " body", circle(5.0, 40), 2.4, 3.6, BLACK, smooth=0.6))
        objs.append(prism(name + " opening", circle(3.2, 40), 3.61, 3.65, HOLE))
        objs.append(prism(name + " pin", circle(1.0, 20), 2.0, 3.9, STEEL, smooth=0.6))
    elif kind == "usb":
        objs.append(prism(name + " port", rrect(7.6, 2.8, 0.8, 4), -WALL - 0.5, -1.5, STEEL))
        objs.append(prism(name + " port hole", rrect(6.8, 1.9, 0.6, 4), -1.49, -1.45, HOLE))
    for o in objs:
        o.rotation_euler = (math.radians(-90), 0, 0)
        o.location = (x * S, (BOX_D / 2) * S, (TOP - z) * S)


for name, x, y, _ in SWITCHES:
    footswitch(x, y)
knob(KNOB_X, KNOB_Y)
for name, x, z, hole in BACK:
    kind = "usb" if name == "USB" else ("dc" if "DC" in name else "jack")
    back_jack(name, x, z, kind)

# ---------------------------------------------------------------- printing
for name, x, y, _ in SWITCHES:
    label(name, x, y - 14.0, TOP + 0.02, 3.4)  # below each switch: never hidden behind it
label("VOLUME", KNOB_X, KNOB_Y - 16.0, TOP + 0.02, 2.2, bold=False)
label(TITLE, 0, TITLE_Y, TOP + 0.02, 4.4)
label("ambient pad engine", 0, TITLE_Y - 5.0, TOP + 0.02, 2.4, bold=False)
for name, x, z, _ in BACK:
    # on the back wall, readable from behind
    label(name, x, BOX_D / 2 + 0.02, TOP - z + 10.5, 2.6, rot=(math.radians(90), 0, math.radians(180)))

# ---------------------------------------------------------------- scene
ground = prism("ground", rrect(3000, 3000, 1, 1), -0.5, 0.0, GROUND)

world = bpy.data.worlds.new("world")
scene.world = world
world.use_nodes = True
bg = world.node_tree.nodes["Background"]
bg.inputs["Color"].default_value = (0.75, 0.77, 0.8, 1)
bg.inputs["Strength"].default_value = 0.12


def area_light(name, loc, energy, size, target=(0, 0, 0.02)):
    ld = bpy.data.lights.new(name, "AREA")
    ld.energy = energy
    ld.size = size
    lo = bpy.data.objects.new(name, ld)
    bpy.context.collection.objects.link(lo)
    lo.location = loc
    lo.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()


area_light("key", (-0.35, -0.4, 0.55), 7, 0.5)
area_light("fill", (0.5, -0.25, 0.3), 2.5, 0.6)
area_light("rim", (0.15, 0.55, 0.35), 5, 0.4)
area_light("top", (0.0, 0.0, 0.7), 3, 0.8)


def camera(name, loc, target, lens=70, ortho=None):
    cd = bpy.data.cameras.new(name)
    if ortho:
        cd.type = "ORTHO"
        cd.ortho_scale = ortho
    else:
        cd.lens = lens
    cd.clip_start = 0.01
    co = bpy.data.objects.new(name, cd)
    bpy.context.collection.objects.link(co)
    co.location = loc
    co.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    return co


cams = {
    "pedal_front": (camera("front", (-0.2, -0.36, 0.31), (0.004, 0.0, 0.012), lens=62), (1800, 1250)),
    "pedal_top": (camera("top", (0.0, 0.0, 0.6), (0.0, 0.0, 0.0), ortho=0.168), (1600, 1400)),
    "pedal_back": (camera("back", (0.22, 0.34, 0.22), (0.0, 0.0, 0.016), lens=62), (1800, 1250)),
}

scene.render.engine = "CYCLES"
scene.cycles.samples = int(os.environ.get("SAMPLES", "160"))
scene.cycles.use_denoising = True
try:
    prefs = bpy.context.preferences.addons["cycles"].preferences
    prefs.compute_device_type = "METAL"
    prefs.get_devices()
    for d in prefs.devices:
        d.use = True
    scene.cycles.device = "GPU"
except Exception:
    scene.cycles.device = "CPU"
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast"
scene.render.image_settings.file_format = "PNG"

for fname, (cam, (rx, ry)) in cams.items():
    scene.camera = cam
    scene.render.resolution_x, scene.render.resolution_y = rx, ry
    scene.render.filepath = os.path.join(OUT, fname + ".png")
    bpy.ops.render.render(write_still=True)

# ---------------------------------------------------------------- export
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "pedal.blend"))
bpy.ops.object.select_all(action="DESELECT")
for o in scene.objects:
    if o.type in ("MESH", "FONT") and o.name != "ground":
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
bpy.ops.object.convert(target="MESH")
bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, "pedal.glb"), use_selection=True)
# USDZ: opens as an interactive 3D model in the macOS Finder (space bar / Quick Look)
bpy.ops.wm.usd_export(filepath=os.path.join(OUT, "pedal.usdz"), selected_objects_only=True,
                      export_materials=True, generate_preview_surface=True, export_textures=True)
