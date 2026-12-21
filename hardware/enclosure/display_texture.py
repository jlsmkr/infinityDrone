# Draws what the OLED shows (as in drawUi() in InfinityDrone.ino) as a texture
# for the 3D model: left the playing pad and key, right the prepared one,
# inverted because it waits for Start.
# usage: python display_texture.py out.png
import sys
from PIL import Image, ImageDraw

W, H, SPLIT_Y, MID_X = 128, 64, 21, 64
# the classic 5x7 font of the Adafruit GFX library (only the letters needed here)
GLYPHS = {
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "D": ["11100", "10010", "10001", "10001", "10001", "10010", "11100"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "G": ["01110", "10001", "10000", "10111", "10001", "10001", "01111"],
    "I": ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "N": ["10001", "10001", "11001", "10101", "10011", "10001", "10001"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "W": ["10001", "10001", "10001", "10101", "10101", "10101", "01010"],
}


def text_block(s, size):
    # 6 pixels per character (5 + 1 space), scaled like the Adafruit text sizes
    img = Image.new("1", (6 * len(s) - 1, 7), 0)
    for i, ch in enumerate(s):
        for row, bits in enumerate(GLYPHS[ch]):
            for col, b in enumerate(bits):
                if b == "1":
                    img.putpixel((6 * i + col, row), 1)
    return img.resize((img.width * size, img.height * size), Image.NEAREST)


def centered(canvas, s, size, x, y, w, h, color):
    blk = text_block(s, size)
    px, py = x + (w - blk.width) // 2, y + (h - blk.height) // 2
    canvas.paste(color, (px, py), blk)


img = Image.new("L", (W, H), 0)
centered(img, "WARM", 2, 0, 0, MID_X, SPLIT_Y, 255)
centered(img, "A", 3, 0, SPLIT_Y, MID_X, H - SPLIT_Y, 255)
ImageDraw.Draw(img).rectangle([MID_X, 0, W - 1, H - 1], fill=255)
centered(img, "DEEP", 2, MID_X, 0, W - MID_X, SPLIT_Y, 0)
centered(img, "D", 3, MID_X, SPLIT_Y, W - MID_X, H - SPLIT_Y, 0)

# OLED white is slightly bluish; dark pixels stay black
rgb = Image.merge("RGB", [img.point(lambda v: v * 0.92), img.point(lambda v: v * 0.97), img])
rgb.resize((W * 8, H * 8), Image.NEAREST).save(sys.argv[1])
