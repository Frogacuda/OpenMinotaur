"""Bake the iOX shelf icon from the nine printed Infostand covers."""
from io import BytesIO
from math import exp, hypot, sin

from PIL import Image, ImageDraw, ImageFilter

from baked_resources import ROOT, write_payload


games = (
    "minorescue", "minotron", "deflex",
    "goatup", "minos", "gridrunner",
    "fiveaday", "superoxwars", "goatup2",
)
size = 512
margin = 20
row_height = 158
icon = Image.new("RGB", (size, size))
pixels = icon.load()
radius = .18 * size  # Match the dock's rounded icon mask.
rim_width = 24
rim_mask = Image.new("L", icon.size)
rim_coverage = rim_mask.load()
for y in range(size):
    for x in range(size):
        dx = abs(x + .5 - size / 2) - (size / 2 - radius)
        dy = abs(y + .5 - size / 2) - (size / 2 - radius)
        edge = radius - hypot(max(dx, 0), max(dy, 0)) - min(max(dx, dy), 0)
        rim_coverage[x, y] = round(255 * min(1, max(0, rim_width + .5 - edge)))
        depth = (y - margin) % row_height
        # The shelf uses the same curved horizontal grain as Launcher::aboutWood.
        across, along = y * .23, x * .019
        grain = across + .56 * sin(along + across * .27) + .29 * sin(along * 2.3 - across * .34)
        shade = (7 * sin(grain) + 5 * sin(grain * 12.7 + sin(grain * 3.2))
                 - 18 * max(0, sin(grain * 4.7 + .6 * sin(grain))) ** 3
                 + 4 * sin(along * 1.4 + across * .14))
        if edge <= rim_width + .5:
            bevel = max(0, edge)
            light = 1.13 + .18 * exp(-((bevel - 5) / 3) ** 2) - .52 * (bevel / rim_width) ** 3
        elif depth >= 143:
            light = 1.18 - .039 * (depth - 143)
        else:
            light = .52 + .34 * depth / 143 - .18 * exp(-depth / 12)
            light *= 1 - .24 * exp(-(edge - margin) / 7)
        pixels[x, y] = tuple(round((base + shade * weight) * light)
                             for base, weight in ((190, 1), (123, 1), (67, .72)))

rim = icon.copy()
draw = ImageDraw.Draw(icon)
for row in range(3):
    floor = margin + row * row_height + 143
    draw.line((margin, floor, size - margin - 1, floor), fill="#e6b478", width=2)
    for col in range(3):
        game = games[row * 3 + col]
        with Image.open(ROOT / "assets/games" / game / "manual-01.jpg") as original:
            cover = original.convert("RGB")
        cover.thumbnail((126, 131), Image.Resampling.LANCZOS)
        w, h = cover.size
        x = round(margin + (col + .5) * (size - 2 * margin) / 3 - w / 2)
        y = floor - h
        shadow = Image.new("L", icon.size)
        ImageDraw.Draw(shadow).rectangle((x+3, y+3, x+w+3, floor), fill=135)
        icon.paste((36, 17, 7), mask=shadow.filter(ImageFilter.GaussianBlur(2)))
        draw.rectangle((x+2, y+1, x+w+1, floor-1), fill="#cdb491")
        icon.paste(cover, (x, y))

icon.paste(rim, mask=rim_mask)
output = BytesIO()
icon.save(output, format="PNG", optimize=True)
write_payload("platform/ui_assets.cpp", "kInfostandIcon", output.getvalue())
