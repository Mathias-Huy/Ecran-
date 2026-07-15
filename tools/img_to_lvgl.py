"""Convert a PNG icon into an LVGL v8 image descriptor (.c/.h).

Usage:
    python tools/img_to_lvgl.py path/to/icon.png icon_name \
        --out-dir firmware/src/ui/assets

Produces <out-dir>/<icon_name>.c and .h, format LV_IMG_CF_TRUE_COLOR_ALPHA
(RGB565 + 8-bit alpha), matching LV_COLOR_DEPTH=16 in firmware/include/lv_conf.h.

Also supports drawing a couple of built-in placeholder glyphs so the repo
ships a real, working example without depending on external art assets:

    python tools/img_to_lvgl.py --demo bulb icon_bulb --out-dir firmware/src/ui/assets
"""
import argparse
from pathlib import Path

from PIL import Image, ImageDraw


def draw_demo(name: str, size: int = 40) -> Image.Image:
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    amber = (240, 165, 68, 255)

    if name == "bulb":
        # Simple lightbulb glyph: circle head + base bars, matches the
        # accent used for the Hue tab in the firmware/UI preview.
        draw.ellipse((6, 4, size - 6, size - 16), outline=amber, width=3)
        draw.line((size // 2 - 6, size - 16, size // 2 - 6, size - 8), fill=amber, width=3)
        draw.line((size // 2 + 6, size - 16, size // 2 + 6, size - 8), fill=amber, width=3)
        draw.line((size // 2 - 7, size - 8, size // 2 + 7, size - 8), fill=amber, width=3)
        draw.line((size // 2 - 5, size - 4, size // 2 + 5, size - 4), fill=amber, width=3)
    else:
        raise SystemExit(f"Demo inconnu: {name!r} (options: bulb)")

    return img


def to_lvgl_c(img: Image.Image, name: str) -> tuple[str, str]:
    img = img.convert("RGBA")
    w, h = img.size
    pixels = img.load()

    body = []
    for y in range(h):
        for x in range(w):
            r, g, b, a = pixels[x, y]
            rgb565 = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            body.append(f"0x{rgb565 & 0xFF:02x},0x{(rgb565 >> 8) & 0xFF:02x},0x{a:02x},")

    data_size = w * h * 3
    c_source = f'''#include "lvgl.h"

const uint8_t {name}_map[] = {{
    {"".join(body)}
}};

const lv_img_dsc_t {name} = {{
    .header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA,
    .header.always_zero = 0,
    .header.reserved = 0,
    .header.w = {w},
    .header.h = {h},
    .data_size = {data_size},
    .data = {name}_map,
}};
'''

    h_source = f'''#pragma once
#include "lvgl.h"

extern const lv_img_dsc_t {name};
'''
    return c_source, h_source


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("input", nargs="?", help="chemin vers un PNG (omis si --demo est utilise)")
    parser.add_argument("name", help="nom du symbole C genere (ex: icon_bulb)")
    parser.add_argument("--demo", metavar="GLYPH", help="dessine un glyph integre au lieu de lire un fichier (ex: bulb)")
    parser.add_argument("--out-dir", default="firmware/src/ui/assets")
    args = parser.parse_args()

    if args.demo:
        img = draw_demo(args.demo)
    elif args.input:
        img = Image.open(args.input)
    else:
        parser.error("fournis un fichier PNG en entree, ou --demo <glyph>")

    c_source, h_source = to_lvgl_c(img, args.name)

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / f"{args.name}.c").write_text(c_source)
    (out_dir / f"{args.name}.h").write_text(h_source)
    print(f"Ecrit {out_dir / (args.name + '.c')} et .h")


if __name__ == "__main__":
    main()
