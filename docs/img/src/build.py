"""Draws the README pictures: sets the pages in Chrome, renders the drive and joins the animation.

main.jpg and cutaway.jpg are renders of the draft handle. Replace them when the design changes.

    pip install pillow
    python build.py
"""
import os
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from PIL import Image

HERE = Path(__file__).parent
TMP = HERE / "tmp"
CHROME = os.environ.get("CHROME", "C:/Program Files/Google/Chrome/Application/chrome.exe")
PAGES = {"hero": (1600, 666, 1.5), "inside": (1600, 666, 1.5)}


def shoot(page, w, h, scale, out, query=""):
    subprocess.run([CHROME, "--headless=new", f"--user-data-dir={TMP / ('chrome-' + out.stem)}", "--no-first-run", "--hide-scrollbars",
                    "--allow-file-access-from-files", "--default-background-color=00000000", f"--force-device-scale-factor={scale}",
                    f"--window-size={w},{h}", "--virtual-time-budget=8000", f"--screenshot={out}",
                    f"{(HERE / 'pages.html').as_uri()}{query}#{page}"], check=True, capture_output=True)


def page(name):
    w, h, scale = PAGES[name]
    raw = TMP / f"page-{name}.png"
    shoot(name, w, h, scale, raw)
    Image.open(raw).convert("RGB").save(HERE.parent / f"{name}.jpg", quality=92)


def animation():
    # The drive on the page's plain background colour, one palette for all frames so nothing flickers.
    frames = []
    for f in sorted(TMP.glob("rig-??.png")):
        im = Image.open(f).convert("RGBA").resize((960, 540), Image.Resampling.LANCZOS)
        bg = Image.new("RGBA", im.size, "#e6eef1")
        bg.alpha_composite(im)
        frames.append(bg.convert("RGB"))
    palette = frames[0].quantize(256, Image.Quantize.FASTOCTREE)
    frames = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in frames]
    frames[0].save(HERE.parent / "drive.gif", save_all=True, append_images=frames[1:], duration=40, loop=0, optimize=True)


subprocess.run(["node", str(HERE / "renders.mjs")], check=True)
with ThreadPoolExecutor(4) as pool:
    list(pool.map(page, PAGES))
animation()
