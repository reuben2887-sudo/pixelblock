from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageChops

ROOT = Path(__file__).resolve().parent.parent
REPO = ROOT.parent
SRC = ROOT / 'data' / 'icons' / '256.png'
SIZE = 1024
S = 4
source = Image.open(SRC).convert('RGBA')


def sc(value):
    return int(round(value * S))


def box(values):
    return tuple(sc(v) for v in values)


def gradient(top, bottom):
    image = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    for y in range(SIZE):
        t = y / (SIZE - 1)
        color = tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,)
        draw.line((0, y, SIZE, y), fill=color)
    return image


def color_layer(mask, color):
    layer = Image.new('RGBA', (SIZE, SIZE), color)
    layer.putalpha(ImageChops.multiply(mask, Image.new('L', (SIZE, SIZE), color[3])))
    return layer


def shifted_blur(mask, dy, blur):
    shifted = mask.transform((SIZE, SIZE), Image.AFFINE, (1, 0, 0, 0, 1, -sc(dy)),
                             resample=Image.BILINEAR)
    return shifted.filter(ImageFilter.GaussianBlur(sc(blur)))


def body_mask():
    mask = Image.new('L', (SIZE, SIZE), 0)
    ImageDraw.Draw(mask).rounded_rectangle(box((32, 8, 228, 252)), radius=sc(24), fill=255)
    return mask


def control(mask, bounds):
    out.alpha_composite(color_layer(shifted_blur(mask, 1.5, 2.0), (45, 37, 12, 48)))
    expanded = mask.filter(ImageFilter.MaxFilter(9))
    out.alpha_composite(color_layer(expanded, (157, 169, 185, 80)))
    out.paste(gradient((255, 255, 255), (222, 229, 239)), (0, 0), mask)
    highlight = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
    x0, y0, x1, y1 = box(bounds)
    ImageDraw.Draw(highlight).line((x0 + sc(3), y0 + sc(1), x1 - sc(3), y0 + sc(1)),
                                   fill=(255, 255, 255, 80), width=sc(0.7))
    highlight.putalpha(ImageChops.multiply(highlight.getchannel('A'), mask))
    out.alpha_composite(highlight)


out = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
body = body_mask()
out.alpha_composite(color_layer(shifted_blur(body, 2.0, 3.0), (20, 22, 30, 55)))
out.alpha_composite(color_layer(body.filter(ImageFilter.MaxFilter(9)), (158, 116, 20, 62)))
out.paste(gradient((250, 225, 106), (232, 185, 44)), (0, 0), body)

screen_box = (48, 28, 208, 144)
screen = source.crop(screen_box).resize((sc(160), sc(116)), Image.NEAREST)
screen_mask = Image.new('L', (SIZE, SIZE), 0)
ImageDraw.Draw(screen_mask).rounded_rectangle(box(screen_box), radius=sc(1.5), fill=255)
out.alpha_composite(color_layer(shifted_blur(screen_mask, 1.5, 2.0), (24, 26, 38, 60)))
out.paste(screen, (sc(48), sc(28)), screen_mask.crop(box(screen_box)))
screen_edge = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
ImageDraw.Draw(screen_edge).rounded_rectangle(box((48, 28, 207.75, 143.75)), radius=sc(1.5),
                                             outline=(75, 82, 105, 90), width=sc(0.6))
out.alpha_composite(screen_edge)

cross = Image.new('L', (SIZE, SIZE), 0)
draw = ImageDraw.Draw(cross)
draw.rounded_rectangle(box((72, 164, 88, 212)), radius=sc(1.8), fill=255)
draw.rounded_rectangle(box((56, 180, 104, 196)), radius=sc(1.8), fill=255)
control(cross, (72, 164, 88, 164.1))

for circle_box in [(188, 156, 220, 188), (164, 180, 196, 212)]:
    mask = Image.new('L', (SIZE, SIZE), 0)
    ImageDraw.Draw(mask).ellipse(box(circle_box), fill=255)
    control(mask, circle_box)

icons = ROOT / 'data' / 'icons'
out.save(icons / '1024.png')
for size in [16, 22, 24, 32, 48, 64, 128, 256]:
    out.resize((size, size), Image.LANCZOS).save(icons / f'{size}.png')
out.resize((256, 256), Image.LANCZOS).save(icons / 'pixelblock.png')

ico = out.resize((256, 256), Image.LANCZOS)
ico.save(REPO / 'windows' / 'assets' / 'pixelblock.ico', format='ICO',
         sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])

lines = ['#pragma once', '', '#include <cstdint>', '', 'namespace embedded_icon {']
for size in [16, 32, 48, 64]:
    image = out.resize((size, size), Image.LANCZOS)
    values = []
    for r, g, b, a in image.getdata():
        values.append(f'0x{a:02x}{r:02x}{g:02x}{b:02x}')
    lines.append(f'inline constexpr std::uint32_t kIcon{size}[] = {{')
    for index in range(0, len(values), 8):
        suffix = ',' if index + 8 < len(values) else ''
        lines.append('    ' + ', '.join(values[index:index + 8]) + suffix)
    lines.append('};')
lines += ['}  // namespace embedded_icon', '']
(ROOT / 'src' / 'icon.hpp').write_text('\n'.join(lines))
print('desktop, window and embedded icons written')
