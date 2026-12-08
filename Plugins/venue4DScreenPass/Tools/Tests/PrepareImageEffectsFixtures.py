"""Create reproducible small alpha fixtures for ImageEffects.jsx."""
from pathlib import Path
import runpy
import sys
from PIL import Image, ImageDraw

plugin = Path(__file__).resolve().parents[2]
output = Path(sys.argv[1]) if len(sys.argv) > 1 else plugin.parents[1] / "Saved/Validation/ImageEffects"
output.mkdir(parents=True, exist_ok=True)
prepare = runpy.run_path(str(plugin / "Tools/AfterEffects/PrepareImagePreview.py"))["prepare"]
circle = Image.new("RGBA", (64, 64))
draw = ImageDraw.Draw(circle)
draw.ellipse((8, 8, 55, 55), fill=(255, 128, 0, 255))
draw.ellipse((24, 24, 39, 39), fill=(0, 0, 0, 0))
circle.save(output / "circle.png")
triangle = Image.new("RGBA", (48, 96))
draw = ImageDraw.Draw(triangle)
draw.polygon([(24, 8), (40, 80), (8, 80)], fill=(0, 128, 255, 255))
triangle.save(output / "triangle.png")
for name in ("circle", "triangle"):
    prepare(output / (name + ".png"), output / (name + ".venue-image.json"))
print("Image-effect fixtures prepared:", output)
