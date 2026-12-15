"""Generates the procedural textures in assets/ (run once; outputs are committed).

    python tools/make_textures.py

All images are drawn from scratch with Pillow, so the project has no
third-party art assets. A fixed random seed keeps the output reproducible.
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
TEX = ROOT / "assets" / "textures"
FX = ROOT / "assets" / "effects"
TEX.mkdir(parents=True, exist_ok=True)
FX.mkdir(parents=True, exist_ok=True)
rng = random.Random(7)


def noise(img, amount=10):
    px = img.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            r, g, b = px[x, y][:3]
            d = rng.randint(-amount, amount)
            px[x, y] = (max(0, min(255, r + d)), max(0, min(255, g + d)), max(0, min(255, b + d)))
    return img


def facade(name, wall, glass, cols, rows, win_w, win_h, frame, lit_colors, lit_ratio, mullions=False):
    """One texture tile = `rows` floors x `cols` window bays (512x512).
    Writes the diffuse map and a matching emissive map with some lit windows."""
    size = 512
    img = Image.new("RGB", (size, size), wall)
    noise(img, 6)
    glow = Image.new("RGB", (size, size), (0, 0, 0))
    d = ImageDraw.Draw(img)
    g = ImageDraw.Draw(glow)
    bw, bh = size / cols, size / rows
    for r in range(rows):
        # floor slab line
        d.rectangle([0, r * bh, size, r * bh + 3], fill=tuple(max(0, c - 18) for c in wall))
        for c in range(cols):
            x0 = c * bw + (bw - win_w) / 2
            y0 = r * bh + (bh - win_h) / 2 + 4
            box = [x0, y0, x0 + win_w, y0 + win_h]
            d.rectangle([box[0] - frame, box[1] - frame, box[2] + frame, box[3] + frame],
                        fill=tuple(max(0, v - 30) for v in wall))
            shade = rng.randint(-8, 8)
            d.rectangle(box, fill=tuple(max(0, min(255, v + shade)) for v in glass))
            if mullions:
                d.line([((box[0] + box[2]) / 2, box[1]), ((box[0] + box[2]) / 2, box[3])],
                       fill=tuple(max(0, v - 25) for v in glass), width=2)
            if rng.random() < lit_ratio:
                col = rng.choice(lit_colors)
                g.rectangle(box, fill=col)
                d.rectangle(box, fill=tuple(min(255, int(v * 0.55 + c2 * 0.45)) for v, c2 in zip(glass, col)))
    img.save(TEX / f"facade_{name}.png")
    glow.filter(ImageFilter.GaussianBlur(1.2)).save(TEX / f"facade_{name}_glow.png")


WARM = [(255, 196, 120), (255, 176, 92), (250, 214, 150)]
COOL = [(150, 220, 255), (120, 200, 245), (200, 235, 255)]

facade("residential", (150, 152, 160), (40, 54, 72), 4, 4, 58, 62, 5, WARM, 0.42)
facade("office", (96, 110, 128), (34, 60, 92), 4, 4, 112, 100, 3, COOL + WARM[:1], 0.36, mullions=True)
facade("commercial", (128, 120, 112), (42, 58, 74), 2, 4, 210, 84, 6, WARM + COOL[:1], 0.5)
facade("civic", (196, 198, 204), (52, 70, 92), 6, 4, 44, 90, 4, WARM, 0.3)


def roof():
    img = Image.new("RGB", (256, 256), (70, 74, 82))
    noise(img, 14)
    d = ImageDraw.Draw(img)
    for i in range(0, 256, 64):
        d.line([(i, 0), (i, 256)], fill=(60, 63, 70), width=2)
        d.line([(0, i), (256, i)], fill=(60, 63, 70), width=2)
    img.save(TEX / "roof.png")


def road():
    """U runs along the road (one tile = 64 world units), V across it."""
    w, h = 512, 256
    img = Image.new("RGB", (w, h), (46, 50, 58))
    noise(img, 9)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 10, w, 16], fill=(170, 176, 186))           # edge line
    d.rectangle([0, h - 16, w, h - 10], fill=(170, 176, 186))   # edge line
    d.rectangle([0, h // 2 - 4, w // 2, h // 2 + 4], fill=(230, 196, 90))  # dashed centre
    img = img.filter(ImageFilter.GaussianBlur(0.6))
    img.save(TEX / "road.png")


def crosswalk():
    w, h = 128, 256
    img = Image.new("RGB", (w, h), (46, 50, 58))
    noise(img, 8)
    d = ImageDraw.Draw(img)
    for y in range(12, h, 40):
        d.rectangle([14, y, w - 14, y + 22], fill=(222, 226, 232))
    img.save(TEX / "crosswalk.png")


def sidewalk():
    img = Image.new("RGB", (256, 256), (122, 128, 138))
    noise(img, 10)
    d = ImageDraw.Draw(img)
    for i in range(0, 256, 32):
        d.line([(i, 0), (i, 256)], fill=(100, 105, 114), width=2)
        d.line([(0, i), (256, i)], fill=(100, 105, 114), width=2)
    img.save(TEX / "sidewalk.png")


def grass():
    img = Image.new("RGB", (256, 256), (46, 86, 58))
    noise(img, 16)
    img.filter(ImageFilter.GaussianBlur(0.8)).save(TEX / "grass.png")


def water():
    img = Image.new("RGB", (256, 256), (18, 44, 78))
    d = ImageDraw.Draw(img)
    for _ in range(140):
        x, y = rng.randint(0, 255), rng.randint(0, 255)
        d.line([(x, y), (x + rng.randint(8, 26), y)], fill=(40, 86, 130), width=1)
    img.filter(ImageFilter.GaussianBlur(1.0)).save(TEX / "water.png")


def soft_sprite(name, size, core, edge_blur, alpha_scale=1.0, lumpy=False, rgb=(255, 255, 255)):
    img = Image.new("RGBA", (size, size), rgb + (0,))
    d = ImageDraw.Draw(img)
    c = size / 2
    if lumpy:
        for _ in range(9):
            r = rng.uniform(size * 0.14, size * 0.26)
            x = c + rng.uniform(-size * 0.16, size * 0.16)
            y = c + rng.uniform(-size * 0.16, size * 0.16)
            d.ellipse([x - r, y - r, x + r, y + r], fill=rgb + (int(150 * alpha_scale),))
    else:
        r = size * core
        d.ellipse([c - r, c - r, c + r, c + r], fill=rgb + (int(255 * alpha_scale),))
    img.filter(ImageFilter.GaussianBlur(edge_blur)).save(FX / name)


def flame_sprite(name, size=128):
    """White teardrop (round base, pointed tip at the top). The particle's
    colour table tints it over its lifetime."""
    img = Image.new("RGBA", (size, size), (255, 255, 255, 0))
    d = ImageDraw.Draw(img)
    cx, base_y, r = size / 2, size * 0.68, size * 0.2
    tip_y = size * 0.12
    d.ellipse([cx - r, base_y - r, cx + r, base_y + r], fill=(255, 255, 255, 255))
    d.polygon([(cx - r * 0.96, base_y - r * 0.3), (cx + r * 0.96, base_y - r * 0.3), (cx, tip_y)],
              fill=(255, 255, 255, 255))
    img.filter(ImageFilter.GaussianBlur(size * 0.06)).save(FX / name)


def flame_ramp(name, width=64):
    """Colour over particle lifetime: hot yellow-white, orange, deep red, then fades."""
    stops = [(0.0, (255, 215, 110, 255)), (0.2, (255, 150, 35, 255)), (0.55, (230, 70, 15, 235)),
             (0.85, (140, 25, 8, 150)), (1.0, (50, 8, 4, 0))]
    img = Image.new("RGBA", (width, 1))
    px = img.load()
    for i in range(width):
        t = i / (width - 1)
        for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
            if t0 <= t <= t1:
                f = (t - t0) / (t1 - t0)
                px[i, 0] = tuple(int(a + (b - a) * f) for a, b in zip(c0, c1))
                break
    img.save(FX / name)


roof()
road()
crosswalk()
sidewalk()
grass()
water()
# Smoke and spark colour is baked into the sprites; the particle colour only scales alpha.
soft_sprite("smoke.png", 128, 0.3, 10, alpha_scale=0.9, lumpy=True, rgb=(58, 60, 66))
soft_sprite("spark.png", 32, 0.14, 2.5, rgb=(255, 210, 120))
flame_sprite("flame.png")
flame_ramp("flame_ramp.png")
print("textures written to", TEX, "and", FX)
