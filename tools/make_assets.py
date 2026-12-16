#!/usr/bin/env python3
"""Genera los paneles (faceN.png) y las fichas (tileN.png) de los modulos 21 a 29
con el mismo estilo que los modulos anteriores, y reescribe el rotulo de marca de fondo.png.

Uso (desde la carpeta del proyecto):  python3 tools/make_assets.py
Necesita: pip install pillow numpy scipy
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
from scipy.ndimage import gaussian_filter1d

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")
rng = np.random.default_rng(44)

FONT_DIRS = ["/usr/share/fonts/truetype/liberation", "/usr/share/fonts/opentype/inter",
             "/usr/share/fonts/truetype/google-fonts/ofl/montserrat",
             "/usr/share/fonts/truetype/google-fonts"]


def font(name, size):
    for d in FONT_DIRS:
        p = os.path.join(d, name)
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    raise SystemExit("Falta la fuente " + name)


# (n, nombre panel, subtitulo panel, nombre ficha, categoria ficha, color modulo, color del cuerpo, icono)
MODULES = [
    (21, "REVERB SALAS", "ROOM REVERB",     "Reverb Salas",   "REVERB",    (0x00, 0xb3, 0xa4), (24, 78, 80),   "reverb"),
    (22, "DELAY",        "STEREO DELAY",    "Delay",          "DELAY",     (0xff, 0x6e, 0xc7), (96, 40, 84),   "delay"),
    (23, "REDUCTOR",     "NOISE REDUCER",   "Reductor Ruido", "LIMPIEZA",  (0x9a, 0xd6, 0x5a), (58, 82, 40),   "ruido"),
    (24, "REDUCTOR R.",  "BREATH CONTROL",  "Reductor Resp.", "LIMPIEZA",  (0x7a, 0xd4, 0xa0), (44, 84, 66),   "resp"),
    (25, "EQ DINAMICO",  "DYNAMIC EQ",      "EQ Dinamico",    "ECUALIZADOR", (0x4b, 0xe3, 0xd0), (30, 70, 78), "eqdin"),
    (26, "COMP PARALELO", "PARALLEL COMP",  "Comp Paralelo",  "COMPRESOR", (0xf2, 0x5c, 0x54), (112, 40, 40),  "parallel"),
    (27, "DOUBLER",      "VOCAL DOUBLER",   "Doubler",        "ESTEREO",   (0xb4, 0x8c, 0xff), (66, 52, 112),  "doubler"),
    (28, "ENSANCHADOR",  "STEREO WIDENER",  "Ensanchador",    "ESTEREO",   (0x5f, 0xd0, 0xff), (44, 84, 120),  "widener"),
    (29, "FILTRO",       "HP / LP FILTER",  "Filtro",         "FILTRO",    (0xe0, 0xe0, 0xff), (92, 94, 112),  "filtro"),
]
# Los modulos con medidor de reduccion dibujan la aguja por codigo y no llevan ventana de pantalla.
HAS_GR = {"ruido", "resp", "eqdin", "parallel"}

SS = 4  # supersampling para los dibujos


def clampi(a):
    return np.clip(a, 0, 255).astype(np.uint8)


def glow(img, radius=3, strength=1.0):
    """Suma un halo suave a una imagen RGB (para el aspecto neon de los iconos)."""
    blur = img.filter(ImageFilter.GaussianBlur(radius))
    return ImageChops.add(img, blur.point(lambda v: int(v * strength)))


# ----------------------------------------------------------------------------- metal
def brushed(w, h, base, grain=7.0, streak=11.0, top=1.16, bottom=0.72):
    """Metal cepillado: vetas horizontales largas + grano fino + degradado vertical."""
    base = np.array(base, dtype=float)
    rows = gaussian_filter1d(rng.normal(size=(h, w)), sigma=34, axis=1)
    rows /= rows.std() + 1e-9
    fine = rng.normal(size=(h, w))
    fine = gaussian_filter1d(fine, sigma=0.8, axis=1)
    vgrad = np.linspace(top, bottom, h)[:, None]
    lum = vgrad * (1.0 + (streak * rows + grain * fine) / 100.0)
    # rayas anchas muy suaves (cambios de brillo a lo largo)
    band = gaussian_filter1d(rng.normal(size=(h, 1)), sigma=3, axis=0)
    lum = lum + band * 0.05
    out = base[None, None, :] * lum[:, :, None]
    return out


def screw(draw, cx, cy, r=6):
    """Tornillo con ranura en cruz (se dibuja ya ampliado)."""
    draw.ellipse([cx - r - 2, cy - r - 2, cx + r + 2, cy + r + 2], fill=(8, 8, 9))
    draw.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(58, 58, 64))
    draw.ellipse([cx - r + 2, cy - r + 1, cx + r - 1, cy + r - 2], fill=(30, 30, 34))
    draw.arc([cx - r, cy - r, cx + r, cy + r], 200, 300, fill=(150, 150, 160), width=2)
    draw.line([cx - r * 0.65, cy, cx + r * 0.65, cy], fill=(6, 6, 7), width=max(2, r // 3))
    draw.line([cx, cy - r * 0.65, cx, cy + r * 0.65], fill=(6, 6, 7), width=max(2, r // 3))


def text_c(draw, xy, txt, fnt, fill, anchor="mm", shadow=True):
    x, y = xy
    if shadow:
        draw.text((x + SS, y + SS), txt, font=fnt, fill=(0, 0, 0, 170), anchor=anchor)
    draw.text((x, y), txt, font=fnt, fill=fill, anchor=anchor)


def fit_font(name, txt, max_w, start, minimum=8):
    size = start
    while size > minimum:
        f = font(name, size)
        if f.getlength(txt) <= max_w:
            return f
        size -= 1
    return font(name, minimum)


# ----------------------------------------------------------------------------- iconos
def icon(kind, w, h, col):
    """Dibuja el icono de un modulo en una imagen RGB de w x h (ya con supersampling interno)."""
    W, H = w * SS, h * SS
    im = Image.new("RGB", (W, H), (6, 10, 14))
    d = ImageDraw.Draw(im)
    c = tuple(col)
    dim = tuple(int(v * 0.25) for v in c)
    lw = max(2, int(2.2 * SS))
    # rejilla tenue
    for i in range(1, 6):
        d.line([i * W / 6, 0, i * W / 6, H], fill=tuple(int(v * 0.10) for v in c), width=SS)
    for i in range(1, 4):
        d.line([0, i * H / 4, W, i * H / 4], fill=tuple(int(v * 0.10) for v in c), width=SS)
    mid = H / 2
    xs = np.linspace(0, W, 400)

    if kind == "reverb":                      # impulso y cola que decae
        n = 22
        for i in range(n):
            x = W * (0.08 + 0.86 * i / (n - 1))
            a = (1 - i / (n - 1)) ** 1.7
            hh = H * 0.42 * a * (0.55 + 0.45 * abs(np.sin(i * 1.9)))
            if i == 0:
                hh = H * 0.42
            d.rounded_rectangle([x - 1.3 * SS, mid - hh, x + 1.3 * SS, mid + hh], radius=SS, fill=c)
    elif kind == "delay":                     # eco que se repite y se apaga
        for i, a in enumerate([1.0, 0.66, 0.43, 0.28, 0.18]):
            x = W * (0.12 + 0.19 * i)
            hh = H * 0.40 * a
            d.rounded_rectangle([x - 3 * SS, mid - hh, x + 3 * SS, mid + hh], radius=2 * SS,
                                fill=tuple(int(v * (0.35 + 0.65 * a)) for v in c))
    elif kind == "ruido":                     # senal con ruido que se limpia
        pts = []
        for x in xs:
            t = x / W
            noise = (1 - np.clip((t - 0.35) / 0.3, 0, 1)) * rng.normal() * 0.16
            y = mid - H * 0.30 * np.sin(t * 6.5 * np.pi) + noise * H
            pts.append((x, y))
        d.line(pts, fill=c, width=lw, joint="curve")
    elif kind == "resp":                      # forma de onda con soplidos pequenos entre palabras
        n = 38
        for i in range(n):
            x = W * (0.05 + 0.90 * i / (n - 1))
            t = i / (n - 1)
            voiced = 0.5 + 0.5 * np.sin(t * 3 * np.pi * 2 - 1.2)
            a = 0.12 if voiced < 0.45 else 0.35 + 0.55 * voiced
            hh = H * 0.42 * a * (0.7 + 0.3 * abs(np.sin(i * 2.3)))
            colr = tuple(int(v * 0.4) for v in c) if voiced < 0.45 else c
            d.rounded_rectangle([x - 1.2 * SS, mid - hh, x + 1.2 * SS, mid + hh], radius=SS, fill=colr)
    elif kind == "eqdin":                     # curva con campana que se hunde y umbral
        def bell(x, c0, wd, amt): return amt * np.exp(-((np.log(x + 1e-3) - c0) ** 2) / wd)
        pts, ghost = [], []
        for x in xs:
            t = x / W
            base = -0.05 + bell(t, np.log(0.55), 0.18, 0.30)
            cut = base - bell(t, np.log(0.55), 0.18, 0.30) * 0.0
            pts.append((x, mid - H * (0.15 + bell(t, np.log(0.55), 0.10, -0.26))))
            ghost.append((x, mid - H * (0.15 + bell(t, np.log(0.55), 0.10, 0.20))))
        d.line(ghost, fill=dim, width=SS)
        d.line(pts, fill=c, width=lw, joint="curve")
        d.line([W * 0.05, mid + H * 0.22, W * 0.95, mid + H * 0.22], fill=tuple(int(v * 0.55) for v in c), width=SS)
    elif kind == "parallel":                  # senal seca + comprimida en paralelo
        a, b = [], []
        for x in xs:
            t = x / W
            env = 0.35 + 0.65 * abs(np.sin(t * 2.6 * np.pi))
            s = np.sin(t * 30 * np.pi)
            a.append((x, mid - H * 0.34 * env * s))
            b.append((x, mid - H * 0.34 * min(env * 2.3, 0.9) * 0.55 * s))
        d.line(a, fill=dim, width=SS)
        d.line(b, fill=c, width=lw, joint="curve")
    elif kind == "doubler":                   # dos tomas ligeramente desfasadas
        for k, (ph, amp, cc) in enumerate([(0.0, 0.30, c), (0.55, 0.26, tuple(int(v * 0.6) for v in c))]):
            pts = [(x, mid - H * amp * np.sin(x / W * 5.5 * np.pi + ph) * (0.6 + 0.4 * np.sin(x / W * np.pi))) for x in xs]
            d.line(pts, fill=cc, width=lw, joint="curve")
    elif kind == "widener":                   # campo estereo abierto
        cx = W / 2
        d.ellipse([cx - W * 0.40, mid - H * 0.34, cx + W * 0.40, mid + H * 0.34], outline=c, width=lw)
        d.ellipse([cx - W * 0.20, mid - H * 0.34, cx + W * 0.20, mid + H * 0.34], outline=dim, width=SS)
        for s in (-1, 1):
            x0 = cx + s * W * 0.43
            d.line([x0, mid, x0 + s * W * 0.08, mid], fill=c, width=lw)
            d.polygon([(x0 + s * W * 0.10, mid), (x0 + s * W * 0.05, mid - H * 0.09), (x0 + s * W * 0.05, mid + H * 0.09)], fill=c)
        d.line([cx, mid - H * 0.38, cx, mid + H * 0.38], fill=dim, width=SS)
    elif kind == "filtro":                    # respuesta paso alto + paso bajo
        def resp(t):
            f = 20 * (1000 ** t)
            hp = 1 / np.sqrt(1 + (150 / f) ** 4)
            lp = 1 / np.sqrt(1 + (f / 9000) ** 4)
            return hp * lp
        pts = [(x, H * 0.82 - H * 0.62 * resp(x / W)) for x in xs]
        poly = pts + [(W, H), (0, H)]
        d.polygon(poly, fill=tuple(int(v * 0.18) for v in c))
        d.line(pts, fill=c, width=lw, joint="curve")

    im = im.resize((w, h), Image.LANCZOS)
    return glow(im, 2.2, 0.55)


# ----------------------------------------------------------------------------- paneles
def make_face(n, name, sub, color, body, kind):
    W, H = 1158, 158
    arr = np.zeros((H, W, 3), dtype=float)
    arr[:] = (15, 12, 12)
    # cuerpo
    bx0, bx1, by0, by1 = 4, 1153, 5, 153
    tex = brushed(bx1 - bx0, by1 - by0, body)
    arr[by0:by1, bx0:bx1] = tex
    # bordes biselados: luz arriba e izquierda, sombra abajo y derecha
    hi = np.clip(np.array(body) * 1.9 + 70, 0, 255)
    arr[3:5, 2:W - 3] = hi
    arr[by0:by1, 2] = hi * 0.85
    arr[by0:by1, 3] = np.array(body) * 0.18
    arr[by1:by1 + 2, 2:W - 3] = np.array(body) * 0.20
    arr[by1 + 1, 2:W - 3] = (14, 22, 34) if False else np.array(body) * 0.14
    arr[by0:by1, W - 6:W - 3] = np.array(body) * 0.30
    img = Image.fromarray(clampi(arr), "RGB").convert("RGBA")

    # trabajamos con supersampling en una capa aparte para tornillos, placa y ventana
    layer = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)

    # placa del nombre
    px0, py0, px1, py1 = 8, 7, 186, 150
    d.rounded_rectangle([px0 * SS - 2 * SS, py0 * SS - 2 * SS, px1 * SS + 2 * SS, py1 * SS + 2 * SS], radius=7 * SS, fill=(8, 8, 10, 255))
    plate_img = brushed(px1 - px0, py1 - py0, tuple(int(v * 0.28 + 8) for v in body), grain=5, streak=9, top=1.18, bottom=0.8)
    plate = Image.fromarray(clampi(plate_img), "RGB").resize(((px1 - px0) * SS, (py1 - py0) * SS), Image.BICUBIC).convert("RGBA")
    mask = Image.new("L", plate.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, plate.size[0] - 1, plate.size[1] - 1], radius=6 * SS, fill=255)
    layer.paste(plate, (px0 * SS, py0 * SS), mask)
    d.rounded_rectangle([px0 * SS, py0 * SS, px1 * SS, py1 * SS], radius=6 * SS, outline=(tuple(int(v * 0.55 + 60) for v in body) + (255,)), width=2 * SS)
    d.rounded_rectangle([px0 * SS + 3 * SS, py0 * SS + 3 * SS, px1 * SS - 3 * SS, py1 * SS - 3 * SS], radius=4 * SS, outline=(0, 0, 0, 120), width=SS)
    for (sx, sy) in [(25, 22), (169, 22), (25, 135), (169, 135)]:
        screw(d, sx * SS, sy * SS, 6 * SS)

    # nombre y subtitulo
    f_name = fit_font("LiberationSansNarrow-BoldItalic.ttf", name, 150 * SS, 30 * SS, 14 * SS)
    f_sub = fit_font("LiberationSansNarrow-BoldItalic.ttf", sub, 140 * SS, 14 * SS, 8 * SS)
    cream = (242, 234, 218, 255)
    text_c(d, (96 * SS, 66 * SS), name, f_name, cream)
    text_c(d, (96 * SS, 99 * SS), sub, f_sub, (226, 218, 202, 255))

    # ventana de pantalla (solo modulos sin medidor de reduccion)
    if kind not in HAS_GR:
        wx0, wy0, wx1, wy1 = 192, 30, 354, 128
        d.rounded_rectangle([wx0 * SS - 2 * SS, wy0 * SS - 2 * SS, wx1 * SS + 2 * SS, wy1 * SS + 2 * SS], radius=9 * SS, fill=(6, 6, 8, 255))
        d.rounded_rectangle([wx0 * SS, wy0 * SS, wx1 * SS, wy1 * SS], radius=7 * SS, fill=(6, 10, 14, 255),
                            outline=tuple(int(v * 0.85) for v in color) + (255,), width=2 * SS)
    # tornillos de la derecha
    for (sx, sy) in [(1139, 17), (1139, 141)]:
        screw(d, sx * SS, sy * SS, 5 * SS)

    layer = layer.resize((W, H), Image.LANCZOS)
    img.alpha_composite(layer)
    return img.convert("RGB")


# ----------------------------------------------------------------------------- fichas
def make_tile(n, name, cat, color, kind, base_tile):
    t = base_tile.copy()
    W, H = t.size
    a = np.array(t).astype(float)

    # 1) borrar texto: repetir una columna limpia a lo ancho (las vetas son horizontales)
    clean = a[:, 136:140, :].mean(axis=1, keepdims=True)
    a[4:H - 4, 136:279, :] = clean[4:H - 4]
    # 2) borrar el interior de la ventana
    a[10:70, 26:131, :] = (6, 8, 10)
    t = Image.fromarray(clampi(a), "RGB")

    # 3) recolorear la franja izquierda y el borde de la ventana (pixeles casi blancos)
    arr = np.array(t).astype(float)
    ring = np.zeros((H, W), dtype=bool)
    ring[:, 0:11] = True
    ring[5:75, 20:137] = True
    ring[10:70, 26:131] = False
    lum = arr.min(axis=2)
    sel = ring & (lum > 150)
    col = np.array(color, dtype=float)
    k = (arr.mean(axis=2) / 255.0)[:, :, None]
    arr[sel] = (col[None, :] * np.clip(k, 0.0, 1.0) * 1.0)[sel]
    t = Image.fromarray(clampi(arr), "RGB")

    # 4) icono dentro de la ventana
    ic = icon(kind, 104, 58, color)
    t.paste(ic, (27, 11))

    # 5) texto
    layer = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    f_name = fit_font("Inter-BoldItalic.otf", name, 134 * SS, 22 * SS, 12 * SS)
    f_cat = fit_font("Inter-SemiBoldItalic.otf", cat, 134 * SS, 15 * SS, 9 * SS)
    d.text((142 * SS + SS, 30 * SS + SS), name, font=f_name, fill=(0, 0, 0, 160), anchor="lm")
    d.text((142 * SS, 30 * SS), name, font=f_name, fill=(246, 246, 246, 255), anchor="lm")
    d.text((142 * SS, 56 * SS), cat, font=f_cat, fill=(190, 186, 176, 255), anchor="lm")
    layer = layer.resize((W, H), Image.LANCZOS)
    t = t.convert("RGBA")
    t.alpha_composite(layer)
    return t.convert("RGB")


# ----------------------------------------------------------------------------- fondo (marca)
GOLD_TOP = (255, 226, 120)
GOLD_BOT = (214, 140, 20)


def gold_text_layer(size, txt, fnt, xy, anchor="mm", shear=0.0):
    """Texto dorado con degradado, borde oscuro, brillo y sombra (como el rotulo original)."""
    W, H = size
    mask = Image.new("L", (W * SS, H * SS), 0)
    ImageDraw.Draw(mask).text((xy[0] * SS, xy[1] * SS), txt, font=fnt, fill=255, anchor=anchor)
    bbox = mask.getbbox()
    grad = Image.new("RGB", mask.size)
    gd = np.zeros((mask.size[1], mask.size[0], 3), dtype=float)
    y0, y1 = bbox[1], bbox[3]
    t = np.clip((np.arange(mask.size[1]) - y0) / max(1, (y1 - y0)), 0, 1)[:, None]
    # franja brillante en el tercio superior, tono mas oscuro abajo
    top = np.array(GOLD_TOP, dtype=float)
    bot = np.array(GOLD_BOT, dtype=float)
    mixv = np.where(t < 0.5, t / 0.5, 1.0)
    colr = top[None, :] * (1 - mixv)[:, :, None] + bot[None, :] * mixv[:, :, None]
    gd[:] = colr
    grad = Image.fromarray(clampi(gd), "RGB")
    out = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    # sombra
    sh = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    sh.paste((0, 0, 0, 200), (3 * SS, 4 * SS), mask)
    sh = sh.filter(ImageFilter.GaussianBlur(3 * SS))
    out.alpha_composite(sh)
    # contorno oscuro
    edge = mask.filter(ImageFilter.MaxFilter(2 * SS + 1))
    out.paste((60, 30, 0, 255), (0, 0), edge)
    out.paste(grad, (0, 0), mask)
    # halo calido
    glow_l = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    glow_l.paste((255, 170, 30, 120), (0, 0), mask)
    glow_l = glow_l.filter(ImageFilter.GaussianBlur(5 * SS))
    final = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    final.alpha_composite(glow_l)
    final.alpha_composite(out)
    return final.resize((W, H), Image.LANCZOS)


def silver_text_layer(size, txt, fnt, xy, anchor="mm"):
    W, H = size
    mask = Image.new("L", (W * SS, H * SS), 0)
    ImageDraw.Draw(mask).text((xy[0] * SS, xy[1] * SS), txt, font=fnt, fill=255, anchor=anchor)
    bbox = mask.getbbox()
    y0, y1 = bbox[1], bbox[3]
    t = np.clip((np.arange(mask.size[1]) - y0) / max(1, (y1 - y0)), 0, 1)[:, None]
    gd = np.zeros((mask.size[1], mask.size[0], 3))
    top, mid, bot = np.array((250, 250, 255.)), np.array((170, 172, 182.)), np.array((110, 112, 122.))
    v = np.where(t < 0.5, t / 0.5, (t - 0.5) / 0.5)
    c1 = top[None, :] * (1 - v)[:, :, None] + mid[None, :] * v[:, :, None]
    c2 = mid[None, :] * (1 - v)[:, :, None] + bot[None, :] * v[:, :, None]
    gd[:] = np.where((t < 0.5)[:, :, None], c1, c2)
    grad = Image.fromarray(clampi(gd), "RGB")
    out = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    sh = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    sh.paste((0, 0, 0, 200), (3 * SS, 4 * SS), mask)
    out.alpha_composite(sh.filter(ImageFilter.GaussianBlur(3 * SS)))
    edge = mask.filter(ImageFilter.MaxFilter(2 * SS + 1))
    out.paste((30, 30, 36, 255), (0, 0), edge)
    out.paste(grad, (0, 0), mask)
    return out.resize((W, H), Image.LANCZOS)



from scipy.ndimage import gaussian_filter

MONTSERRAT = "/usr/share/fonts/truetype/google-fonts/ofl/montserrat/Montserrat-Italic[wght].ttf"
GELASIO = "/usr/share/fonts/truetype/google-fonts/ofl/gelasio/Gelasio-Italic[wght].ttf"


def vfont(path, size, wght):
    f = ImageFont.truetype(path, size)
    try:
        f.set_variation_by_axes([wght])
    except Exception:
        pass
    return f


def fit_vfont(path, txt, max_w, start, wght, minimum=10):
    size = start
    while size > minimum:
        f = vfont(path, size, wght)
        if f.getlength(txt) <= max_w:
            return f
        size -= 1
    return vfont(path, minimum, wght)


def fill_from_column(a, x_src, x0, x1, y0, y1):
    """Rellena un rectangulo repitiendo una columna limpia (el metal tiene vetas horizontales)."""
    col = a[y0:y1, x_src:x_src + 4, :].mean(axis=1, keepdims=True)
    a[y0:y1, x0:x1, :] = col


def rebrand_background(src, dst):
    """Cambia el rotulo '44 Musik' por 'Multiplugin' (con 'Propiedad de Keywyll' en letra pequena)
    y la frase de la placa inferior. Conserva la corona y el resto del diseno."""
    orig = Image.open(src).convert("RGB")
    a = np.array(orig).astype(float)

    # --- corona dorada del original
    cx0, cy0, cx1, cy1 = 66, 10, 142, 60
    ca = a[cy0:cy1, cx0:cx1]
    r, g, b = ca[..., 0], ca[..., 1], ca[..., 2]
    cm = ((r > 120) & (g > 70) & ((r - b) > 60)).astype(float)
    cm = gaussian_filter(cm, 0.7)
    crown_rgb = ca.copy()

    # --- el trazo de la 'y' original cruzaba el riel inferior: se reconstruye copiando un tramo limpio del riel
    fill_from_column(a, 150, 140, 350, 145, 164)
    fill_from_column(a, 330, 60, 200, 9, 20)   # borde superior: quita las puntas de la corona vieja

    # --- limpiar el rotulo (metal oscuro cepillado)
    x0, x1, y0, y1 = 50, 394, 19, 146
    tex = brushed(x1 - x0, y1 - y0, (18, 18, 20), grain=6, streak=13, top=1.08, bottom=0.82)
    f = np.ones((y1 - y0, x1 - x0))
    fe = 9
    for i in range(fe):
        k = (i + 1) / (fe + 1)
        f[:, i] = np.minimum(f[:, i], k); f[:, -1 - i] = np.minimum(f[:, -1 - i], k)
    for i in range(3):
        k = (i + 1) / 4.0
        f[i, :] = np.minimum(f[i, :], k)
    a[y0:y1, x0:x1] = a[y0:y1, x0:x1] * (1 - f[:, :, None]) + tex * f[:, :, None]

    bg = Image.fromarray(clampi(a), "RGB").convert("RGBA")

    # --- nuevo rotulo
    RW, RH = 420, 176
    layer = Image.new("RGBA", (RW, RH), (0, 0, 0, 0))
    big = fit_vfont(MONTSERRAT, "Multiplugin", 300 * SS, 64 * SS, 800)
    layer.alpha_composite(gold_text_layer((RW, RH), "Multiplugin", big, (226, 88), "mm"))

    # corona sobre la 'M'
    crown_img = Image.fromarray(clampi(crown_rgb), "RGB").convert("RGBA")
    crown_img.putalpha(Image.fromarray(clampi(np.clip(cm * 1.4, 0, 1) * 255), "L"))
    layer.alpha_composite(crown_img, (cx0 + 12, cy0 + 2))

    # 'Propiedad de Keywyll' en letra pequena
    small = vfont(MONTSERRAT, 15 * SS, 600)
    gold = vfont(GELASIO, 19 * SS, 700)
    wa = small.getlength("Propiedad de ") / SS
    wb = gold.getlength("Keywyll") / SS
    sx = 226 - (wa + wb) / 2
    sy = 128
    tmp = Image.new("RGBA", (RW * SS, RH * SS), (0, 0, 0, 0))
    td = ImageDraw.Draw(tmp)
    td.text((sx * SS + SS, sy * SS + SS), "Propiedad de", font=small, fill=(0, 0, 0, 200), anchor="ls")
    td.text((sx * SS, sy * SS), "Propiedad de", font=small, fill=(238, 238, 240, 255), anchor="ls")
    layer.alpha_composite(tmp.resize((RW, RH), Image.LANCZOS))
    layer.alpha_composite(gold_text_layer((RW, RH), "Keywyll", gold, (sx + wa, sy), "ls"))
    bg.alpha_composite(layer, (0, 0))

    # --- placa inferior: 'Mejora tu sonido con Multiplugin'
    a2 = np.array(bg.convert("RGB")).astype(float)
    py0, py1 = 928, 1000
    fill_from_column(a2, 268, 68, 272, py0, py1)
    bg = Image.fromarray(clampi(a2), "RGB").convert("RGBA")
    PW, PH = 340, 120
    pl = Image.new("RGBA", (PW, PH), (0, 0, 0, 0))
    t1, t2 = "Mejora tu sonido", "con Multiplugin"
    f1 = fit_vfont(GELASIO, t1, 190 * SS, 30 * SS, 600)
    f2 = fit_vfont(GELASIO, t2, 190 * SS, 30 * SS, 600)
    pl.alpha_composite(gold_text_layer((PW, PH), t1, f1, (170, 41 + 10), "mm"))
    pl.alpha_composite(gold_text_layer((PW, PH), t2, f2, (170, 73 + 10), "mm"))
    bg.alpha_composite(pl, (0, 900))
    bg.convert("RGB").save(dst, optimize=True)



if __name__ == "__main__":
    only_bg = "--fondo" in sys.argv
    if only_bg:
        rebrand_background(os.path.join(ROOT, "tools", "originales", "fondo_44musik.png"), os.path.join(ASSETS, "fondo.png"))
        sys.exit(0)
    base_tile = Image.open(os.path.join(ASSETS, "tile17.png")).convert("RGB")
    for (n, fname, fsub, tname, tcat, colr, body, kind) in MODULES:
        make_face(n, fname, fsub, colr, body, kind).save(os.path.join(ASSETS, f"face{n}.png"), optimize=True)
        make_tile(n, tname, tcat, colr, kind, base_tile).save(os.path.join(ASSETS, f"tile{n}.png"), optimize=True)
        print("ok", n, tname)
    rebrand_background(os.path.join(ROOT, "tools", "originales", "fondo_44musik.png"), os.path.join(ASSETS, "fondo.png"))
    print("ok fondo")
