"""Desenha os acessórios incluídos (PNGs originais com transparência) e gera src/BuiltinAssets.h.

Uso:  python tools/make_assets.py
Requer: pillow
"""
import math
import os
from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")
SS = 2  # supersampling


def canvas(w, h):
    img = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def S(*v):
    return [x * SS for x in v]


def finish(img, name):
    w, h = img.size
    out = img.resize((w // SS, h // SS), Image.LANCZOS)
    out.save(os.path.join(ASSETS, name + ".png"), optimize=True)
    return out


def shadow(img, radius=6, alpha=90, offset=(0, 4)):
    """Sombra suave por baixo do desenho, para dar volume sobre vídeo."""
    a = img.split()[3].filter(ImageFilter.GaussianBlur(radius * SS))
    sh = Image.new("RGBA", img.size, (0, 0, 0, 0))
    sh.putalpha(a.point(lambda v: v * alpha // 255))
    base = Image.new("RGBA", img.size, (0, 0, 0, 0))
    base.alpha_composite(sh, (offset[0] * SS, offset[1] * SS))
    base.alpha_composite(img)
    return base


def cat_ears():
    img, d = canvas(1024, 460)
    for cx, flip in ((250, -1), (774, 1)):
        outer = [(cx - 190, 450), (cx + 40 * flip, 30), (cx + 190, 450)]
        inner = [(cx - 115, 430), (cx + 35 * flip, 140), (cx + 115, 430)]
        d.polygon([tuple(S(*p)) for p in outer], fill=(35, 30, 38, 255))
        d.polygon([tuple(S(*p)) for p in inner], fill=(245, 150, 180, 255))
    img = img.filter(ImageFilter.GaussianBlur(1.2 * SS))
    finish(shadow(img), "orelhas_gato")


def bunny_ears():
    img, d = canvas(720, 820)
    for cx, tilt in ((250, 12), (470, -12)):
        ear = Image.new("RGBA", img.size, (0, 0, 0, 0))
        e = ImageDraw.Draw(ear)
        e.ellipse(S(cx - 85, 40, cx + 85, 800), fill=(250, 248, 245, 255))
        e.ellipse(S(cx - 45, 120, cx + 45, 760), fill=(245, 160, 185, 255))
        ear = ear.rotate(tilt, resample=Image.BICUBIC, center=(cx * SS, 800 * SS))
        img.alpha_composite(ear)
    finish(shadow(img), "orelhas_coelho")


def sunglasses():
    img, d = canvas(1024, 380)
    gold = (212, 170, 70, 255)
    for cx in (297, 727):
        d.rounded_rectangle(S(cx - 190, 70, cx + 190, 330), radius=110 * SS, fill=gold)
        d.rounded_rectangle(S(cx - 172, 88, cx + 172, 312), radius=95 * SS, fill=(20, 22, 30, 240))
        d.ellipse(S(cx - 130, 110, cx - 40, 160), fill=(255, 255, 255, 70))
    d.rounded_rectangle(S(470, 120, 554, 150), radius=14 * SS, fill=gold)
    d.rectangle(S(0, 120, 110, 145), fill=gold)
    d.rectangle(S(914, 120, 1024, 145), fill=gold)
    finish(shadow(img, 5, 70), "oculos_sol")


def heart(d, cx, cy, r, fill):
    pts = []
    for i in range(200):
        t = 2 * math.pi * i / 200
        x = 16 * math.sin(t) ** 3
        y = -(13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t))
        pts.append(((cx + x * r / 16) * SS, (cy + y * r / 16) * SS))
    d.polygon(pts, fill=fill)


def heart_glasses():
    img, d = canvas(1024, 400)
    for cx in (297, 727):
        heart(d, cx, 200, 200, (230, 40, 110, 255))
        heart(d, cx, 205, 165, (255, 90, 150, 215))
        d.ellipse(S(cx - 110, 110, cx - 50, 150), fill=(255, 255, 255, 90))
    d.rounded_rectangle(S(480, 150, 544, 178), radius=12 * SS, fill=(230, 40, 110, 255))
    d.rectangle(S(0, 150, 100, 172), fill=(230, 40, 110, 255))
    d.rectangle(S(924, 150, 1024, 172), fill=(230, 40, 110, 255))
    finish(shadow(img, 5, 70), "oculos_coracao")


def cap():
    img, d = canvas(1024, 560)
    blue, dark = (40, 90, 200, 255), (25, 55, 140, 255)
    d.chord(S(130, 40, 894, 760), 180, 360, fill=blue)              # copa
    for x in (400, 624):                                            # costuras
        d.arc(S(x - 260, 60, x + 260, 760), 230 if x < 512 else 270, 270 if x < 512 else 310, fill=dark, width=6 * SS)
    d.line(S(512, 45, 512, 400), fill=dark, width=6 * SS)
    d.ellipse(S(492, 32, 532, 62), fill=dark)                       # botão
    d.rectangle(S(130, 360, 894, 405), fill=dark)                   # fita
    d.chord(S(60, 300, 964, 560), 0, 180, fill=(30, 70, 170, 255))  # pala
    d.chord(S(60, 300, 964, 520), 0, 180, fill=blue)
    finish(shadow(img), "bone")


def crown():
    img, d = canvas(800, 520)
    gold, dark = (240, 190, 40, 255), (190, 135, 20, 255)
    pts = [(60, 500), (60, 150), (210, 320), (400, 60), (590, 320), (740, 150), (740, 500)]
    d.polygon([tuple(S(*p)) for p in pts], fill=gold)
    d.rectangle(S(60, 420, 740, 500), fill=dark)
    for x, y, c in ((60, 150, (220, 40, 60)), (400, 60, (60, 140, 230)), (740, 150, (220, 40, 60))):
        d.ellipse(S(x - 34, y - 34, x + 34, y + 34), fill=c + (255,))
    for x, c in ((210, (60, 180, 90)), (400, (220, 40, 60)), (590, (60, 180, 90))):
        d.ellipse(S(x - 30, 430, x + 30, 490), fill=c + (255,))
    finish(shadow(img), "coroa")


def carnival_mask():
    img, d = canvas(1024, 440)
    purple, gold = (110, 40, 160, 255), (235, 185, 60, 255)
    body = [(20, 140), (200, 40), (420, 80), (512, 150), (604, 80), (824, 40), (1004, 140),
            (960, 300), (760, 400), (580, 330), (512, 290), (444, 330), (264, 400), (64, 300)]
    d.polygon([tuple(S(*p)) for p in body], fill=gold)
    inner = [(60, 150), (210, 70), (415, 105), (512, 175), (609, 105), (814, 70), (964, 150),
             (925, 285), (755, 375), (585, 310), (512, 270), (439, 310), (269, 375), (99, 285)]
    d.polygon([tuple(S(*p)) for p in inner], fill=purple)
    for cx in (307, 717):
        d.ellipse(S(cx - 120, 150, cx + 120, 290), fill=gold)
        d.ellipse(S(cx - 105, 162, cx + 105, 278), fill=(0, 0, 0, 0))
    # olhos transparentes: apagar o centro
    mask = Image.new("L", img.size, 255)
    md = ImageDraw.Draw(mask)
    for cx in (307, 717):
        md.ellipse(S(cx - 105, 162, cx + 105, 278), fill=0)
    img.putalpha(ImageChops.darker(img.split()[3], mask))
    finish(shadow(img), "mascara_carnaval")


def clown_nose():
    img, d = canvas(300, 300)
    d.ellipse(S(20, 20, 280, 280), fill=(205, 20, 30, 255))
    d.ellipse(S(40, 30, 270, 260), fill=(235, 35, 45, 255))
    d.ellipse(S(80, 60, 150, 120), fill=(255, 255, 255, 170))
    img = img.filter(ImageFilter.GaussianBlur(1.5 * SS))
    finish(shadow(img, 8, 110), "nariz_palhaco")


def moustache():
    img, d = canvas(900, 300)
    brown = (60, 38, 25, 255)
    for side in (-1, 1):
        lobe = Image.new("RGBA", img.size, (0, 0, 0, 0))
        ld = ImageDraw.Draw(lobe)
        cx = 450 + side * 175
        ld.ellipse(S(cx - 175, 140, cx + 175, 250), fill=brown)
        lobe = lobe.rotate(side * 12, resample=Image.BICUBIC, center=(450 * SS, 200 * SS))
        img.alpha_composite(lobe)
    d.ellipse(S(395, 150, 505, 245), fill=brown)
    img = img.filter(ImageFilter.GaussianBlur(1.0 * SS))
    finish(shadow(img, 4, 70), "bigode")


# nome PT, nome EN, ficheiro, âncora, ponto da imagem (0-1), posição (distâncias entre olhos), largura (distâncias entre olhos)
BUILTINS = [
    ("Orelhas de gato", "Cat ears",    "orelhas_gato",     "ANCHOR_EYES",  (0.5, 0.97), (0.0, -1.05), 3.2),
    ("Orelhas de coelho", "Bunny ears",  "orelhas_coelho",   "ANCHOR_EYES",  (0.5, 0.97), (0.0, -1.15), 2.0),
    ("Oculos de sol", "Sunglasses",      "oculos_sol",       "ANCHOR_EYES",  (0.5, 0.53), (0.0, 0.0),   2.55),
    ("Oculos coracao", "Heart glasses",     "oculos_coracao",   "ANCHOR_EYES",  (0.5, 0.50), (0.0, 0.0),   2.55),
    ("Bone", "Cap",               "bone",             "ANCHOR_EYES",  (0.5, 0.72), (0.0, -0.75), 3.3),
    ("Coroa", "Crown",              "coroa",            "ANCHOR_EYES",  (0.5, 0.97), (0.0, -1.25), 2.3),
    ("Mascara carnaval", "Carnival mask",   "mascara_carnaval", "ANCHOR_EYES",  (0.5, 0.50), (0.0, 0.0),   2.5),
    ("Nariz de palhaco", "Clown nose",   "nariz_palhaco",    "ANCHOR_NOSE",  (0.5, 0.50), (0.0, 0.0),   0.75),
    ("Bigode", "Moustache",             "bigode",           "ANCHOR_MOUTH", (0.5, 0.55), (0.0, -0.42), 1.8),
]


def write_header():
    lines = ["// Gerado por tools/make_assets.py - não editar à mão.", "#pragma once", '#include "Accessories.h"', ""]
    for _, _, f, *_ in BUILTINS:
        data = open(os.path.join(ASSETS, f + ".png"), "rb").read()
        lines.append(f"static const unsigned char kPng_{f}[] = {{")
        for i in range(0, len(data), 24):
            lines.append("\t" + ",".join(str(b) for b in data[i:i + 24]) + ",")
        lines.append("};")
    lines.append("")
    lines.append("static const BuiltinAccessory kBuiltinAccessories[] = {")
    for name, name_en, f, anchor, (px, py), (ox, oy), w in BUILTINS:
        lines.append(f'\t{{ "{name}", "{name_en}", kPng_{f}, sizeof( kPng_{f} ), {anchor}, {px}f, {py}f, {ox}f, {oy}f, {w}f }},')
    lines.append("};")
    lines.append("static const int kNumBuiltinAccessories = (int)( sizeof( kBuiltinAccessories ) / sizeof( kBuiltinAccessories[ 0 ] ) );")
    open(os.path.join(ROOT, "src", "BuiltinAssets.h"), "w", encoding="utf-8").write("\n".join(lines) + "\n")


if __name__ == "__main__":
    os.makedirs(ASSETS, exist_ok=True)
    cat_ears(); bunny_ears(); sunglasses(); heart_glasses(); cap(); crown()
    carnival_mask(); clown_nose(); moustache()
    write_header()
    print("ok")
