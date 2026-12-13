#!/usr/bin/env python3
"""Generate every distributed icon from the approved raster master.

The master is an untouched copy of the artwork supplied for ModernNotes.  It is
never recoloured, cropped or otherwise retouched.  This script only resizes it
with Pillow's Lanczos filter and packages the required Windows/Linux formats.

Run from the repository root:

    python scripts/generate_icons.py
"""

from __future__ import annotations

import hashlib
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
MASTER = ROOT / "resources" / "icons" / "modernnotes-master.jpg"
ICON_DIR = ROOT / "resources" / "icons"
WINDOWS_DIR = ROOT / "resources" / "win"
LINUX_DIR = ROOT / "resources" / "linux" / "icons" / "hicolor"

PNG_SIZES = (16, 24, 32, 48, 64, 128, 256, 512)
ICO_SIZES = (16, 24, 32, 48, 256)
HICOLOR_SIZES = (48, 64, 128, 256, 512)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    if not MASTER.exists():
        raise SystemExit(f"Missing icon master: {MASTER}")

    with Image.open(MASTER) as source:
        source.load()
        if source.size != (1254, 1254):
            raise SystemExit(
                f"Unexpected master size {source.size}; expected 1254x1254")
        if source.mode != "RGB":
            raise SystemExit(f"Unexpected master mode {source.mode}; expected RGB")

        # The supplied artwork is opaque.  Keep an explicit alpha channel with
        # every pixel fully opaque so ICO/PNG consumers behave consistently.
        opaque = source.convert("RGBA")

        for size in PNG_SIZES:
            resized = opaque.resize((size, size), Image.Resampling.LANCZOS)
            resized.save(ICON_DIR / f"modernnotes-{size}.png",
                         format="PNG", optimize=True)

        ico_source = opaque.resize((256, 256), Image.Resampling.LANCZOS)
        ico_source.save(WINDOWS_DIR / "modernnotes.ico", format="ICO",
                        sizes=[(size, size) for size in ICO_SIZES])

        for size in HICOLOR_SIZES:
            target = LINUX_DIR / f"{size}x{size}" / "apps" / "modernnotes.png"
            target.parent.mkdir(parents=True, exist_ok=True)
            opaque.resize((size, size), Image.Resampling.LANCZOS).save(
                target, format="PNG", optimize=True)

    print(f"Master: {MASTER}")
    print(f"Master size: 1254x1254 RGB")
    print(f"Master SHA-256: {sha256(MASTER)}")
    print(f"PNG sizes: {', '.join(str(s) for s in PNG_SIZES)}")
    print(f"ICO sizes: {', '.join(str(s) for s in ICO_SIZES)}")
    print(f"Linux hicolor sizes: {', '.join(str(s) for s in HICOLOR_SIZES)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
