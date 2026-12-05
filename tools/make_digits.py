# Renders the big hour digits as 2-bit palette PNGs with alpha.
#
# Palette: 4 entries, white at alpha 0/85/170/255. The watchface recolours the
# entries at runtime, so the digits can take any theme colour while keeping
# their anti-aliased edges.
#
# Usage: python tools/make_digits.py <font.ttf>
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

SIZES = {"round": 150, "rect": 124}   # digit height in px (gabbro / emery)
CONDENSE = 0.8                        # horizontal squeeze, keeps "12" on emery
SUPER = 4                             # supersampling factor
OUT = Path(__file__).resolve().parent.parent / "resources" / "images"


def render(font_path, digit, height):
    big = height * SUPER
    # find a point size whose "0" is exactly `big` px tall
    size = big
    for _ in range(6):
        font = ImageFont.truetype(font_path, size)
        l, t, r, b = font.getbbox("0")
        size = int(size * big / (b - t))
    font = ImageFont.truetype(font_path, size)
    l, t, r, b = font.getbbox(digit)
    _, t0, _, b0 = font.getbbox("0")
    img = Image.new("L", (r - l + 2 * SUPER, big + 2 * SUPER), 0)
    ImageDraw.Draw(img).text((SUPER - l, SUPER - t0), digit, font=font, fill=255)
    w = int(img.width * CONDENSE / SUPER + 0.999)
    img = img.resize((w, height + 2), Image.LANCZOS)
    # quantize alpha to 4 levels
    q = img.point(lambda v: min(3, (v + 42) // 85))
    out = Image.new("P", img.size, 0)
    out.putdata(list(q.get_flattened_data()))
    out.putpalette([255, 255, 255] * 4)
    out.info["transparency"] = bytes([0, 85, 170, 255])
    return out


def main():
    font_path = sys.argv[1]
    OUT.mkdir(parents=True, exist_ok=True)
    for tag, h in SIZES.items():
        for d in "0123456789":
            img = render(font_path, d, h)
            img.save(OUT / f"digit_{d}~{tag}.png", transparency=bytes([0, 85, 170, 255]))
            print(tag, d, img.size)


if __name__ == "__main__":
    main()
