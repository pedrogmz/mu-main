#!/usr/bin/env python3
"""Draw the Kryon HUD's life and mana orbs and write them as the game's .OZT textures.

Usage, from the MuMain root (needs Pillow and numpy):
    uv run --no-project --with pillow --with numpy python tools/kryon_theme/make_hud_art.py

Writes tools/kryon_theme/handmade/hud/<name>.OZT; generate_theme.py copies them into the theme, where
main_frame.rcss names one as hud/<name>.tga (the game swaps the extension for .OZT).
    orb_life, orb_poison, orb_mana - the liquid, a full disc: the stylesheet crops it from the top
    orb_empty  - the dark glass behind the liquid
    orb_frame  - the forged ring around an orb, with the theme's diamond on top
    skill_frame - the large diamond around the skill in use
The art is transparent outside its shape, so nothing needs a round clip.
"""
from pathlib import Path

import numpy as np
from PIL import Image

from make_icons import write_ozt

OUT_DIR = Path(__file__).resolve().parent / "handmade" / "hud"
SCALE = 4             # drawn at size * SCALE, then scaled down for smooth edges
ORB_SIZE = 232        # 58 dp in main_frame.rcss, at 4 px per dp
FRAME_SIZE = 320      # 80 dp, same density
SKILL_FRAME_SIZE = 272  # 68 dp, same density
PX_PER_DP = 4

# tokens.json's palette
RING_OUTER, RING_GOLD, CARD_BORDER = (16, 17, 21), (91, 76, 49), (175, 139, 76)
CORNER, CARD_BOTTOM, WELL_BORDER = (208, 173, 103), (8, 10, 13), (98, 83, 56)
BRONZE_LIGHT, BRONZE_DARK = (105, 80, 43), (40, 30, 18)


def canvas(size):
    """Pixel coordinates in dp from the centre, y down, and an empty RGBA image."""
    side = size * SCALE
    axis = (np.arange(side) + 0.5 - side / 2) / (SCALE * PX_PER_DP)
    x, y = np.meshgrid(axis, axis)
    return x, y, np.zeros((side, side, 4))


def paint(image, mask, color, alpha=255):
    image[mask, :3] = color[mask] if isinstance(color, np.ndarray) else color
    image[mask, 3] = alpha


def blend(low, high, amount):
    amount = np.clip(amount, 0, 1)[..., None]
    return np.array(low) * (1 - amount) + np.array(high) * amount


def save(image, size, name):
    """Scale down with premultiplied alpha, so transparent pixels don't darken the edge."""
    alpha = image[..., 3:] / 255
    blocks = np.concatenate([image[..., :3] * alpha, alpha], axis=2)
    blocks = blocks.reshape(size, SCALE, size, SCALE, 4).mean(axis=(1, 3))
    color = blocks[..., :3] / np.maximum(blocks[..., 3:], 1e-6)
    pixels = np.concatenate([color, blocks[..., 3:] * 255], axis=2)
    write_ozt(Image.fromarray(np.clip(pixels + 0.5, 0, 255).astype(np.uint8), "RGBA"), OUT_DIR / (name + ".OZT"))


def glass_highlight(x, y, radius):
    return np.clip(1 - np.hypot((x + 0.28 * radius) / (0.5 * radius), (y + 0.55 * radius) / (0.27 * radius)), 0, 1)


def draw_liquid(name, deep, base, light):
    x, y, image = canvas(ORB_SIZE)
    radius = ORB_SIZE / PX_PER_DP / 2
    distance = np.hypot(x, y) / radius
    color = blend(base, deep, distance ** 2.4)
    color += (np.array(light) - color) * (np.clip(1 - np.hypot(x / 20, (y - 13) / 13), 0, 1) * 0.55)[..., None]
    swirl = np.sin(x * 0.22 + 2.2 * np.sin(y * 0.16)) * np.sin(y * 0.27 + 1.4 * np.sin(x * 0.13))
    color += (np.array(light) - color) * (np.clip(swirl, 0, 1) * 0.22 * (1 - distance.clip(0, 1)))[..., None]
    color += (255 - color) * (glass_highlight(x, y, radius) * 0.45)[..., None]
    paint(image, distance <= 1, color)
    save(image, ORB_SIZE, name)


def draw_empty():
    x, y, image = canvas(ORB_SIZE)
    radius = ORB_SIZE / PX_PER_DP / 2
    distance = np.hypot(x, y) / radius
    color = blend((19, 23, 28), (4, 6, 10), distance ** 2)
    color += (255 - color) * (glass_highlight(x, y, radius) * 0.16)[..., None]
    paint(image, distance <= 1, color, 235)
    save(image, ORB_SIZE, "orb_empty")


def paint_diamond(image, x, y, radius):
    reach = np.abs(x) + np.abs(y)
    paint(image, reach <= radius + 1.2, RING_OUTER)
    paint(image, reach <= radius, CORNER)
    paint(image, reach <= radius - 1.4, CARD_BOTTOM)
    paint(image, reach <= radius - 2.6, blend(BRONZE_LIGHT, CORNER, (-x - y) / radius))


def draw_frame():
    x, y, image = canvas(FRAME_SIZE)
    distance = np.hypot(x, y)
    forged = blend(BRONZE_DARK, BRONZE_LIGHT, 0.5 - (0.5 * x + 0.85 * y) / 68)
    gold = blend(RING_GOLD, (239, 211, 152), 0.45 - (0.5 * x + 0.85 * y) / 68)
    paint(image, distance <= 34, RING_OUTER)
    paint(image, distance <= 33.4, RING_GOLD)
    paint(image, distance <= 32.7, RING_OUTER)
    paint(image, distance <= 32, gold)
    paint(image, distance <= 31, forged)
    paint(image, distance <= 29.6, WELL_BORDER)
    paint(image, distance <= 29, CARD_BOTTOM)
    paint_diamond(image, x, y + 31.5, 4.8)
    save(image, FRAME_SIZE, "orb_frame")


def draw_skill_frame():
    x, y, image = canvas(SKILL_FRAME_SIZE)
    reach = np.abs(x) + np.abs(y)
    light = 0.5 - (0.5 * x + 0.85 * y) / 60
    paint(image, reach <= 33, RING_OUTER)
    paint(image, reach <= 32.2, RING_GOLD)
    paint(image, reach <= 31.2, RING_OUTER)
    paint(image, reach <= 30.4, blend(RING_GOLD, (239, 211, 152), light))
    paint(image, reach <= 29, blend(BRONZE_DARK, BRONZE_LIGHT, light))
    paint(image, reach <= 27, WELL_BORDER)
    paint(image, reach <= 26.2, blend((19, 23, 28), (4, 6, 10), reach / 26))
    save(image, SKILL_FRAME_SIZE, "skill_frame")


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    draw_liquid("orb_life", (62, 8, 6), (148, 21, 15), (229, 80, 58))
    draw_liquid("orb_poison", (22, 58, 26), (62, 145, 68), (160, 234, 176))
    draw_liquid("orb_mana", (12, 27, 66), (34, 76, 157), (104, 160, 228))
    draw_empty()
    draw_frame()
    draw_skill_frame()
    print("HUD art written to %s" % OUT_DIR)


if __name__ == "__main__":
    main()
