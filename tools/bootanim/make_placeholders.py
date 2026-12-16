#!/usr/bin/env python3
"""Write simple placeholder GIFs to assets/boot-animations/.

They only prove the pipeline works until the real art is ready; replace
xinput.gif, ps5.gif and switchpro.gif with the final animations.
Existing files are left alone unless --force is given.
"""

import argparse
import os

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT = 128, 64
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ASSET_DIR = os.path.join(ROOT, "assets", "boot-animations")

PLACEHOLDERS = {
    "xinput": "XInput",
    "ps5": "PS5",
    "switchpro": "Switch Pro",
}


def font(size):
    try:
        return ImageFont.load_default(size=size)
    except TypeError:  # Pillow < 10.1
        return ImageFont.load_default()


def make(label):
    big = font(20)
    small = font(10)
    frames = []
    steps = 24
    for i in range(steps):
        im = Image.new("L", (WIDTH, HEIGHT), 0)
        d = ImageDraw.Draw(im)
        d.rectangle((0, 0, WIDTH - 1, HEIGHT - 1), outline=255)
        # text slides in from the right, then holds
        t = min(i / 12, 1.0)
        ease = 1 - (1 - t) ** 3
        box = d.textbbox((0, 0), label, font=big)
        tw = box[2] - box[0]
        x = int(WIDTH - (WIDTH - (WIDTH - tw) // 2) * ease)
        d.text((x, 10), label, font=big, fill=255)
        # loading bar
        d.rectangle((14, 40, 113, 46), outline=255)
        d.rectangle((16, 42, 16 + int(95 * (i + 1) / steps), 44), fill=255)
        d.text((14, 50), "placeholder", font=small, fill=255)
        frames.append(im.convert("P"))
    return frames


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--force", action="store_true", help="overwrite existing GIFs")
    args = parser.parse_args()
    os.makedirs(ASSET_DIR, exist_ok=True)
    for name, label in PLACEHOLDERS.items():
        path = os.path.join(ASSET_DIR, f"{name}.gif")
        if os.path.exists(path) and not args.force:
            print(f"skip {path} (exists)")
            continue
        frames = make(label)
        frames[0].save(path, save_all=True, append_images=frames[1:], duration=60, loop=0)
        print(f"wrote {path}")


if __name__ == "__main__":
    main()
