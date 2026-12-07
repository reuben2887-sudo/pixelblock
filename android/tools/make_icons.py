#!/usr/bin/env python3

from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT.parent / 'ios' / 'assets' / 'icon-source.png'
CONTENT = ROOT.parent / 'ios' / 'assets' / 'icon-content.png'
LEGACY = {'mdpi': 48, 'hdpi': 72, 'xhdpi': 96, 'xxhdpi': 144, 'xxxhdpi': 192}
FOREGROUND = {'mdpi': 108, 'hdpi': 162, 'xhdpi': 216, 'xxhdpi': 324, 'xxxhdpi': 432}


def main():
    source = Image.open(SOURCE).convert('RGB')
    content = Image.open(CONTENT).convert('RGBA').crop((140, 60, 884, 866))
    for density, size in LEGACY.items():
        out = ROOT / 'res' / f'mipmap-{density}'
        out.mkdir(parents=True, exist_ok=True)
        source.resize((size, size), Image.LANCZOS).save(out / 'ic_launcher.png')

        side = FOREGROUND[density]
        foreground = Image.new('RGBA', (side, side), (0, 0, 0, 0))
        height = round(side * 0.72)
        width = round(content.width * height / content.height)
        scaled = content.resize((width, height), Image.LANCZOS)
        foreground.alpha_composite(scaled, ((side - width) // 2, (side - height) // 2))
        foreground.save(out / 'ic_launcher_foreground.png')
    print('Android legacy and adaptive icons written')


if __name__ == '__main__':
    raise SystemExit(main())
