from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageChops

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT.parent / 'desktop' / 'data' / 'icons' / '256.png'
SIZE = 1024
S = 4
W = SIZE * S


def sc(value):
    return int(round(value * S))


def box(values):
    return tuple(sc(v) for v in values)


def vertical_gradient(size, top, bottom):
    image = Image.new('RGBA', size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    for y in range(size[1]):
        t = y / max(1, size[1] - 1)
        color = tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,)
        draw.line((0, y, size[0], y), fill=color)
    return image


def masked_color(mask, color):
    layer = Image.new('RGBA', mask.size, color)
    layer.putalpha(ImageChops.multiply(mask, Image.new('L', mask.size, color[3])))
    return layer


out = Image.new('RGBA', (W, W), (0, 0, 0, 0))
screen = Image.open(SRC).convert('RGBA').crop((42, 22, 218, 150))
screen = screen.resize((sc(704), sc(512)), Image.LANCZOS)
screen_mask = Image.new('L', screen.size, 0)
ImageDraw.Draw(screen_mask).rounded_rectangle((0, 0, screen.width - 1, screen.height - 1),
                                             radius=sc(28), fill=255)
screen_shadow = Image.new('RGBA', (W, W), (0, 0, 0, 0))
ImageDraw.Draw(screen_shadow).rounded_rectangle(box((160, 90, 864, 602)), radius=sc(28),
                                               fill=(24, 26, 38, 58))
out.alpha_composite(screen_shadow.filter(ImageFilter.GaussianBlur(sc(10))))
out.paste(screen, (sc(160), sc(80)), screen_mask)
screen_edge = Image.new('RGBA', (W, W), (0, 0, 0, 0))
ImageDraw.Draw(screen_edge).rounded_rectangle(box((160, 80, 863, 591)), radius=sc(28),
                                             outline=(75, 82, 105, 90), width=sc(2))
out.alpha_composite(screen_edge)


def draw_control(mask, bounds, circle=False):
    shifted = mask.transform((W, W), Image.AFFINE, (1, 0, 0, 0, 1, -sc(7)),
                             resample=Image.BILINEAR)
    shadow = shifted.filter(ImageFilter.GaussianBlur(sc(8)))
    out.alpha_composite(masked_color(shadow, (48, 38, 12, 48)))
    expanded = mask.filter(ImageFilter.MaxFilter(sc(2) * 2 + 1))
    out.alpha_composite(masked_color(expanded, (157, 169, 185, 88)))
    gradient = vertical_gradient((W, W), (255, 255, 255), (222, 229, 239))
    out.paste(gradient, (0, 0), mask)
    highlight = Image.new('RGBA', (W, W), (0, 0, 0, 0))
    hd = ImageDraw.Draw(highlight)
    x0, y0, x1, y1 = [sc(v) for v in bounds]
    if circle:
        hd.arc((x0 + sc(5), y0 + sc(5), x1 - sc(5), y1 - sc(5)),
               start=198, end=278, fill=(255, 255, 255, 100), width=sc(3))
    else:
        hd.line((x0 + sc(14), y0 + sc(4), x1 - sc(14), y0 + sc(4)),
                fill=(255, 255, 255, 95), width=sc(3))
    highlight.putalpha(ImageChops.multiply(highlight.getchannel('A'), mask))
    out.alpha_composite(highlight)


def draw_cross(cx, cy, side):
    arm = side / 3
    mask = Image.new('L', (W, W), 0)
    draw = ImageDraw.Draw(mask)
    draw.rounded_rectangle(box((cx - arm / 2, cy - side / 2,
                                cx + arm / 2, cy + side / 2)), radius=sc(14), fill=255)
    draw.rounded_rectangle(box((cx - side / 2, cy - arm / 2,
                                cx + side / 2, cy + arm / 2)), radius=sc(14), fill=255)
    draw_control(mask, (cx - side / 2, cy - side / 2,
                        cx + side / 2, cy + side / 2))


def draw_circle(cx, cy, radius):
    mask = Image.new('L', (W, W), 0)
    ImageDraw.Draw(mask).ellipse(box((cx - radius, cy - radius,
                                      cx + radius, cy + radius)), fill=255)
    draw_control(mask, (cx - radius, cy - radius,
                        cx + radius, cy + radius), circle=True)


draw_cross(318, 750, 192)
draw_circle(814, 686, 64)
draw_circle(718, 782, 64)

content = out.resize((SIZE, SIZE), Image.LANCZOS)
(ROOT / 'assets').mkdir(exist_ok=True)
content.save(ROOT / 'assets' / 'icon-content.png')
large = vertical_gradient((SIZE, SIZE), (250, 225, 106), (232, 185, 44))
large.alpha_composite(content)
large = large.convert('RGB')
large.save(ROOT / 'assets' / 'icon-source.png')

OUT = ROOT / 'icons'
OUT.mkdir(exist_ok=True)
large.save(OUT / 'AppIcon1024.png')
sizes = {
    'AppIcon60x60': 60, 'AppIcon60x60@2x': 120, 'AppIcon60x60@3x': 180,
    'Icon-60': 60, 'Icon-60@2x': 120, 'Icon-60@3x': 180,
    'AppIcon76x76': 76, 'AppIcon76x76@2x': 152, 'AppIcon83.5x83.5@2x': 167,
    'AppIcon40x40': 40, 'AppIcon40x40@2x': 80,
    'AppIcon29x29': 29, 'AppIcon29x29@2x': 58, 'AppIcon29x29@3x': 87,
    'AppIcon20x20': 20, 'AppIcon20x20@2x': 40, 'AppIcon20x20@3x': 60,
}
for name, size in sizes.items():
    large.resize((size, size), Image.LANCZOS).save(OUT / f'{name}.png')
print('iOS full-square and Android source icons written')
