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


# ---------------------------------------------------------------- Natal / Ano Novo

def star_points(cx, cy, r_out, r_in, n=5, rot=-90):
    pts = []
    for i in range(n * 2):
        r = r_out if i % 2 == 0 else r_in
        a = math.radians(rot + i * 180 / n)
        pts.append(((cx + r * math.cos(a)) * SS, (cy + r * math.sin(a)) * SS))
    return pts


def fur(d, x0, x1, y0, y1, col=(248, 248, 246, 255)):
    """Faixa de pelo branco com rebordo fofo."""
    r = (y1 - y0) / 2
    d.rounded_rectangle(S(x0, y0, x1, y1), radius=r * SS, fill=col)
    x = x0
    while x <= x1:
        d.ellipse(S(x - r * 0.55, y0 - r * 0.25, x + r * 0.55, y0 + r * 0.85), fill=col)
        d.ellipse(S(x - r * 0.55, y1 - r * 0.85, x + r * 0.55, y1 + r * 0.25), fill=col)
        x += r * 0.9


def find_font(size):
    from PIL import ImageFont
    for f in ("/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf",
              "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
              "C:/Windows/Fonts/arialbd.ttf", "/Library/Fonts/Arial Bold.ttf"):
        if os.path.exists(f):
            return ImageFont.truetype(f, size)
    return ImageFont.load_default(size=size)


def santa_hat():
    img, d = canvas(900, 720)
    red, dark = (205, 30, 40, 255), (150, 18, 28, 255)
    body = [(110, 600), (200, 380), (330, 190), (470, 90), (620, 80), (760, 170), (800, 260),
            (720, 230), (620, 210), (560, 260), (640, 420), (790, 600)]
    d.polygon([tuple(S(*p)) for p in body], fill=red)
    d.polygon([tuple(S(*p)) for p in [(560, 260), (640, 420), (790, 600), (690, 600), (590, 380)]], fill=dark)
    fur(d, 70, 830, 560, 690)
    d.ellipse(S(720, 170, 880, 330), fill=(250, 250, 248, 255))
    finish(shadow(img), "gorro_pai_natal")


def elf_hat():
    img, d = canvas(900, 760)
    green, dark = (40, 150, 70, 255), (25, 105, 50, 255)
    body = [(120, 640), (180, 420), (300, 230), (300, 120), (210, 60), (120, 90), (150, 50), (250, 30),
            (380, 120), (520, 330), (650, 520), (780, 640)]
    d.polygon([tuple(S(*p)) for p in body], fill=green)
    d.polygon([tuple(S(*p)) for p in [(380, 120), (520, 330), (650, 520), (780, 640), (640, 640), (440, 330)]], fill=dark)
    # faixa às riscas
    band = Image.new("RGBA", img.size, (0, 0, 0, 0))
    bd = ImageDraw.Draw(band)
    for i, x in enumerate(range(60, 860, 50)):
        bd.polygon([tuple(S(*p)) for p in [(x, 730), (x + 50, 730), (x + 110, 590), (x + 60, 590)]],
                   fill=(220, 30, 40, 255) if i % 2 == 0 else (250, 250, 245, 255))
    m = Image.new("L", img.size, 0)
    ImageDraw.Draw(m).rounded_rectangle(S(80, 600, 820, 720), radius=40 * SS, fill=255)
    band.putalpha(ImageChops.darker(band.split()[3], m))
    img.alpha_composite(band)
    # guizo
    d.ellipse(S(90, 70, 170, 150), fill=(240, 195, 50, 255))
    d.ellipse(S(108, 84, 135, 108), fill=(255, 240, 170, 255))
    d.line(S(105, 125, 155, 125), fill=(150, 110, 20, 255), width=6 * SS)
    finish(shadow(img), "gorro_duende")


def antlers():
    img, d = canvas(1000, 700)
    brown, band = (125, 82, 45, 255), (70, 45, 30, 255)
    w = 34 * SS
    for side in (-1, 1):
        def P(x, y):
            return ((500 + side * x) * SS, y * SS)
        main = [P(140, 590), P(160, 470), P(230, 330), P(300, 200), P(330, 70)]
        d.line(main, fill=brown, width=w, joint="curve")
        for a, b in (((230, 330), (370, 270)), ((300, 200), (420, 150)), ((370, 270), (420, 210)),
                     ((160, 470), (90, 380)), ((300, 200), (240, 110))):
            d.line([P(*a), P(*b)], fill=brown, width=int(w * 0.75), joint="curve")
        # orelha
        ear = [P(120, 590), P(230, 520), P(260, 560), P(170, 610)]
        d.polygon(ear, fill=(150, 100, 60, 255))
    d.arc(S(230, 540, 770, 820), 190, 350, fill=band, width=30 * SS)
    finish(shadow(img), "chifres_rena")


def reindeer_nose():
    img, d = canvas(360, 360)
    for r, a in ((175, 40), (150, 60), (125, 90)):
        d.ellipse(S(180 - r, 180 - r, 180 + r, 180 + r), fill=(255, 60, 50, a))
    img = img.filter(ImageFilter.GaussianBlur(12 * SS))
    d = ImageDraw.Draw(img)
    d.ellipse(S(75, 75, 285, 285), fill=(210, 15, 25, 255))
    d.ellipse(S(90, 82, 280, 272), fill=(240, 40, 40, 255))
    d.ellipse(S(120, 105, 180, 155), fill=(255, 255, 255, 190))
    finish(img, "nariz_rena")


def santa_beard():
    img, d = canvas(900, 820)
    white, shade = (250, 250, 248, 255), (225, 225, 228, 255)
    d.ellipse(S(130, 120, 770, 790), fill=shade)
    for x, y, r in ((200, 330, 110), (700, 330, 110), (230, 520, 130), (670, 520, 130), (330, 660, 130),
                    (570, 660, 130), (450, 700, 120), (450, 520, 200), (140, 200, 80), (760, 200, 80)):
        d.ellipse(S(x - r, y - r, x + r, y + r), fill=white)
    # bigode
    for side in (-1, 1):
        cx = 450 + side * 120
        d.ellipse(S(cx - 140, 190, cx + 140, 300), fill=white)
        d.ellipse(S(cx - 130, 230, cx + 130, 310), fill=shade)
        d.ellipse(S(cx - 135, 200, cx + 135, 290), fill=white)
    # boca transparente
    m = Image.new("L", img.size, 255)
    ImageDraw.Draw(m).ellipse(S(375, 300, 525, 370), fill=0)
    img.putalpha(ImageChops.darker(img.split()[3], m))
    img = img.filter(ImageFilter.GaussianBlur(1.2 * SS))
    finish(shadow(img, 6, 70), "barba_pai_natal")


def holly_leaf(d, cx, cy, length, angle, col):
    pts = []
    n = 7
    for i in range(n * 2 + 1):
        t = i / (n * 2)
        x = (t - 0.5) * length
        w = math.sin(math.pi * t) * length * 0.26 * (1.25 if i % 2 else 0.8)
        pts.append((x, -w))
    for i in range(n * 2, -1, -1):
        t = i / (n * 2)
        x = (t - 0.5) * length
        w = math.sin(math.pi * t) * length * 0.26 * (1.25 if i % 2 else 0.8)
        pts.append((x, w))
    a = math.radians(angle)
    d.polygon([((cx + x * math.cos(a) - y * math.sin(a)) * SS, (cy + x * math.sin(a) + y * math.cos(a)) * SS)
               for x, y in pts], fill=col)


def holly_headband():
    img, d = canvas(1000, 460)
    d.arc(S(40, 140, 960, 900), 195, 345, fill=(30, 100, 45, 255), width=24 * SS)
    for cx, cy, ang in ((380, 150, -150), (470, 120, -100), (560, 140, -40), (430, 210, 160), (530, 215, 20)):
        holly_leaf(d, cx, cy, 190, ang, (35, 130, 55, 255))
        holly_leaf(d, cx, cy, 150, ang, (50, 160, 70, 255))
    for x, y in ((470, 195), (505, 175), (500, 220), (440, 175)):
        d.ellipse(S(x - 26, y - 26, x + 26, y + 26), fill=(205, 20, 35, 255))
        d.ellipse(S(x - 14, y - 16, x - 2, y - 4), fill=(255, 255, 255, 170))
    finish(shadow(img), "tiara_azevinho")


def gift_bow():
    img, d = canvas(760, 460)
    red, dark = (215, 30, 45, 255), (160, 15, 30, 255)
    for side in (-1, 1):
        loop = Image.new("RGBA", img.size, (0, 0, 0, 0))
        ld = ImageDraw.Draw(loop)
        cx = 380 + side * 170
        ld.ellipse(S(cx - 170, 120, cx + 170, 330), fill=red)
        ld.ellipse(S(cx - 100, 175, cx + 100, 275), fill=dark)
        loop = loop.rotate(side * -14, resample=Image.BICUBIC, center=(380 * SS, 230 * SS))
        img.alpha_composite(loop)
        d = ImageDraw.Draw(img)
        d.polygon([tuple(S(*p)) for p in [(380, 250), (380 + side * 90, 450), (380 + side * 150, 420), (380 + side * 40, 240)]], fill=red)
    d.rounded_rectangle(S(320, 175, 440, 295), radius=30 * SS, fill=dark)
    d.rounded_rectangle(S(330, 185, 430, 285), radius=26 * SS, fill=red)
    finish(shadow(img), "laco_presente")


def party_hat():
    img, d = canvas(520, 780)
    cone = Image.new("RGBA", img.size, (0, 0, 0, 0))
    cd = ImageDraw.Draw(cone)
    cols = [(60, 140, 230, 255), (250, 200, 50, 255), (230, 60, 120, 255)]
    for i in range(-10, 20):
        y = i * 70
        cd.polygon([tuple(S(*p)) for p in [(0, y), (520, y - 200), (520, y - 130), (0, y + 70)]], fill=cols[i % 3])
    m = Image.new("L", img.size, 0)
    ImageDraw.Draw(m).polygon([tuple(S(*p)) for p in [(260, 90), (60, 720), (460, 720)]], fill=255)
    cone.putalpha(ImageChops.darker(cone.split()[3], m))
    img.alpha_composite(cone)
    d = ImageDraw.Draw(img)
    for i in range(14):
        a = math.radians(i * 360 / 14)
        d.line(S(260, 90, 260 + 85 * math.cos(a), 90 + 85 * math.sin(a)), fill=cols[i % 3], width=14 * SS)
    d.ellipse(S(225, 55, 295, 125), fill=(250, 250, 250, 255))
    fur(d, 50, 470, 700, 760, (245, 215, 80, 255))
    finish(shadow(img), "chapeu_festa")


def glasses_2027():
    img, d = canvas(1100, 560)
    gold, dgold = (240, 190, 50, 255), (170, 125, 20, 255)
    font = find_font(250 * SS)
    bb = d.textbbox((0, 0), "2027", font=font, stroke_width=10 * SS)
    x = (1100 * SS - (bb[2] - bb[0])) / 2 - bb[0]
    tl = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(tl).text((x, 5 * SS - bb[1] + 10 * SS), "2027", font=font, fill=gold, stroke_width=10 * SS, stroke_fill=dgold)
    img.alpha_composite(tl)
    d = ImageDraw.Draw(img)
    for cx in (319, 781):
        d.ellipse(S(cx - 185, 205, cx + 185, 555), fill=gold)
        d.ellipse(S(cx - 160, 230, cx + 160, 530), fill=(25, 20, 40, 225))
        d.ellipse(S(cx - 95, 290, cx - 35, 340), fill=(255, 255, 255, 80))
    d.rounded_rectangle(S(480, 360, 620, 395), radius=15 * SS, fill=gold)
    d.rectangle(S(0, 360, 140, 390), fill=gold)
    d.rectangle(S(960, 360, 1100, 390), fill=gold)
    for x, y, r in ((90, 200, 34), (1010, 190, 40), (550, 470, 26), (980, 520, 22), (110, 520, 24)):
        d.polygon(star_points(x, y, r, r * 0.45), fill=(255, 230, 120, 255))
    finish(shadow(img, 5, 80), "oculos_2027")


def top_hat():
    img, d = canvas(720, 660)
    black, gold = (25, 25, 30, 255), (235, 185, 50, 255)
    d.polygon([tuple(S(*p)) for p in [(175, 70), (545, 70), (525, 540), (195, 540)]], fill=black)
    d.ellipse(S(175, 40, 545, 100), fill=(45, 45, 55, 255))
    d.rectangle(S(190, 420, 530, 495), fill=gold)
    d.ellipse(S(30, 500, 690, 640), fill=black)
    d.ellipse(S(60, 505, 660, 590), fill=(40, 40, 48, 255))
    d.polygon([tuple(S(*p)) for p in [(190, 420), (530, 420), (528, 470), (192, 470)]], fill=gold)
    for x, y, r in ((560, 130, 40), (140, 260, 28), (600, 330, 24), (300, 170, 20)):
        d.polygon(star_points(x, y, r, r * 0.4, 4, -90), fill=(255, 245, 200, 255))
    finish(shadow(img), "cartola_dourada")


def star_headband():
    img, d = canvas(1000, 640)
    band = (230, 180, 40, 255)
    d.arc(S(60, 420, 940, 1000), 195, 345, fill=band, width=22 * SS)
    for x0, x1, y1, r, col in ((280, 200, 140, 70, (255, 215, 60)), (420, 400, 60, 85, (250, 250, 250)),
                               (580, 600, 60, 85, (255, 215, 60)), (720, 800, 140, 70, (250, 250, 250)),
                               (500, 500, 230, 50, (255, 120, 170))):
        pts = []
        for i in range(41):
            t = i / 40
            y = 470 - (470 - y1) * t
            x = x0 + (x1 - x0) * t + math.sin(t * math.pi * 6) * 14
            pts.append((x * SS, y * SS))
        d.line(pts, fill=(200, 160, 40, 255), width=7 * SS, joint="curve")
        d.polygon(star_points(x1, y1, r, r * 0.45), fill=(200, 150, 30, 255))
        d.polygon(star_points(x1, y1 - 3, r * 0.86, r * 0.39), fill=col + (255,))
    finish(shadow(img), "tiara_estrelas")


def plugin_thumbnail():
    """Ícone do plugin no browser de efeitos do Resolume (160x90, opaco)."""
    W, H = 160, 90
    img, d = canvas(W, H)
    for y in range(H):
        t = y / H
        d.rectangle(S(0, y, W, y + 1), fill=(int(25 + 25 * t), int(30 + 20 * t), int(60 + 40 * t), 255))
    d.ellipse(S(52, 26, 108, 86), fill=(240, 200, 165, 255))
    for x in (69, 91):
        d.ellipse(S(x - 4, 50, x + 4, 58), fill=(40, 30, 30, 255))
        d.ellipse(S(x - 3, 50, x + 3, 56), fill=(70, 230, 110, 255))
    d.arc(S(68, 58, 92, 76), 20, 160, fill=(150, 60, 60, 255), width=3 * SS)
    d.ellipse(S(75, 59, 85, 68), fill=(220, 40, 45, 255))
    # gorro
    d.polygon([tuple(S(*p)) for p in [(52, 38), (70, 10), (100, 6), (122, 24), (108, 38)]], fill=(205, 30, 40, 255))
    d.rounded_rectangle(S(46, 32, 114, 44), radius=6 * SS, fill=(248, 248, 246, 255))
    d.ellipse(S(114, 16, 132, 34), fill=(248, 248, 246, 255))
    for x, y, r in ((22, 20, 7), (138, 66, 6), (28, 70, 5)):
        d.polygon(star_points(x, y, r, r * 0.45), fill=(255, 220, 90, 255))
    out = img.resize((W, H), Image.LANCZOS)
    out.save(os.path.join(ASSETS, "_thumbnail.png"))
    return out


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

# Natal e Ano Novo (aparecem depois de um separador na lista)
FESTIVE = [
    ("Gorro Pai Natal",   "Santa hat",        "gorro_pai_natal", "ANCHOR_EYES",  (0.5, 0.88), (0.0, -0.80), 3.4),
    ("Gorro de duende",   "Elf hat",          "gorro_duende",    "ANCHOR_EYES",  (0.5, 0.88), (0.0, -0.80), 3.4),
    ("Chifres de rena",   "Reindeer antlers", "chifres_rena",    "ANCHOR_EYES",  (0.5, 0.88), (0.0, -1.15), 3.6),
    ("Nariz de rena",     "Reindeer nose",    "nariz_rena",      "ANCHOR_NOSE",  (0.5, 0.50), (0.0, 0.0),   1.35),
    ("Barba Pai Natal",   "Santa beard",      "barba_pai_natal", "ANCHOR_MOUTH", (0.5, 0.41), (0.0, 0.10),  3.8),
    ("Tiara de azevinho", "Holly headband",   "tiara_azevinho",  "ANCHOR_EYES",  (0.5, 0.80), (0.0, -1.05), 3.9),
    ("Laco de presente",  "Gift bow",         "laco_presente",   "ANCHOR_EYES",  (0.5, 0.85), (0.0, -1.60), 2.6),
    ("Chapeu de festa",   "Party hat",        "chapeu_festa",    "ANCHOR_EYES",  (0.5, 0.94), (0.0, -1.20), 2.1),
    ("Oculos 2027",       "2027 glasses",     "oculos_2027",     "ANCHOR_EYES",  (0.5, 0.68), (0.0, 0.0),   2.9),
    ("Cartola dourada",   "Gold top hat",     "cartola_dourada", "ANCHOR_EYES",  (0.5, 0.86), (0.0, -1.00), 3.0),
    ("Tiara de estrelas", "Star headband",    "tiara_estrelas",  "ANCHOR_EYES",  (0.5, 0.80), (0.0, -1.05), 3.9),
]


def write_header():
    lines = ["// Gerado por tools/make_assets.py - não editar à mão.", "#pragma once", '#include "Accessories.h"', ""]
    for _, _, f, *_ in BUILTINS + FESTIVE:
        data = open(os.path.join(ASSETS, f + ".png"), "rb").read()
        lines.append(f"static const unsigned char kPng_{f}[] = {{")
        for i in range(0, len(data), 24):
            lines.append("\t" + ",".join(str(b) for b in data[i:i + 24]) + ",")
        lines.append("};")
    lines.append("")
    lines.append("static const BuiltinAccessory kBuiltinAccessories[] = {")
    for name, name_en, f, anchor, (px, py), (ox, oy), w in BUILTINS + FESTIVE:
        lines.append(f'\t{{ "{name}", "{name_en}", kPng_{f}, sizeof( kPng_{f} ), {anchor}, {px}f, {py}f, {ox}f, {oy}f, {w}f }},')
    lines.append("};")
    lines.append(f"static const int kFirstFestiveAccessory = {len(BUILTINS)};")
    lines.append("static const int kNumBuiltinAccessories = (int)( sizeof( kBuiltinAccessories ) / sizeof( kBuiltinAccessories[ 0 ] ) );")
    th = Image.open(os.path.join(ASSETS, "_thumbnail.png")).convert("RGBA")
    raw = th.tobytes()
    lines.append("")
    lines.append(f"static const unsigned kThumbnailWidth = {th.width}, kThumbnailHeight = {th.height};")
    lines.append("static const unsigned char kThumbnailRGBA[] = {")
    for i in range(0, len(raw), 32):
        lines.append("\t" + ",".join(str(b) for b in raw[i:i + 32]) + ",")
    lines.append("};")
    open(os.path.join(ROOT, "src", "BuiltinAssets.h"), "w", encoding="utf-8").write("\n".join(lines) + "\n")


if __name__ == "__main__":
    os.makedirs(ASSETS, exist_ok=True)
    cat_ears(); bunny_ears(); sunglasses(); heart_glasses(); cap(); crown()
    carnival_mask(); clown_nose(); moustache()
    santa_hat(); elf_hat(); antlers(); reindeer_nose(); santa_beard(); holly_headband()
    gift_bow(); party_hat(); glasses_2027(); top_hat(); star_headband()
    plugin_thumbnail()
    write_header()
    print("ok")
