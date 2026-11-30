"""Build the shelf thumbnails in AboutRackLayout order."""
from io import BytesIO

from PIL import Image

from baked_resources import ROOT, write_payload


games = ("minorescue", "minotron", "deflex", "goatup", "minos",
         "gridrunner", "fiveaday", "superoxwars", "goatup2")
sources = [ROOT / "assets/games" / game / "manual-01.jpg" for game in games]
sources.append(ROOT / "assets/presentation/about_shelf_cover.jpg")
sheet = Image.new("RGB", (1000, 560))
for index, source in enumerate(sources):
    with Image.open(source) as image:
        cover = image.convert("RGB").resize((200, 280), Image.Resampling.LANCZOS)
    sheet.paste(cover, (index % 5 * 200, index // 5 * 280))

output = BytesIO()
# Retain full colour resolution for small lettering on saturated backgrounds.
sheet.save(output, format="JPEG", quality=83, subsampling=0, optimize=True)
write_payload("platform/ui_assets.cpp", "kInfostandShelfCovers", output.getvalue())
