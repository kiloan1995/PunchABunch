"""
Punch A Bunch - procedural UI art (matches Artboard/styles_menu_01 + styles_menu_02).

Paints the menu textures with PIL/numpy: chamfered purple buttons with bevelled gold frames,
an ornate night panel, a title plaque with stars, a gold ribbon, gold arrows, sparkles and icons.
Output: Scripts/Content/UI/Textures/*.png (imported by import_ui_art.py into /Game/PAB/UI).

Run with a normal Python (needs pillow + numpy):  python Scripts/Content/UI/generate_ui_art.py
Every shape is drawn at SS x resolution and downsampled for clean anti-aliasing.
"""
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Textures")
SS = 4  # supersampling


def hexc(h, a=1.0):
    h = h.lstrip("#")
    return np.array([int(h[0:2], 16) / 255.0, int(h[2:4], 16) / 255.0, int(h[4:6], 16) / 255.0, a])


# Palette (sRGB), sampled from the artboards
GOLD_HI = hexc("#fff1b8")
GOLD_LT = hexc("#ffd772")
GOLD = hexc("#f2ad3c")
GOLD_DK = hexc("#a8611c")
OUTLINE = hexc("#22092e")
P_TOP = hexc("#c98bff")
P_MID = hexc("#8b3fe6")
P_BOT = hexc("#5a1cb4")
S_TOP = hexc("#553088")
S_BOT = hexc("#2c1654")
BRONZE_LT = hexc("#e8b860")
BRONZE_DK = hexc("#7a4a22")
PANEL_TOP = hexc("#2f1a5e")
PANEL_BOT = hexc("#170c36")
WOOD_LT = hexc("#8a5a7a")
WOOD_DK = hexc("#4a2848")


# ------------------------------------------------------------------------------------ canvas

class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.W, self.H = w * SS, h * SS
        self.px = np.zeros((self.H, self.W, 4), dtype=np.float64)

    def yy(self):
        return np.repeat(np.arange(self.H, dtype=np.float64)[:, None], self.W, axis=1) / SS

    def xx(self):
        return np.repeat(np.arange(self.W, dtype=np.float64)[None, :], self.H, axis=0) / SS

    def mask_poly(self, pts):
        img = Image.new("L", (self.W, self.H), 0)
        ImageDraw.Draw(img).polygon([(x * SS, y * SS) for x, y in pts], fill=255)
        return np.asarray(img, dtype=np.float64) / 255.0

    def mask_ellipse(self, x0, y0, x1, y1):
        img = Image.new("L", (self.W, self.H), 0)
        ImageDraw.Draw(img).ellipse([x0 * SS, y0 * SS, x1 * SS, y1 * SS], fill=255)
        return np.asarray(img, dtype=np.float64) / 255.0

    def mask_rrect(self, x0, y0, x1, y1, r):
        img = Image.new("L", (self.W, self.H), 0)
        ImageDraw.Draw(img).rounded_rectangle([x0 * SS, y0 * SS, x1 * SS, y1 * SS], radius=r * SS, fill=255)
        return np.asarray(img, dtype=np.float64) / 255.0

    def paint(self, mask, color, alpha=1.0):
        """color: (4,) rgba or (H, W, 4) array. Straight-alpha 'over'."""
        col = np.asarray(color, dtype=np.float64)
        if col.ndim == 1:
            col = np.broadcast_to(col, self.px.shape)
        a = np.clip(mask * alpha * col[..., 3], 0, 1)[..., None]
        dst_a = self.px[..., 3:4]
        out_a = a + dst_a * (1 - a)
        safe = np.where(out_a > 1e-6, out_a, 1)
        self.px[..., :3] = (col[..., :3] * a + self.px[..., :3] * dst_a * (1 - a)) / safe
        self.px[..., 3:4] = out_a

    def vgrad(self, stops, y0, y1):
        """Vertical gradient between y0..y1 (unscaled px). stops: [(t, rgba), ...]."""
        t = np.clip((self.yy() - y0) / max(y1 - y0, 1e-6), 0, 1)
        out = np.zeros(self.px.shape)
        ts = [s[0] for s in stops]
        for c in range(4):
            out[..., c] = np.interp(t, ts, [s[1][c] for s in stops])
        return out

    def save(self, name):
        img = Image.fromarray((np.clip(self.px, 0, 1) * 255).astype(np.uint8), "RGBA")
        img = img.resize((self.w, self.h), Image.LANCZOS)
        os.makedirs(OUT, exist_ok=True)
        img.save(os.path.join(OUT, name + ".png"))
        print("wrote", name, self.w, self.h)


def blur(mask, radius):
    img = Image.fromarray((np.clip(mask, 0, 1) * 255).astype(np.uint8), "L")
    return np.asarray(img.filter(ImageFilter.GaussianBlur(radius * SS)), dtype=np.float64) / 255.0


def dilate(mask, radius):
    """Soft dilation: blur then re-threshold, good enough for outlines."""
    b = blur(mask, radius * 0.6)
    return np.clip(b * 3.0, 0, 1)


# ------------------------------------------------------------------------------------ shapes

def octagon(x0, y0, x1, y1, c, nub=0.0):
    """Chamfered rectangle with optional diamond nubs on the left/right sides (artboard buttons)."""
    ym = (y0 + y1) * 0.5
    pts = [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c)]
    if nub > 0:
        pts += [(x1, ym - nub), (x1 + nub, ym), (x1, ym + nub)]
    pts += [(x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c)]
    if nub > 0:
        pts += [(x0, ym + nub), (x0 - nub, ym), (x0, ym - nub)]
    pts += [(x0, y0 + c)]
    return pts


def oct_inset(x0, y0, x1, y1, c, nub, d):
    return octagon(x0 + d, y0 + d, x1 - d, y1 - d, max(c - d * 0.414, 0.5), max(nub - d * 1.4, 0))


def star_pts(cx, cy, r_out, r_in, n=5, rot=-90.0):
    pts = []
    for i in range(n * 2):
        r = r_out if i % 2 == 0 else r_in
        a = math.radians(rot + i * 180.0 / n)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def diamond(cx, cy, rx, ry):
    return [(cx, cy - ry), (cx + rx, cy), (cx, cy + ry), (cx - rx, cy)]


def gold_fill(cv, y0, y1, bright=1.0):
    g = cv.vgrad([(0.0, GOLD_HI), (0.35, GOLD_LT), (0.7, GOLD), (1.0, GOLD_DK)], y0, y1)
    g[..., :3] = np.clip(g[..., :3] * bright, 0, 1)
    return g


def paint_gold_shape(cv, pts_mask, y0, y1, outline=2.0, shine=True):
    """Gold object with a dark outline, vertical metal gradient and a soft top shine."""
    cv.paint(dilate(pts_mask, outline), OUTLINE, 0.9)
    cv.paint(pts_mask, gold_fill(cv, y0, y1))
    if shine:
        top = pts_mask * np.clip(1.0 - (cv.yy() - y0) / max((y1 - y0) * 0.45, 1), 0, 1)
        cv.paint(top, GOLD_HI, 0.45)


def sparkle(cv, cx, cy, r, glow=True, color=GOLD_HI):
    """Four-point twinkle with glow (the artboard's button-tip stars)."""
    pts = star_pts(cx, cy, r, r * 0.22, n=4, rot=-90.0)
    m = cv.mask_poly(pts)
    if glow:
        cv.paint(blur(cv.mask_ellipse(cx - r * 0.7, cy - r * 0.7, cx + r * 0.7, cy + r * 0.7), r * 0.4), hexc("#ffcf6a"), 0.8)
    cv.paint(dilate(m, 1.2), GOLD_DK, 0.8)
    cv.paint(m, color)
    cv.paint(cv.mask_ellipse(cx - r * 0.18, cy - r * 0.18, cx + r * 0.18, cy + r * 0.18), hexc("#ffffff"), 0.9)


# ------------------------------------------------------------------------------------ buttons

BTN_W, BTN_H = 512, 144
BTN_PAD_X, BTN_PAD_Y = 22, 18  # transparent room for glow + nubs


def button(name, primary, state, W=BTN_W, H=BTN_H, pad_x=BTN_PAD_X, pad_y=BTN_PAD_Y, nub=9.0):
    cv = Canvas(W, H)
    x0, y0, x1, y1 = pad_x, pad_y, W - pad_x, H - pad_y
    h = y1 - y0
    c = h * 0.2
    hover = state == "hover"
    pressed = state == "pressed"
    disabled = state == "disabled"

    outer = cv.mask_poly(octagon(x0, y0, x1, y1, c, nub))
    # Outer glow (primary always glows a little; hover glows more)
    glow_a = (0.55 if primary else 0.0) + (0.55 if hover else 0.0)
    if glow_a > 0 and not disabled:
        cv.paint(blur(outer, 7), hexc("#ffb84a") if primary else hexc("#b77cff"), min(glow_a, 1.0))
    # Dark outline
    cv.paint(dilate(outer, 2.5), OUTLINE, 0.95)

    # Frame
    frame_w = 7.0 if primary else 5.0
    if disabled:
        frame = cv.vgrad([(0, hexc("#9b93a8")), (1, hexc("#4c4658"))], y0, y1)
    elif primary:
        frame = gold_fill(cv, y0, y1, 1.08 if hover else 1.0)
    else:
        frame = cv.vgrad([(0, BRONZE_LT), (0.5, hexc("#c08840")), (1, BRONZE_DK)], y0, y1)
        if hover:
            frame = gold_fill(cv, y0, y1)
    cv.paint(outer, frame)
    # Bevel: light top edge of the frame, dark bottom edge
    edge_top = outer * np.clip(1 - (cv.yy() - y0) / 3.0, 0, 1)
    cv.paint(edge_top, hexc("#ffffff"), 0.35 if not disabled else 0.15)

    # Inner groove + fill
    groove = cv.mask_poly(oct_inset(x0, y0, x1, y1, c, nub, frame_w))
    cv.paint(groove, OUTLINE, 0.85)
    inner = cv.mask_poly(oct_inset(x0, y0, x1, y1, c, nub, frame_w + 1.6))
    iy0, iy1 = y0 + frame_w, y1 - frame_w
    if disabled:
        fill = cv.vgrad([(0, hexc("#5a5368")), (1, hexc("#2f2a3a"))], iy0, iy1)
    elif primary:
        fill = cv.vgrad([(0, P_TOP), (0.45, P_MID), (1, P_BOT)], iy0, iy1)
    else:
        fill = cv.vgrad([(0, S_TOP), (1, S_BOT)], iy0, iy1)
    k = 1.0
    if hover:
        k = 1.18
    if pressed:
        k = 0.78
    fill[..., :3] = np.clip(fill[..., :3] * k, 0, 1)
    cv.paint(inner, fill)

    # Inner light: glossy top band, centre glow, dark bottom rim
    if not disabled:
        band = inner * np.clip(1 - (cv.yy() - iy0) / ((iy1 - iy0) * 0.5), 0, 1) ** 1.6
        cv.paint(band, hexc("#ffffff"), 0.22 if not pressed else 0.08)
        cx = (x0 + x1) * 0.5
        centre = cv.mask_ellipse(cx - (x1 - x0) * 0.32, iy0 + 4, cx + (x1 - x0) * 0.32, iy1 - 4)
        cv.paint(blur(centre, 20) * inner, hexc("#d9a8ff") if primary else hexc("#6c45a8"), 0.22 if primary else 0.18)
    rim = inner * np.clip((cv.yy() - (iy1 - 6)) / 6.0, 0, 1)
    cv.paint(rim, OUTLINE, 0.35)

    # Gold diamond studs on the nubs
    ym = (y0 + y1) * 0.5
    if nub > 0:
        for sx in (x0 - nub * 0.55, x1 + nub * 0.55):
            d = cv.mask_poly(diamond(sx, ym, 6.5, 8.5))
            paint_gold_shape(cv, d, ym - 8.5, ym + 8.5, outline=1.4)
    cv.save(name)


# ------------------------------------------------------------------------------------ panel

def panel():
    S = 256
    cv = Canvas(S, S)
    m = 10.0
    c = 18.0
    outer = cv.mask_poly(octagon(m, m, S - m, S - m, c))
    cv.paint(blur(outer, 6), hexc("#000000"), 0.55)
    cv.paint(dilate(outer, 2.0), OUTLINE, 0.95)
    cv.paint(outer, cv.vgrad([(0, BRONZE_LT), (0.5, GOLD), (1, BRONZE_DK)], m, S - m))
    cv.paint(outer * np.clip(1 - (cv.yy() - m) / 3.0, 0, 1), hexc("#ffffff"), 0.3)
    cv.paint(cv.mask_poly(oct_inset(m, m, S - m, S - m, c, 0, 5)), OUTLINE, 0.9)
    inner = cv.mask_poly(oct_inset(m, m, S - m, S - m, c, 0, 6.5))
    cv.paint(inner, cv.vgrad([(0, PANEL_TOP.copy()), (1, PANEL_BOT.copy())], m, S - m), 0.94)
    # thin inner gold pin-line
    pin = cv.mask_poly(oct_inset(m, m, S - m, S - m, c, 0, 12)) - cv.mask_poly(oct_inset(m, m, S - m, S - m, c, 0, 13.4))
    cv.paint(np.clip(pin, 0, 1), GOLD, 0.45)
    # corner studs
    for (sx, sy) in ((m + 5, m + 5), (S - m - 5, m + 5), (m + 5, S - m - 5), (S - m - 5, S - m - 5)):
        d = cv.mask_poly(diamond(sx, sy, 8, 8))
        paint_gold_shape(cv, d, sy - 8, sy + 8, outline=1.4)
    cv.save("T_UI_Panel")


# ------------------------------------------------------------------------------------ plaque & ribbon

def plaque():
    """Winged title plaque (Artboard/styles_menu_03 'Lobby' / 'Settings'): pointed ends with gold flares,
    violet face, gold frame. The star crest on top is a separate texture (T_UI_Crest) so it does not stretch."""
    W, H = 768, 176
    cv = Canvas(W, H)
    x0, y0, x1, y1 = 16, 30, W - 16, H - 30
    ym = (y0 + y1) * 0.5
    run = (y1 - y0) * 0.55

    def hexa(d):
        return [(x0 + run + d * 0.3, y0 + d), (x1 - run - d * 0.3, y0 + d), (x1 - d * 1.9, ym),
                (x1 - run - d * 0.3, y1 - d), (x0 + run + d * 0.3, y1 - d), (x0 + d * 1.9, ym)]

    outer = cv.mask_poly(hexa(0))
    cv.paint(blur(outer, 9), hexc("#ffae3a"), 0.45)
    # small gold spikes swept outward from the four corners where the slanted ends start
    for side in (-1, 1):
        cx_ = x0 + run if side < 0 else x1 - run
        for vy in (-1, 1):
            cy_ = y0 if vy < 0 else y1
            tip = (cx_ + side * 26, cy_ + vy * 16)
            f = cv.mask_poly([(cx_ - side * 14, cy_ - vy * 2), tip, (cx_ + side * 4, cy_ + vy * 1 - vy * 14)])
            paint_gold_shape(cv, f, min(tip[1], cy_) - 2, max(tip[1], cy_) + 2, outline=1.8)
    cv.paint(dilate(outer, 2.5), OUTLINE, 0.95)
    cv.paint(outer, gold_fill(cv, y0, y1))
    cv.paint(outer * np.clip(1 - (cv.yy() - y0) / 3.0, 0, 1), hexc("#ffffff"), 0.4)
    cv.paint(cv.mask_poly(hexa(6)), OUTLINE, 0.9)
    face = cv.mask_poly(hexa(7.5))
    fy0, fy1 = y0 + 7.5, y1 - 7.5
    cv.paint(face, cv.vgrad([(0, hexc("#8d52d8")), (0.5, hexc("#6330b0")), (1, hexc("#3f1a7c"))], fy0, fy1))
    cv.paint(face * np.clip(1 - (cv.yy() - fy0) / ((fy1 - fy0) * 0.5), 0, 1) ** 1.5, hexc("#ffffff"), 0.16)
    cx = W * 0.5
    cv.paint(blur(cv.mask_ellipse(cx - 220, fy0, cx + 220, fy1), 18) * face, hexc("#c58cff"), 0.25)
    cv.save("T_UI_Plaque")


def crest():
    S = 128
    cv = Canvas(S, S)
    cv.paint(blur(cv.mask_ellipse(30, 30, 98, 98), 12), hexc("#ffc451"), 0.7)
    rays = cv.mask_poly(star_pts(64, 66, 60, 8, n=8, rot=-90))
    cv.paint(rays, GOLD_LT, 0.55)
    s_ = cv.mask_poly(star_pts(64, 68, 40, 17))
    paint_gold_shape(cv, s_, 28, 108, outline=2.4)
    cv.save("T_UI_Crest")


def ribbon():
    """Gold scroll ribbon with folded tails (the 'Orb Masters' subtitle banner)."""
    W, H = 768, 160
    cv = Canvas(W, H)
    ym = H * 0.5
    # tails (behind), darker
    for side in (-1, 1):
        inner_x = W * 0.5 + side * (W * 0.5 - 150)
        tx = W * 0.5 + side * (W * 0.5 - 8)
        t0, t1 = ym - 18, ym + 46
        pts = [(inner_x, t0), (tx, t0), (tx - side * 26, (t0 + t1) * 0.5), (tx, t1), (inner_x, t1)]
        m = cv.mask_poly(pts)
        cv.paint(dilate(m, 2.2), OUTLINE, 0.95)
        cv.paint(m, cv.vgrad([(0, GOLD), (1, GOLD_DK)], t0, t1))
        cv.paint(m, hexc("#3a1a06"), 0.3)
        # fold: dark triangle where the tail tucks behind the band
        fx = W * 0.5 + side * (W * 0.5 - 92)
        fold = cv.mask_poly([(fx, ym + 24), (fx + side * 34, ym + 24), (fx + side * 34, t1)])
        cv.paint(fold, hexc("#4a2208"), 0.95)
    # main band, gently arched
    x0, x1 = 92, W - 92
    top, bot = ym - 40, ym + 24
    pts = []
    n = 48
    for i in range(n + 1):
        x = x0 + (x1 - x0) * i / n
        bend = 10 * (1 - ((i / n) * 2 - 1) ** 2)
        pts.append((x, top - bend))
    for i in range(n, -1, -1):
        x = x0 + (x1 - x0) * i / n
        bend = 10 * (1 - ((i / n) * 2 - 1) ** 2)
        pts.append((x, bot - bend))
    m = cv.mask_poly(pts)
    cv.paint(blur(m, 6), hexc("#000000"), 0.4)
    cv.paint(dilate(m, 2.5), OUTLINE, 0.95)
    cv.paint(m, gold_fill(cv, top - 10, bot))
    # edge lines
    inner = cv.mask_poly([(x, y + (5 if j < n + 1 else -5)) for j, (x, y) in enumerate(pts)])
    cv.paint(np.clip(m - inner, 0, 1), GOLD_DK, 0.6)
    cv.paint(m * np.clip(1 - (cv.yy() - (top - 10)) / 26, 0, 1), hexc("#ffffff"), 0.3)
    cv.save("T_UI_Ribbon")


# ------------------------------------------------------------------------------------ small parts

def arrow(name, direction):
    S = 128
    cv = Canvas(S, S)
    cx, cy = S * 0.5, S * 0.5
    pts = [(cx - 26, cy - 44), (cx + 34, cy), (cx - 26, cy + 44), (cx - 14, cy)]
    if direction < 0:
        pts = [(S - x, y) for x, y in pts]
    m = cv.mask_poly(pts)
    cv.paint(blur(m, 7), hexc("#ffb84a"), 0.6)
    paint_gold_shape(cv, m, cy - 44, cy + 44, outline=2.6)
    # facet: darker lower half for the chiselled look
    lower = m * (cv.yy() > cy)
    cv.paint(lower, GOLD_DK, 0.35)
    cv.save(name)


def text_field():
    W, H = 256, 72
    cv = Canvas(W, H)
    m = 3.0
    o = cv.mask_rrect(m, m, W - m, H - m, 12)
    cv.paint(o, cv.vgrad([(0, BRONZE_DK), (1, BRONZE_LT)], m, H - m))
    i = cv.mask_rrect(m + 2.5, m + 2.5, W - m - 2.5, H - m - 2.5, 10)
    cv.paint(i, cv.vgrad([(0, hexc("#0c0620")), (1, hexc("#1d1040"))], m, H - m))
    cv.paint(i * np.clip(1 - (cv.yy() - m - 2.5) / 8, 0, 1), hexc("#000000"), 0.5)
    cv.save("T_UI_TextField")


def slider_parts():
    W, H = 128, 24
    cv = Canvas(W, H)
    o = cv.mask_rrect(1, 3, W - 1, H - 3, 8)
    cv.paint(o, OUTLINE, 0.95)
    i = cv.mask_rrect(3, 5, W - 3, H - 5, 6)
    cv.paint(i, cv.vgrad([(0, hexc("#140a2c")), (1, hexc("#3a2270"))], 5, H - 5))
    cv.save("T_UI_SliderBar")

    S = 64
    cv = Canvas(S, S)
    d = cv.mask_poly(diamond(32, 32, 22, 26))
    cv.paint(blur(d, 4), hexc("#ffb84a"), 0.5)
    paint_gold_shape(cv, d, 6, 58, outline=2.0)
    gem = cv.mask_poly(diamond(32, 32, 11, 13))
    cv.paint(gem, cv.vgrad([(0, hexc("#e0b0ff")), (1, hexc("#6a22c8"))], 19, 45))
    cv.paint(cv.mask_ellipse(27, 23, 32, 28), hexc("#ffffff"), 0.8)
    cv.save("T_UI_SliderThumb")


def sparkle_tex():
    S = 128
    cv = Canvas(S, S)
    sparkle(cv, 64, 64, 46)
    cv.save("T_UI_Sparkle")


# ------------------------------------------------------------------------------------ icons

def icon(name, shape_fn):
    S = 128
    cv = Canvas(S, S)
    m = np.clip(shape_fn(cv), 0, 1)
    paint_gold_shape(cv, m, 14, 114, outline=3.0)
    cv.save(name)


def ic_play(cv):
    return cv.mask_poly([(34, 18), (110, 64), (34, 110)])


def ic_gear(cv):
    cx, cy = 64, 64
    m = cv.mask_ellipse(cx - 36, cy - 36, cx + 36, cy + 36)
    for i in range(8):
        a = math.radians(i * 45)
        ca, sa = math.cos(a), math.sin(a)
        w, r0, r1 = 11, 28, 50
        pts = [(cx + ca * r0 - sa * w, cy + sa * r0 + ca * w), (cx + ca * r1 - sa * w * 0.8, cy + sa * r1 + ca * w * 0.8),
               (cx + ca * r1 + sa * w * 0.8, cy + sa * r1 - ca * w * 0.8), (cx + ca * r0 + sa * w, cy + sa * r0 - ca * w)]
        m = np.maximum(m, cv.mask_poly(pts))
    return m - cv.mask_ellipse(cx - 15, cy - 15, cx + 15, cy + 15)


def ic_bars(cv):
    m = cv.mask_rrect(18, 74, 42, 110, 4)
    m = np.maximum(m, cv.mask_rrect(52, 50, 76, 110, 4))
    return np.maximum(m, cv.mask_rrect(86, 22, 110, 110, 4))


def ic_door(cv):
    outer = np.maximum(cv.mask_rrect(28, 30, 100, 112, 6), cv.mask_ellipse(28, 12, 100, 60))
    inner = np.maximum(cv.mask_rrect(40, 40, 88, 112, 3), cv.mask_ellipse(40, 24, 88, 60))
    m = outer - inner
    m = np.maximum(m, cv.mask_ellipse(72, 70, 82, 80))  # knob
    return m


def ic_back(cv):
    head = cv.mask_poly([(14, 64), (64, 20), (64, 108)])
    shaft = cv.mask_rrect(58, 46, 114, 82, 8)
    return np.maximum(head, shaft)


def ic_star(cv):
    return cv.mask_poly(star_pts(64, 68, 54, 23))


def ic_check(cv):
    return cv.mask_poly([(14, 66), (32, 48), (54, 70), (98, 22), (116, 40), (54, 104)])


def ic_people(cv):
    m = cv.mask_ellipse(40, 14, 76, 50)
    m = np.maximum(m, cv.mask_ellipse(22, 56, 94, 128) * (cv.yy() < 112))
    m2 = cv.mask_ellipse(74, 24, 102, 52)
    m2 = np.maximum(m2, cv.mask_ellipse(64, 60, 116, 120) * (cv.yy() < 104))
    return np.maximum(m, m2 * 0.999)


def ic_refresh(cv):
    ring = cv.mask_ellipse(20, 20, 108, 108) - cv.mask_ellipse(38, 38, 90, 90)
    cut = cv.mask_poly([(64, 64), (128, 30), (128, 0), (64, 0)])
    ring = np.clip(ring - cut, 0, 1)
    head = cv.mask_poly([(84, 6), (120, 40), (76, 50)])
    return np.maximum(ring, head)


# ------------------------------------------------------------------------------------ styles_menu_03 parts

def tab(name, state):
    """Pill tab (settings: Gameplay / Audio / Video)."""
    W, H = 192, 64
    cv = Canvas(W, H)
    x0, y0, x1, y1 = 8, 8, W - 8, H - 8
    o = cv.mask_rrect(x0, y0, x1, y1, 10)
    if state == "selected":
        cv.paint(blur(o, 5), hexc("#ffb84a"), 0.7)
        cv.paint(dilate(o, 1.5), OUTLINE, 0.9)
        cv.paint(o, gold_fill(cv, y0, y1))
        i = cv.mask_rrect(x0 + 3, y0 + 3, x1 - 3, y1 - 3, 8)
        cv.paint(i, cv.vgrad([(0, P_TOP), (0.5, P_MID), (1, P_BOT)], y0, y1))
        cv.paint(i * np.clip(1 - (cv.yy() - y0) / ((y1 - y0) * 0.5), 0, 1), hexc("#ffffff"), 0.2)
    else:
        k = 1.25 if state == "hover" else 1.0
        cv.paint(o, hexc("#6b4f9c"), 0.9)
        i = cv.mask_rrect(x0 + 1.6, y0 + 1.6, x1 - 1.6, y1 - 1.6, 9)
        g = cv.vgrad([(0, hexc("#3b2370")), (1, hexc("#24124a"))], y0, y1)
        g[..., :3] = np.clip(g[..., :3] * k, 0, 1)
        cv.paint(i, g)
    cv.save(name)


def inset_panel():
    S = 128
    cv = Canvas(S, S)
    o = cv.mask_rrect(4, 4, S - 4, S - 4, 14)
    cv.paint(o, hexc("#5e4590"), 0.85)
    cv.paint(cv.mask_rrect(5.5, 5.5, S - 5.5, S - 5.5, 13), cv.vgrad([(0, hexc("#140a2e")), (1, hexc("#1f1042"))], 4, S - 4), 0.85)
    cv.save("T_UI_Inset")


def score_row(name, me):
    W, H = 256, 72
    cv = Canvas(W, H)
    x0, y0, x1, y1 = 4, 4, W - 4, H - 4
    o = cv.mask_poly(octagon(x0, y0, x1, y1, 10))
    cv.paint(o, GOLD if me else hexc("#6a50a6"), 0.95 if me else 0.8)
    i = cv.mask_poly(oct_inset(x0, y0, x1, y1, 10, 0, 2 if me else 1.6))
    top, bot = (hexc("#4a2a82"), hexc("#2c1660")) if me else (hexc("#2f1b5c"), hexc("#1d0f40"))
    cv.paint(i, cv.vgrad([(0, top), (1, bot)], y0, y1))
    cv.paint(i * np.clip(1 - (cv.yy() - y0) / ((y1 - y0) * 0.5), 0, 1), hexc("#ffffff"), 0.08)
    cv.save(name)


def rank_badge(name, top, mid, bot):
    S = 96
    cv = Canvas(S, S)
    cx, cy, r = 48, 48, 40
    pts = [(cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a))) for a in range(-90, 270, 60)]
    m = cv.mask_poly(pts)
    cv.paint(dilate(m, 2.2), OUTLINE, 0.95)
    cv.paint(m, cv.vgrad([(0, top), (0.5, mid), (1, bot)], cy - r, cy + r))
    pts_i = [(cx + (r - 7) * math.cos(math.radians(a)), cy + (r - 7) * math.sin(math.radians(a))) for a in range(-90, 270, 60)]
    i = cv.mask_poly(pts_i)
    cv.paint(np.clip(m - i, 0, 1), hexc("#ffffff"), 0.25)
    cv.paint(i * np.clip(1 - (cv.yy() - (cy - r)) / r, 0, 1), hexc("#ffffff"), 0.2)
    cv.save(name)


def slider_fill():
    W, H = 128, 24
    cv = Canvas(W, H)
    o = cv.mask_rrect(2, 4, W - 2, H - 4, 8)
    cv.paint(o, cv.vgrad([(0, hexc("#e0a8ff")), (0.5, hexc("#a24cf0")), (1, hexc("#6a22c8"))], 4, H - 4))
    cv.paint(o * np.clip(1 - (cv.yy() - 4) / 6, 0, 1), hexc("#ffffff"), 0.35)
    cv.save("T_UI_SliderFill")


def slider_orb():
    S = 64
    cv = Canvas(S, S)
    o = cv.mask_ellipse(8, 8, 56, 56)
    cv.paint(blur(o, 4), hexc("#c98bff"), 0.6)
    cv.paint(dilate(o, 1.6), OUTLINE, 0.8)
    yy, xx = cv.yy(), cv.xx()
    d = np.sqrt((xx - 26) ** 2 + (yy - 24) ** 2) / 34
    col = np.zeros(cv.px.shape)
    for c in range(3):
        col[..., c] = np.interp(d, [0, 0.4, 1], [1.0, hexc("#efe2ff")[c], hexc("#9a7cc8")[c]])
    col[..., 3] = 1
    cv.paint(o, col)
    cv.save("T_UI_SliderThumb")


if __name__ == "__main__":
    for st in ("normal", "hover", "pressed", "disabled"):
        button("T_UI_BtnPrimary_" + st.capitalize(), True, st)
        button("T_UI_BtnSecondary_" + st.capitalize(), False, st)
    panel()
    crest()
    for st in ("normal", "hover", "pressed"):
        button("T_UI_BtnSquare_" + st.capitalize(), False, st, W=128, H=128, pad_x=14, pad_y=14, nub=0.0)
    for st in ("normal", "hover", "selected"):
        tab("T_UI_Tab_" + st.capitalize(), st)
    inset_panel()
    score_row("T_UI_ScoreRow", False)
    score_row("T_UI_ScoreRow_Me", True)
    rank_badge("T_UI_Rank1", hexc("#fff0a0"), hexc("#f2b340"), hexc("#a8611c"))
    rank_badge("T_UI_Rank2", hexc("#ffffff"), hexc("#c4c8d8"), hexc("#6c7088"))
    rank_badge("T_UI_Rank3", hexc("#ffd0a0"), hexc("#d47c3a"), hexc("#7a3a14"))
    rank_badge("T_UI_RankN", hexc("#c59aff"), hexc("#7c3ad8"), hexc("#3e1a80"))
    slider_fill()
    plaque()
    ribbon()
    arrow("T_UI_ArrowLeft", -1)
    arrow("T_UI_ArrowRight", 1)
    text_field()
    slider_parts()
    slider_orb()
    sparkle_tex()
    icon("T_UI_IconPlay", ic_play)
    icon("T_UI_IconGear", ic_gear)
    icon("T_UI_IconBars", ic_bars)
    icon("T_UI_IconDoor", ic_door)
    icon("T_UI_IconBack", ic_back)
    icon("T_UI_IconStar", ic_star)
    icon("T_UI_IconCheck", ic_check)
    icon("T_UI_IconPeople", ic_people)
    icon("T_UI_IconRefresh", ic_refresh)
