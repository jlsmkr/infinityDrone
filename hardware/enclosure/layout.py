# Layout of the pedal in a 145 x 121 x 39.5 mm die-cast box (Hammond 1590XX size).
# Shared by the 3D model (model.py, run in Blender) and the drilling template
# (template.py). All sizes in mm.
#
# Top face: origin in its centre, x to the right, y away from the player
# (towards the jacks), as seen from above.
# Back wall: x as seen from the FRONT (same x as on the top), z downwards
# from the top face.

BOX_W, BOX_D, BOX_H = 145.0, 121.0, 39.5
CORNER_R = 6.0     # rounded vertical edges of the box
WALL = 3.0         # wall thickness
LID_H = 3.5        # the lid sits on the underside

# Foot switches (momentary, 12 mm bushing): four corners + bottom centre.
SWITCH_HOLE = 12.2
SWITCHES = [
    # label,       x,     y,   what it does in the code
    ("STOP", -52.5, 40.5, "Stop"),
    ("START", 52.5, 40.5, "Start"),
    ("KEY DOWN", -52.5, -40.5, "Prev"),
    ("PRESET", 0.0, -40.5, "Set, next sound"),
    ("KEY UP", 52.5, -40.5, "Next"),
]

# 2.42" SSD1309 OLED: window for the visible area, centred, a little high.
# Module size and active area from the usual 2.42" modules - measure yours
# before drilling.
DISPLAY_X, DISPLAY_Y = 0.0, 8.5
DISPLAY_WIN = (58.0, 31.0)       # cut-out in the lid, slightly larger than the active area
DISPLAY_ACTIVE = (55.0, 27.5)    # 128 x 64 pixels
DISPLAY_GLASS = (60.5, 37.0)
DISPLAY_MODULE = (70.7, 40.7)    # PCB, mounted from inside (standoffs or glue)
DISPLAY_WIN_R = 1.5

# Volume: dual-gang pot (e.g. A10k), M7 bushing, top centre.
KNOB_X, KNOB_Y = 0.0, 44.0
KNOB_HOLE = 7.5
KNOB_D, KNOB_H = 24.0, 16.0

# Title between display and Start
TITLE = "INFINITY DRONE"
TITLE_Y = -17.0

# Back wall: jacks and connectors. x as seen from the front, z = depth below
# the top face.
BACK = [
    # label,    x,     z,    hole (diameter, or (w, h) for slots)
    ("OUT L", -32.0, 21.0, 9.6),     # 6.35 mm jack, 3/8" bushing
    ("OUT R", -14.0, 21.0, 9.6),
    ("USB", 14.0, 24.0, (12.0, 7.0)),  # Daisy's micro USB, for updates
    ("9V DC", 34.0, 21.0, 12.2),     # 2.1 mm barrel jack, centre negative
]
