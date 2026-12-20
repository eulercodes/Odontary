#!/usr/bin/env python3
"""Regenerates Odontary raster/derived brand assets from assets/branding/logo-source.png.

Requires: Pillow, numpy. Run from the repository root.
"""
import base64, io, math, os
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
A = lambda *p: os.path.join(ROOT, "assets", *p)
NAVY = (11, 27, 43)
NAVY_2 = (16, 38, 60)
TEAL = (22, 208, 220)
LIGHT = (232, 238, 244)
MUTED = (140, 160, 180)

src = Image.open(A("branding", "logo-source.png")).convert("RGBA")
bbox = src.getchannel("A").point(lambda v: 255 if v > 24 else 0).getbbox()
pad = 40
bbox = (max(0, bbox[0]-pad), max(0, bbox[1]-pad), min(src.width, bbox[2]+pad), min(src.height, bbox[3]+pad))
side = max(bbox[2]-bbox[0], bbox[3]-bbox[1])
cx, cy = (bbox[0]+bbox[2])//2, (bbox[1]+bbox[3])//2
sq = (cx-side//2, cy-side//2, cx-side//2+side, cy-side//2+side)
dark_logo = Image.new("RGBA", (side, side), (0, 0, 0, 0))
dark_logo.paste(src.crop(sq), (0, 0))
dark_logo = dark_logo.resize((1024, 1024), Image.LANCZOS)

def to_light(im):
    a = np.array(im).astype(np.float32)
    rgb, al = a[..., :3], a[..., 3:]
    sat = (rgb.max(-1) - rgb.min(-1)) / 255.0
    k = np.clip(sat * 4.0, 0, 1)[..., None]
    out = np.array(NAVY, np.float32) * (1 - k) + rgb * k
    return Image.fromarray(np.concatenate([out, al], -1).clip(0, 255).astype(np.uint8), "RGBA")

light_logo = to_light(dark_logo)
dark_logo.save(A("branding", "logo-on-dark.png"))
light_logo.save(A("branding", "logo-on-light.png"))

def b64(im, size):
    buf = io.BytesIO()
    im.resize((size, size), Image.LANCZOS).save(buf, "PNG", optimize=True)
    return base64.b64encode(buf.getvalue()).decode()

D, L = b64(dark_logo, 512), b64(light_logo, 512)
hexc = lambda c: "#%02x%02x%02x" % c
FONT = "'Segoe UI','Inter','Helvetica Neue',Arial,sans-serif"

def img(b, x, y, s):
    return f'<image x="{x}" y="{y}" width="{s}" height="{s}" href="data:image/png;base64,{b}"/>'

def write(path, s):
    with open(path, "w", encoding="utf-8") as f:
        f.write(s)

write(A("branding", "logo.svg"),
      f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512"><title>Odontary logo</title>{img(D,0,0,512)}</svg>\n')
def lockup(bg_text, b, fg, sub):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1100 320" width="1100" height="320"><title>Odontary</title>'
            f'{img(b,10,10,300)}<text x="330" y="175" font-family="{FONT}" font-size="120" font-weight="600" letter-spacing="2" fill="{fg}">Odontary</text>'
            f'<text x="336" y="230" font-family="{FONT}" font-size="34" letter-spacing="1" fill="{sub}">Better dental data. Better AI.</text></svg>\n')
write(A("branding", "logo-dark.svg"), lockup(None, D, hexc(LIGHT), hexc(TEAL)))
write(A("branding", "logo-light.svg"), lockup(None, L, hexc(NAVY), "#0b8a96"))
icon_svg = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1024 1024" width="1024" height="1024"><title>Odontary app icon</title>'
            f'<rect width="1024" height="1024" rx="224" fill="{hexc(NAVY)}"/>{img(D,112,112,800)}</svg>\n')
write(A("branding", "icon.svg"), icon_svg)
write(A("icons", "app-icon.svg"), icon_svg)

def icon_png(size=1024):
    im = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    m = Image.new("L", (size, size), 0)
    ImageDraw.Draw(m).rounded_rectangle((0, 0, size-1, size-1), radius=int(size*0.2188), fill=255)
    base = Image.new("RGBA", (size, size), NAVY + (255,))
    im.paste(base, (0, 0), m)
    lg = dark_logo.resize((int(size*0.78),)*2, Image.LANCZOS)
    o = (size - lg.width)//2
    im.alpha_composite(lg, (o, o))
    return im

ic = icon_png(1024)
ic.save(A("icons", "app-icon.png"))
ic.save(A("icons", "app-icon.ico"), sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
ic.save(A("icons", "app-icon.icns"))
for s in (16, 32, 48, 64, 128, 256, 512):
    ic.resize((s, s), Image.LANCZOS).save(A("icons", f"app-icon-{s}.png"))

def font(sz, bold=False):
    for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf" % ("-Bold" if bold else ""),
              "/usr/share/fonts/truetype/liberation/LiberationSans-%s.ttf" % ("Bold" if bold else "Regular")):
        if os.path.exists(p):
            return ImageFont.truetype(p, sz)
    return ImageFont.load_default()

# Stylised, synthetic dental-arch illustration (not a radiograph, no patient data).
def arch_geometry(x0, y0, w, h):
    teeth = []
    for row, sign in ((0, -1), (1, 1)):
        for i in range(16):
            t = (i + 0.5) / 16
            ang = math.pi * (0.1 + 0.8 * t)
            x = x0 + w/2 - math.cos(ang) * w/2
            y = y0 + h/2 + sign * (0.12*h + math.sin(ang) * h * 0.32) * (1 if row else 1) - sign*h*0.0
            tw = w/22 * (1.0 + 0.5 * math.sin(math.pi * t))
            th = h/6.2
            teeth.append((x - tw/2, y - th/2 if row == 0 else y - th/2, tw, th))
    return teeth

def draw_arch_png(d, x0, y0, w, h, alpha=255):
    d.rounded_rectangle((x0, y0, x0+w, y0+h), radius=14, fill=(8, 20, 33), outline=(30, 62, 90), width=2)
    for (x, y, tw, th) in arch_geometry(x0, y0, w, h):
        d.rounded_rectangle((x, y, x+tw, y+th), radius=int(tw/3), outline=(120, 150, 175), width=2, fill=(26, 48, 70))
    boxes = [(0.20, 0.18), (0.62, 0.62), (0.80, 0.20)]
    for fx, fy in boxes:
        bx, by = x0 + w*fx, y0 + h*fy
        d.rectangle((bx, by, bx + w*0.075, by + h*0.2), outline=TEAL, width=3)

def draw_arch_svg(x0, y0, w, h):
    s = (f'<rect x="{x0}" y="{y0}" width="{w}" height="{h}" rx="14" fill="#081421" stroke="#1e3e5a" stroke-width="2"/>')
    for (x, y, tw, th) in arch_geometry(x0, y0, w, h):
        s += f'<rect x="{x:.1f}" y="{y:.1f}" width="{tw:.1f}" height="{th:.1f}" rx="{tw/3:.1f}" fill="#1a3046" stroke="#7896af" stroke-width="2"/>'
    for fx, fy in [(0.20, 0.18), (0.62, 0.62), (0.80, 0.20)]:
        s += f'<rect x="{x0+w*fx:.1f}" y="{y0+h*fy:.1f}" width="{w*0.075:.1f}" height="{h*0.2:.1f}" fill="none" stroke="#16d0dc" stroke-width="3"/>'
    return s

def banner_svg(W, H, logo_px, arch):
    ax, ay, aw, ah = arch
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}"><title>Odontary - Better dental data. Better AI.</title>'
            f'<defs><linearGradient id="bg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="{hexc(NAVY)}"/><stop offset="1" stop-color="{hexc(NAVY_2)}"/></linearGradient></defs>'
            f'<rect width="{W}" height="{H}" fill="url(#bg)"/>'
            f'{img(D, 60, (H-logo_px)//2 - 70, logo_px)}'
            f'<text x="60" y="{H//2 + logo_px//2 - 40}" font-family="{FONT}" font-size="{int(H*0.17)}" font-weight="600" letter-spacing="2" fill="{hexc(LIGHT)}">Odontary</text>'
            f'<text x="64" y="{H//2 + logo_px//2 + 20}" font-family="{FONT}" font-size="{int(H*0.062)}" fill="{hexc(TEAL)}">Better dental data. Better AI.</text>'
            f'<text x="64" y="{H - 40}" font-family="{FONT}" font-size="{int(H*0.04)}" fill="{hexc(MUTED)}">Open-source dental imaging annotation and dataset engineering</text>'
            f'{draw_arch_svg(ax, ay, aw, ah)}</svg>\n')

write(A("social", "social-preview.svg"), banner_svg(1280, 640, 260, (700, 150, 520, 340)))
write(A("banners", "github-banner.svg"), banner_svg(1280, 640, 260, (700, 150, 520, 340)))
write(A("banners", "readme-banner.svg"), banner_svg(1600, 400, 190, (940, 50, 580, 300)))

# Social preview PNG, exactly 1280x640.
W, H = 1280, 640
png = Image.new("RGB", (W, H), NAVY)
g = ImageDraw.Draw(png)
for i in range(H):
    t = i / H
    g.line((0, i, W, i), fill=tuple(int(NAVY[k] + (NAVY_2[k]-NAVY[k]) * t) for k in range(3)))
png = png.convert("RGBA")
lg = dark_logo.resize((260, 260), Image.LANCZOS)
png.alpha_composite(lg, (60, (H-260)//2 - 70))
g = ImageDraw.Draw(png)
g.text((60, H//2 + 130 - 40 - 80), "Odontary", font=font(100, True), fill=LIGHT)
g.text((64, H//2 + 130 + 20 - 28), "Better dental data. Better AI.", font=font(36), fill=TEAL)
g.text((64, H - 60), "Open-source dental imaging annotation and dataset engineering", font=font(24), fill=MUTED)
draw_arch_png(g, 700, 150, 520, 340)
png.convert("RGB").save(A("social", "social-preview.png"), optimize=True)
assert Image.open(A("social", "social-preview.png")).size == (1280, 640)
print("ok")
