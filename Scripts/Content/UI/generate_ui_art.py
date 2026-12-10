"""
Punch A Bunch - procedural UI art (matches Artboard/styles_menu_01, 02 and 03).

Paints the menu textures with PIL/numpy in the artboards' hand-painted night-academy look:
  - buttons: chamfered frames (glowing gold for primary, worn rose-copper for secondary) with curled
    thorn claws on every corner, a painterly violet face, bevel highlights and an inner light line.
    The pointed side nubs are separate textures (T_UI_Nub*) so the 9-slice never stretches them.
  - panel: dark violet with a thin copper frame and thorn-curl corners.
  - plaque: winged title plate with swept blades; crest (star) and pendant (diamond) are separate.
  - ribbon, tabs, rows, rank medallions, slider, sparkles, icons.
Output: Scripts/Content/UI/Textures/*.png (imported by import_ui_art.py into /Game/PAB/UI).

Run with a normal Python (needs pillow + numpy):  python Scripts/Content/UI/generate_ui_art.py
Shapes are drawn at SS x the texture resolution and downsampled for clean anti-aliasing.
Coordinates are in 2x UMG units. 9-slice textures (buttons, panel, plaque, ribbon, tabs, rows, fields) are saved
at 1 texel = 1 UMG unit because Slate sizes box-brush borders from the real texture size; images (icons, nubs,
crest, sparkles, badges) are saved at 2x for sharpness, since their ImageSize sets the drawn size.
"""
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Textures")
SS = 3  # supersampling


def hexc(h, a=1.0):
    h = h.lstrip("#")
    return np.array([int(h[0:2], 16) / 255.0, int(h[2:4], 16) / 255.0, int(h[4:6], 16) / 255.0, a])


# Palette (sRGB), sampled from the artboards
GOLD_HI = hexc("#fff4c4")
GOLD_LT = hexc("#ffd36e")
GOLD = hexc("#f4a63e")
GOLD_DK = hexc("#a4521c")
GOLD_GLOW = hexc("#ff9e3a")
OUTLINE = hexc("#1e0820")

COPPER_HI = hexc("#f4c0a4")
COPPER_LT = hexc("#d48e78")
COPPER = hexc("#9a5268")
COPPER_DK = hexc("#4c1f42")

P_TOP = hexc("#b85cf2")
P_MID = hexc("#9634e0")
P_BOT = hexc("#6e1ec4")
S_TOP = hexc("#64368e")
S_BOT = hexc("#45215f")
PANEL_TOP = hexc("#33224f")
PANEL_BOT = hexc("#261839")


class Metal:
    def __init__(self, hi, lt, mid, dk):
        self.hi, self.lt, self.mid, self.dk = hi, lt, mid, dk


GOLDM = Metal(GOLD_HI, GOLD_LT, GOLD, GOLD_DK)
HOTGOLDM = Metal(hexc("#fff2b8"), hexc("#ffc85c"), hexc("#ff9632"), hexc("#bc5418"))  # glowing primary frame
COPPERM = Metal(COPPER_HI, COPPER_LT, COPPER, COPPER_DK)
GREYM = Metal(hexc("#d8d2e0"), hexc("#9e96ac"), hexc("#6a6278"), hexc("#3a3446"))
SILVERM = Metal(hexc("#ffffff"), hexc("#dfe2ee"), hexc("#a8acc0"), hexc("#5c6078"))
BRONZEM = Metal(hexc("#ffd8b0"), hexc("#e49a5c"), hexc("#b8642e"), hexc("#6a2c12"))
VIOLETM = Metal(hexc("#e2c4ff"), hexc("#a66cf0"), hexc("#7434d0"), hexc("#3a1680"))


# ------------------------------------------------------------------------------------ canvas

class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.W, self.H = w * SS, h * SS
        self.px = np.zeros((self.H, self.W, 4), dtype=np.float64)
        self._yy = None
        self._xx = None

    def yy(self):
        if self._yy is None:
            self._yy = np.repeat(np.arange(self.H, dtype=np.float64)[:, None], self.W, axis=1) / SS
        return self._yy

    def xx(self):
        if self._xx is None:
            self._xx = np.repeat(np.arange(self.W, dtype=np.float64)[None, :], self.H, axis=0) / SS
        return self._xx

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

    def mask_line(self, pts, width):
        img = Image.new("L", (self.W, self.H), 0)
        ImageDraw.Draw(img).line([(x * SS, y * SS) for x, y in pts], fill=255, width=max(1, int(width * SS)), joint="curve")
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

    def paint_under(self, mask, color, alpha=1.0):
        """Paint behind what is already there (glows, shadows)."""
        col = np.asarray(color, dtype=np.float64)
        if col.ndim == 1:
            col = np.broadcast_to(col, self.px.shape)
        # glows fade out before the texture border so they never show a hard edge
        edge = np.minimum(np.minimum(self.xx(), self.w - self.xx()), np.minimum(self.yy(), self.h - self.yy()))
        mask = mask * np.clip(edge / max(min(self.w, self.h) * 0.12, 3.0), 0, 1) ** 1.5
        src_a = np.clip(mask * alpha * col[..., 3], 0, 1)[..., None]
        top_a = self.px[..., 3:4]
        out_a = top_a + src_a * (1 - top_a)
        safe = np.where(out_a > 1e-6, out_a, 1)
        self.px[..., :3] = (self.px[..., :3] * top_a + col[..., :3] * src_a * (1 - top_a)) / safe
        self.px[..., 3:4] = out_a

    def vgrad(self, stops, y0, y1):
        t = np.clip((self.yy() - y0) / max(y1 - y0, 1e-6), 0, 1)
        out = np.zeros(self.px.shape)
        ts = [s[0] for s in stops]
        for c in range(4):
            out[..., c] = np.interp(t, ts, [s[1][c] for s in stops])
        return out

    def save(self, name, scale=1.0):
        """scale 0.5 for 9-slice textures: Slate sizes a box brush's borders from the texture's real pixel size
        (not the brush ImageSize), so those must be saved at 1 texel = 1 UMG unit."""
        img = Image.fromarray((np.clip(self.px, 0, 1) * 255).astype(np.uint8), "RGBA")
        img = img.resize((max(1, round(self.w * scale)), max(1, round(self.h * scale))), Image.LANCZOS)
        os.makedirs(OUT, exist_ok=True)
        img.save(os.path.join(OUT, name + ".png"))
        print("wrote", name, self.w, self.h)


def blur(mask, radius):
    img = Image.fromarray((np.clip(mask, 0, 1) * 255).astype(np.uint8), "L")
    return np.asarray(img.filter(ImageFilter.GaussianBlur(radius * SS)), dtype=np.float64) / 255.0


def dilate(mask, radius):
    img = Image.fromarray((np.clip(mask, 0, 1) * 255).astype(np.uint8), "L")
    size = max(3, int(radius * SS * 2) | 1)
    return np.asarray(img.filter(ImageFilter.MaxFilter(size)), dtype=np.float64) / 255.0


def erode(mask, radius):
    img = Image.fromarray((np.clip(mask, 0, 1) * 255).astype(np.uint8), "L")
    size = max(3, int(radius * SS * 2) | 1)
    return np.asarray(img.filter(ImageFilter.MinFilter(size)), dtype=np.float64) / 255.0


def shift(mask, dx, dy):
    """Move a mask by (dx, dy) texture pixels, filling with zero."""
    out = np.zeros_like(mask)
    ix, iy = int(round(dx * SS)), int(round(dy * SS))
    H, W = mask.shape
    xs0, xs1 = max(0, -ix), min(W, W - ix)
    ys0, ys1 = max(0, -iy), min(H, H - iy)
    out[ys0 + iy:ys1 + iy, xs0 + ix:xs1 + ix] = mask[ys0:ys1, xs0:xs1]
    return out


def noise(cv, cell, seed, stretch=1.0):
    """Smooth value noise in [-0.5, 0.5]. stretch > 1 elongates it horizontally (brush strokes)."""
    rng = np.random.default_rng(seed)
    gw = max(2, int(cv.W / (cell * SS * stretch)) + 2)
    gh = max(2, int(cv.H / (cell * SS)) + 2)
    small = (rng.random((gh, gw)) * 255).astype(np.uint8)
    img = Image.fromarray(small, "L").resize((cv.W, cv.H), Image.BICUBIC)
    return np.asarray(img, dtype=np.float64) / 255.0 - 0.5


def painterly(cv, color, seed, amp=0.10, cell=10.0):
    """Modulates a colour field with soft blotches and horizontal strokes (hand-painted look)."""
    n = noise(cv, cell, seed) * 0.6 + noise(cv, cell * 0.45, seed + 1, stretch=4.0) * 0.4
    out = np.array(color, dtype=np.float64, copy=True)
    out[..., :3] = np.clip(out[..., :3] * (1.0 + amp * 2.0 * n[..., None]), 0, 1)
    return out


# ------------------------------------------------------------------------------------ shapes

def octagon(x0, y0, x1, y1, c):
    return [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)]


def oct_in(x0, y0, x1, y1, c, d):
    return octagon(x0 + d, y0 + d, x1 - d, y1 - d, max(c - d * 0.414, 0.5))


def star_pts(cx, cy, r_out, r_in, n=5, rot=-90.0):
    pts = []
    for i in range(n * 2):
        r = r_out if i % 2 == 0 else r_in
        a = math.radians(rot + i * 180.0 / n)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def diamond(cx, cy, rx, ry):
    return [(cx, cy - ry), (cx + rx, cy), (cx, cy + ry), (cx - rx, cy)]


def thorn_pts(bx, by, ang, length, width, curl=0.25, steps=14):
    """Tapered, curled spike from base (bx, by) in direction ang (degrees, 0 = +x, 90 = +y/down)."""
    a = math.radians(ang)
    dx, dy = math.cos(a), math.sin(a)
    px, py = -dy, dx
    left, right = [], []
    for i in range(steps + 1):
        s = i / steps
        cx = bx + dx * length * s + px * curl * length * s * s
        cy = by + dy * length * s + py * curl * length * s * s
        hw = width * 0.5 * (1 - s) ** 1.05
        left.append((cx + px * hw, cy + py * hw))
        right.append((cx - px * hw, cy - py * hw))
    return left + right[::-1]


def metal_fill(cv, metal, y0, y1, bright=1.0):
    g = cv.vgrad([(0.0, metal.hi), (0.28, metal.lt), (0.62, metal.mid), (1.0, metal.dk)], y0, y1)
    g[..., :3] = np.clip(g[..., :3] * bright, 0, 1)
    return g


def bevel(cv, mask, metal, d=1.4, hi=0.75, lo=0.6):
    """Light top/left edges, dark bottom/right edges of a mask."""
    lit = np.clip(mask - shift(mask, d * 0.5, d), 0, 1)
    dark = np.clip(mask - shift(mask, -d * 0.4, -d), 0, 1)
    cv.paint(lit, metal.hi, hi)
    cv.paint(dark, metal.dk, lo)


def metal_shape(cv, mask, metal, y0, y1, outline=1.6, bright=1.0, seed=0, glints=True):
    """Chunky painted metal object: dark outline, gradient, bevel, worn blotches and glints."""
    if outline > 0:
        cv.paint(dilate(mask, outline), OUTLINE, 0.92)
    fill = painterly(cv, metal_fill(cv, metal, y0, y1, bright), seed, amp=0.12, cell=6.0)
    cv.paint(mask, fill)
    bevel(cv, mask, metal)
    if glints:
        cv.paint(mask * np.clip(noise(cv, 3.0, seed + 7, stretch=3.0) * 4.0 - 1.1, 0, 1), metal.hi, 0.55)


def thorn(cv, bx, by, ang, length, width, metal, curl=0.25, seed=0, outline=1.4):
    pts = thorn_pts(bx, by, ang, length, width, curl)
    m = cv.mask_poly(pts)
    ys = [p[1] for p in pts]
    metal_shape(cv, m, metal, min(ys) - 1, max(ys) + 1, outline=outline, seed=seed, glints=False)
    # bright spine highlight on the lit side
    a = math.radians(ang)
    ox, oy = -math.sin(a) * width * 0.15, math.cos(a) * width * 0.15
    hl = cv.mask_poly(thorn_pts(bx + ox - 0.4, by + oy - 0.6, ang, length * 0.85, width * 0.3, curl))
    cv.paint(hl * m, metal.hi, 0.7)


def sparkle(cv, cx, cy, r, glow=True, color=GOLD_HI, glow_col=None):
    """Four-point twinkle with long rays, a smaller diagonal twinkle and a soft glow."""
    if glow:
        cv.paint_under(blur(cv.mask_ellipse(cx - r * 0.3, cy - r * 0.3, cx + r * 0.3, cy + r * 0.3), r * 0.2),
                       glow_col if glow_col is not None else hexc("#ffbe5a"), 0.85)
    diag = cv.mask_poly(star_pts(cx, cy, r * 0.42, r * 0.07, n=4, rot=-45.0))
    cv.paint(diag, GOLD_LT, 0.8)
    m = cv.mask_poly(star_pts(cx, cy, r, r * 0.13, n=4, rot=-90.0))
    cv.paint(dilate(m, 0.6), GOLD_DK, 0.45)
    cv.paint(m, color)
    cv.paint(blur(cv.mask_ellipse(cx - r * 0.2, cy - r * 0.2, cx + r * 0.2, cy + r * 0.2), r * 0.06), hexc("#ffffff"), 1.0)


def corner_claws(cv, x0, y0, x1, y1, c, metal, size, seed=0):
    """A curled thorn claw out of every chamfered corner plus a small spur on the top/bottom bars."""
    for sx, sy, base_x, base_y in ((-1, -1, x0 + c * 0.5, y0 + c * 0.5), (1, -1, x1 - c * 0.5, y0 + c * 0.5),
                                   (-1, 1, x0 + c * 0.5, y1 - c * 0.5), (1, 1, x1 - c * 0.5, y1 - c * 0.5)):
        # main claw: out of the corner, leaning sideways, curling back towards the bar
        ang = math.degrees(math.atan2(sy * 0.8, sx * 1.0))
        curl = -0.22 * sx * sy
        thorn(cv, base_x, base_y, ang, size * 1.05, size * 0.85, metal, curl=curl, seed=seed)
        # small spur on the horizontal bar, swept outward
        spur_x = (x0 + c + size * 0.9) if sx < 0 else (x1 - c - size * 0.9)
        spur_y = y0 if sy < 0 else y1
        thorn(cv, spur_x, spur_y, 90 * sy + 40 * sx * sy * -1, size * 0.5, size * 0.38, metal, curl=0.2 * sx * sy, seed=seed + 3)
        # small stud where the claw meets the frame
        st = cv.mask_ellipse(base_x - size * 0.2, base_y - size * 0.2, base_x + size * 0.2, base_y + size * 0.2)
        metal_shape(cv, st, metal, base_y - size * 0.2, base_y + size * 0.2, outline=0.8, glints=False)


# ------------------------------------------------------------------------------------ buttons

# Button textures are 2x their UMG size (the button brushes in WBP_PAB_Button are 256 x 80).
BTN_W, BTN_H = 512, 160
BTN_PAD_X, BTN_PAD_Y = 32, 24  # transparent room for claws and glow (UMG: 16 x 12)
BTN_CHAMFER = 22


def button_frame(cv, x0, y0, x1, y1, c, metal, frame_w, face_stops, seed, glow=None, glow_a=0.0, face_k=1.0,
                 face_glow=None, claws=True, claw_size=14.0, primary=False):
    outer = cv.mask_poly(octagon(x0, y0, x1, y1, c))
    inner = cv.mask_poly(oct_in(x0, y0, x1, y1, c, frame_w))
    ring = np.clip(outer - inner, 0, 1)
    iy0, iy1 = y0 + frame_w, y1 - frame_w

    # face
    fill = cv.vgrad(face_stops, iy0, iy1)
    fill[..., :3] = np.clip(fill[..., :3] * face_k, 0, 1)
    fill = painterly(cv, fill, seed, amp=0.09, cell=14.0)
    cv.paint(inner, fill)
    if face_glow is not None:
        cx = (x0 + x1) * 0.5
        centre = cv.mask_ellipse(cx - (x1 - x0) * 0.36, iy0 + 2, cx + (x1 - x0) * 0.36, iy1 - 2)
        cv.paint(blur(centre, (iy1 - iy0) * 0.35) * inner, face_glow[0], face_glow[1])
    # glossy top band and darker bottom inside the face
    band = inner * np.clip(1 - (cv.yy() - iy0) / ((iy1 - iy0) * 0.42), 0, 1) ** 1.8
    cv.paint(band, hexc("#ffffff"), 0.16)
    cv.paint(inner * np.clip((cv.yy() - (iy1 - (iy1 - iy0) * 0.3)) / ((iy1 - iy0) * 0.3), 0, 1), OUTLINE, 0.22)
    # inner shadow along the frame (primary: a hot pink inner glow instead) + thin light line just inside it
    if primary:
        cv.paint(inner * blur(1 - inner, 5.0) * 1.8, hexc("#f4a2ff"), 0.55)
    else:
        cv.paint(inner * blur(1 - inner, 3.0) * 1.6, OUTLINE, 0.55)
    line = np.clip(cv.mask_poly(oct_in(x0, y0, x1, y1, c, frame_w + 3.0)) - cv.mask_poly(oct_in(x0, y0, x1, y1, c, frame_w + 4.6)), 0, 1)
    cv.paint(line, metal.hi, 0.22)

    # frame
    cv.paint(np.clip(dilate(outer, 2.4) - inner, 0, 1), OUTLINE, 0.95)
    frame = painterly(cv, metal_fill(cv, metal, y0, y1, 1.08 if primary else 1.0), seed + 11, amp=0.07, cell=8.0)
    cv.paint(ring, frame)
    bevel(cv, ring, metal, d=2.0, hi=0.85, lo=0.6)
    # long worn glints along the bars
    cv.paint(ring * np.clip(noise(cv, 6.0, seed + 5, stretch=6.0) * 4.0 - 1.0, 0, 1), metal.hi, 0.55)
    if primary:
        # hot inner rim: the artboard's primary frame glows from inside
        rim = np.clip(cv.mask_poly(oct_in(x0, y0, x1, y1, c, frame_w * 0.35)) - cv.mask_poly(oct_in(x0, y0, x1, y1, c, frame_w * 0.65)), 0, 1)
        cv.paint(rim, hexc("#fff6c8"), 0.55)
    # dark groove between frame and face
    groove = np.clip(inner - erode(inner, 1.2), 0, 1)
    cv.paint(groove, OUTLINE, 0.8)

    if claws:
        corner_claws(cv, x0, y0, x1, y1, c, metal, claw_size, seed=seed + 20)

    if glow is not None and glow_a > 0:
        shape = dilate(outer, 2.0)
        cv.paint_under(blur(shape, 8.0), glow, min(glow_a * 1.3, 1.0))
        cv.paint_under(blur(shape, 3.0), glow, min(glow_a, 1.0) * 0.8)
    return outer


def button(name, primary, state, W=BTN_W, H=BTN_H, pad_x=BTN_PAD_X, pad_y=BTN_PAD_Y, c=BTN_CHAMFER, claw=24.0):
    cv = Canvas(W, H)
    x0, y0, x1, y1 = pad_x, pad_y, W - pad_x, H - pad_y
    hover, pressed, disabled = state == "hover", state == "pressed", state == "disabled"
    k = 1.16 if hover else 0.8 if pressed else 1.0
    if disabled:
        metal = GREYM
        stops = [(0, hexc("#5e5870")), (1, hexc("#36303f"))]
        glow, glow_a, face_glow = None, 0.0, None
    elif primary:
        metal = HOTGOLDM
        stops = [(0, P_TOP), (0.5, P_MID), (1, P_BOT)]
        glow, glow_a = GOLD_GLOW, (1.0 if hover else 0.8)
        face_glow = (hexc("#e8b0ff"), 0.3)
    else:
        metal = GOLDM if hover else COPPERM
        stops = [(0, S_TOP), (1, S_BOT)]
        glow, glow_a = (hexc("#c88cff"), 0.45) if hover else (None, 0.0)
        face_glow = (hexc("#8a58c0"), 0.25)
    frame_w = 16.0 if primary else 11.0
    button_frame(cv, x0, y0, x1, y1, c, metal, frame_w, stops, seed=7 if primary else 3, glow=glow, glow_a=glow_a,
                 face_k=k, face_glow=face_glow, claw_size=claw, primary=primary)
    cv.save(name, 0.5)


def nub(name, metal, direction, gem=True, W=44, H=80):
    """Pointed leaf nub on a button's side (left: direction -1): grows out of the frame (its base covers the
    frame bar 16..20 UMG units in from the button edge) to a point at the button edge. UMG 22 x 40 (PABUI NubSize)."""
    cv = Canvas(W, H)
    cy = H * 0.5
    tip, base = 2.0, W - 1.0
    if direction > 0:
        tip, base = W - 2.0, 1.0
    mid = tip + (base - tip) * 0.5
    hh = H * 0.2
    leaf = cv.mask_poly([(tip, cy), (mid, cy - hh), (base, cy - hh * 0.95), (base, cy + hh * 0.95), (mid, cy + hh)])
    # small thorns above and below, swept outwards
    length = abs(base - tip) * 0.55
    bx = base + 8 * direction
    for vy in (-1, 1):
        ang = 180 - vy * 38 if direction < 0 else vy * 38
        thorn(cv, bx, cy + vy * hh * 1.05, ang, length, 7.0, metal, curl=0.25 * vy * -direction, seed=31)
    metal_shape(cv, leaf, metal, cy - hh, cy + hh, outline=2.0, seed=29)
    if gem:
        gx = tip + (base - tip) * 0.45
        g = cv.mask_poly(diamond(gx, cy, 5.5, 7.5))
        cv.paint(dilate(g, 0.8), OUTLINE, 0.8)
        cv.paint(g, cv.vgrad([(0, hexc("#ffffff")), (0.4, hexc("#e8d4ff")), (1, hexc("#8f62c8"))], cy - 7.5, cy + 7.5))
    cv.save(name)


def square_button(name, state):
    cv = Canvas(128, 128)
    hover, pressed = state == "hover", state == "pressed"
    k = 1.16 if hover else 0.8 if pressed else 1.0
    metal = GOLDM if hover else COPPERM
    glow, glow_a = (hexc("#c88cff"), 0.45) if hover else (None, 0.0)
    button_frame(cv, 20, 20, 108, 108, 16, metal, 7.0, [(0, S_TOP), (1, S_BOT)], seed=5, glow=glow, glow_a=glow_a,
                 face_k=k, face_glow=(hexc("#8a58c0"), 0.25), claw_size=18.0)
    cv.save(name, 0.5)


# ------------------------------------------------------------------------------------ panel

def panel():
    """Dark violet panel, thin rose-copper frame, thorn-curl corners. 2x UMG size (PanelSize 192)."""
    S = 384
    cv = Canvas(S, S)
    m, c, fw = 30.0, 26.0, 8.0
    outer = cv.mask_poly(octagon(m, m, S - m, S - m, c))
    inner = cv.mask_poly(oct_in(m, m, S - m, S - m, c, fw))
    cv.paint(blur(outer, 8), hexc("#05010c"), 0.5)
    fill = painterly(cv, cv.vgrad([(0, PANEL_TOP), (1, PANEL_BOT)], m, S - m), 41, amp=0.07, cell=26.0)
    fill[..., 3] = 0.94
    cv.paint(inner, fill)
    cv.paint(inner * blur(1 - inner, 5.0) * 1.5, hexc("#0c0418"), 0.6)
    line = np.clip(cv.mask_poly(oct_in(m, m, S - m, S - m, c, fw + 5)) - cv.mask_poly(oct_in(m, m, S - m, S - m, c, fw + 6.6)), 0, 1)
    cv.paint(line, COPPER_LT, 0.25)
    ring = np.clip(outer - inner, 0, 1)
    cv.paint(np.clip(dilate(outer, 2.2) - inner, 0, 1), OUTLINE, 0.95)
    cv.paint(ring, painterly(cv, metal_fill(cv, COPPERM, m, m + 40), 43, amp=0.18, cell=6.0))
    bevel(cv, ring, COPPERM, d=1.8, hi=0.85, lo=0.7)
    cv.paint(ring * np.clip(noise(cv, 5.0, 44, stretch=4.0) * 4.0 - 0.9, 0, 1), COPPER_HI, 0.6)
    corner_claws(cv, m, m, S - m, S - m, c, COPPERM, 30.0, seed=45)
    cv.save("T_UI_Panel", 0.5)


# ------------------------------------------------------------------------------------ plaque & ribbon

def plaque():
    """Winged title plate (Artboard/styles_menu_03 'Lobby' / 'Settings'): pointed ends with swept gold blades,
    violet face, chunky gold frame. 2x UMG size (PlaqueSize 400 x 104). Crest and pendant are separate."""
    W, H = 800, 208
    cv = Canvas(W, H)
    x0, y0, x1, y1 = 40, 44, W - 40, H - 44
    ym = (y0 + y1) * 0.5
    run = (y1 - y0) * 0.62

    def hexa(d):
        return [(x0 + run + d * 0.35, y0 + d), (x1 - run - d * 0.35, y0 + d), (x1 - d * 1.9, ym),
                (x1 - run - d * 0.35, y1 - d), (x0 + run + d * 0.35, y1 - d), (x0 + d * 1.9, ym)]

    outer = cv.mask_poly(hexa(0))
    inner = cv.mask_poly(hexa(12))
    # blades behind the plate: a long one swept out of each end corner, a short spike off each bar
    for side in (-1, 1):
        ex = x0 + run * 0.55 if side < 0 else x1 - run * 0.55
        for vy in (-1, 1):
            ang = 180 - vy * 40 if side < 0 else vy * 40
            thorn(cv, ex, ym + vy * (y1 - y0) * 0.34, ang, 46, 22, GOLDM, curl=0.3 * vy * side, seed=51, outline=2.2)
            ang2 = (270 + 30 * side) if vy < 0 else (90 - 30 * side)
            bx = x0 + run + 30 if side < 0 else x1 - run - 30
            thorn(cv, bx, y0 + 4 if vy < 0 else y1 - 4, ang2, 22, 12, GOLDM, curl=-0.3 * side * vy, seed=52)
    # face
    fy0, fy1 = y0 + 12, y1 - 12
    face = painterly(cv, cv.vgrad([(0, hexc("#9450e0")), (0.5, hexc("#6a2cc0")), (1, hexc("#45188c"))], fy0, fy1), 53, amp=0.1, cell=16.0)
    cv.paint(inner, face)
    cx = W * 0.5
    cv.paint(blur(cv.mask_ellipse(cx - 230, fy0, cx + 230, fy1), 20) * inner, hexc("#d29cff"), 0.3)
    cv.paint(inner * np.clip(1 - (cv.yy() - fy0) / ((fy1 - fy0) * 0.45), 0, 1) ** 1.6, hexc("#ffffff"), 0.15)
    cv.paint(inner * blur(1 - inner, 4.0) * 1.6, OUTLINE, 0.6)
    # frame
    ring = np.clip(outer - inner, 0, 1)
    cv.paint(np.clip(dilate(outer, 3.0) - inner, 0, 1), OUTLINE, 0.95)
    cv.paint(ring, painterly(cv, metal_fill(cv, GOLDM, y0, y1), 54, amp=0.16, cell=6.0))
    bevel(cv, ring, GOLDM, d=2.4, hi=0.85, lo=0.7)
    cv.paint(ring * np.clip(noise(cv, 5.0, 55, stretch=4.0) * 4.0 - 0.9, 0, 1), GOLD_HI, 0.6)
    groove = np.clip(cv.mask_poly(hexa(5.5)) - cv.mask_poly(hexa(7.5)), 0, 1)
    cv.paint(groove, GOLD_DK, 0.7)
    cv.paint(np.clip(inner - erode(inner, 1.5), 0, 1), OUTLINE, 0.8)
    # end studs
    for sx in (x0 + 22, x1 - 22):
        st = cv.mask_poly(diamond(sx, ym, 9, 12))
        metal_shape(cv, st, GOLDM, ym - 12, ym + 12, outline=1.2, seed=56)
    # warm glow around everything
    shape = np.clip(cv.px[..., 3] * 1.0, 0, 1)
    cv.paint_under(blur(shape, 12.0), GOLD_GLOW, 0.5)
    cv.save("T_UI_Plaque", 0.5)


def crest():
    """Star crest on top of the plaque, flanked by two gold curls. UMG 96 x 64."""
    W, H = 192, 128
    cv = Canvas(W, H)
    cx, cy = W * 0.5, 66
    for side in (-1, 1):
        thorn(cv, cx + side * 20, cy + 26, -90 + side * 62, 46, 14, GOLDM, curl=0.45 * side, seed=61)
    cv.paint(cv.mask_poly(star_pts(cx, cy, 60, 5, n=8, rot=-90)), GOLD_LT, 0.45)
    s = cv.mask_poly(star_pts(cx, cy, 44, 16, n=8, rot=-90))
    metal_shape(cv, s, GOLDM, cy - 44, cy + 44, outline=2.4, seed=62)
    core = cv.mask_ellipse(cx - 7, cy - 7, cx + 7, cy + 7)
    cv.paint(core, GOLD_HI)
    cv.paint_under(blur(cv.mask_ellipse(cx - 34, cy - 34, cx + 34, cy + 34), 14), hexc("#ffc451"), 0.75)
    cv.save("T_UI_Crest")


def pendant():
    """Small violet-gem diamond hanging under the plaque. UMG 32 x 32."""
    S = 64
    cv = Canvas(S, S)
    d = cv.mask_poly(diamond(32, 30, 18, 24))
    metal_shape(cv, d, GOLDM, 6, 54, outline=1.8, seed=63)
    g = cv.mask_poly(diamond(32, 30, 9, 13))
    cv.paint(g, cv.vgrad([(0, hexc("#e8c8ff")), (0.5, hexc("#a060f0")), (1, hexc("#4a1a9a"))], 17, 43))
    cv.paint(cv.mask_ellipse(28, 22, 33, 27), hexc("#ffffff"), 0.85)
    cv.save("T_UI_Pendant")


def ribbon():
    """Arched gold scroll banner with folded tails (the 'Orb Masters' subtitle banner). UMG 400 x 88."""
    W, H = 800, 176
    cv = Canvas(W, H)
    bend = 16.0
    x0, x1 = 100, W - 100
    top0, bot0 = 44.0, 112.0

    def arch(x):
        t = (x - W * 0.5) / (W * 0.5)
        return bend * t * t  # ends hang lower

    # tails behind the band
    for side in (-1, 1):
        inner_x = W * 0.5 + side * (W * 0.5 - 150)
        tx = W * 0.5 + side * (W * 0.5 - 10)
        t0, t1 = top0 + arch(inner_x) + 20, bot0 + arch(inner_x) + 30
        pts = [(inner_x, t0), (tx, t0 + 6), (tx - side * 30, (t0 + t1) * 0.5 + 3), (tx, t1 + 6), (inner_x, t1)]
        m = cv.mask_poly(pts)
        cv.paint(dilate(m, 2.4), OUTLINE, 0.95)
        cv.paint(m, painterly(cv, cv.vgrad([(0, hexc("#e09a40")), (1, hexc("#8a4418"))], t0, t1), 71, amp=0.14, cell=6.0))
        bevel(cv, m, GOLDM, d=1.6, hi=0.5, lo=0.6)
        ln = np.clip(cv.mask_poly([(inner_x, t0 + 7), (tx - side * 4, t0 + 12), (tx - side * 4, t0 + 15), (inner_x, t0 + 10)]), 0, 1)
        cv.paint(ln, GOLD_DK, 0.6)
        fx = W * 0.5 + side * (W * 0.5 - 100)
        fold = cv.mask_poly([(fx, bot0 + arch(fx) - 2), (fx + side * 44, bot0 + arch(fx) - 2), (fx + side * 44, t1 + 2)])
        cv.paint(dilate(fold, 1.0), OUTLINE, 0.9)
        cv.paint(fold, hexc("#5a2408"), 0.95)
    # main band
    n = 64
    top = [(x0 + (x1 - x0) * i / n, top0 + arch(x0 + (x1 - x0) * i / n)) for i in range(n + 1)]
    bot = [(x, y + (bot0 - top0)) for x, y in top]
    m = cv.mask_poly(top + bot[::-1])
    cv.paint(blur(m, 7), hexc("#000000"), 0.4)
    cv.paint(dilate(m, 2.6), OUTLINE, 0.95)
    band = painterly(cv, cv.vgrad([(0, hexc("#ffe7a0")), (0.35, hexc("#f9c86a")), (0.75, hexc("#e39a44")), (1, hexc("#b8682a"))],
                                  top0, bot0 + bend), 72, amp=0.12, cell=8.0)
    cv.paint(m, band)
    bevel(cv, m, GOLDM, d=2.2, hi=0.7, lo=0.7)
    for off in (7.0, (bot0 - top0) - 9.0):
        ln = cv.mask_line([(x, y + off) for x, y in top], 1.6)
        cv.paint(ln * m, hexc("#9a5420"), 0.55)
    cv.paint(m * np.clip(noise(cv, 5.0, 73, stretch=4.0) * 4.0 - 1.0, 0, 1), hexc("#fff6d8"), 0.5)
    cv.save("T_UI_Ribbon", 0.5)


# ------------------------------------------------------------------------------------ small parts

def arrow(name, direction):
    S = 128
    cv = Canvas(S, S)
    cx, cy = S * 0.5, S * 0.5
    pts = [(cx - 24, cy - 42), (cx + 36, cy), (cx - 24, cy + 42), (cx - 10, cy)]
    if direction < 0:
        pts = [(S - x, y) for x, y in pts]
    m = cv.mask_poly(pts)
    metal_shape(cv, m, GOLDM, cy - 42, cy + 42, outline=2.6, seed=81)
    lower = m * (cv.yy() > cy)
    cv.paint(lower, GOLD_DK, 0.3)
    cv.paint_under(blur(m, 7), GOLD_GLOW, 0.55)
    cv.save(name)


def text_field():
    """Dark inset field (the lobby code box / language dropdown). UMG 128 x 36."""
    W, H = 256, 72
    cv = Canvas(W, H)
    m = 3.0
    o = cv.mask_rrect(m, m, W - m, H - m, 12)
    cv.paint(o, hexc("#5c4388"), 0.95)
    i = cv.mask_rrect(m + 2.2, m + 2.2, W - m - 2.2, H - m - 2.2, 10)
    cv.paint(i, painterly(cv, cv.vgrad([(0, hexc("#170c2c")), (1, hexc("#26163f"))], m, H - m), 91, amp=0.08, cell=12.0))
    cv.paint(i * np.clip(1 - (cv.yy() - m - 2.2) / 10, 0, 1), hexc("#000000"), 0.45)
    cv.paint(np.clip(o - shift(o, 0, -1.5), 0, 1), hexc("#a58ad0"), 0.5)
    cv.save("T_UI_TextField", 0.5)


def slider_parts():
    W, H = 128, 24
    cv = Canvas(W, H)
    o = cv.mask_rrect(1, 3, W - 1, H - 3, 8)
    cv.paint(o, hexc("#4f3a78"), 0.95)
    i = cv.mask_rrect(2.5, 4.5, W - 2.5, H - 4.5, 7)
    cv.paint(i, cv.vgrad([(0, hexc("#0e0620")), (1, hexc("#2a1850"))], 5, H - 5))
    cv.save("T_UI_SliderBar", 0.5)


def slider_fill():
    W, H = 128, 24
    cv = Canvas(W, H)
    o = cv.mask_rrect(2, 4, W - 2, H - 4, 8)
    cv.paint(o, cv.vgrad([(0, hexc("#f0c8ff")), (0.45, hexc("#b45cf6")), (1, hexc("#7426cc"))], 4, H - 4))
    cv.paint(o * np.clip(1 - (cv.yy() - 4) / 6, 0, 1), hexc("#ffffff"), 0.35)
    cv.save("T_UI_SliderFill", 0.5)


def slider_orb():
    S = 64
    cv = Canvas(S, S)
    o = cv.mask_ellipse(12, 12, 52, 52)
    cv.paint(blur(cv.mask_ellipse(6, 6, 58, 58), 5), hexc("#ff9ad8"), 0.7)
    cv.paint(dilate(o, 1.4), hexc("#6a3a7a"), 0.9)
    yy, xx = cv.yy(), cv.xx()
    d = np.sqrt((xx - 28) ** 2 + (yy - 26) ** 2) / 28
    col = np.zeros(cv.px.shape)
    for c in range(3):
        col[..., c] = np.interp(d, [0, 0.35, 1], [1.0, hexc("#ffe6ee")[c], hexc("#e09ab8")[c]])
    col[..., 3] = 1
    cv.paint(o, col)
    cv.save("T_UI_SliderThumb")


def sparkle_tex():
    S = 128
    cv = Canvas(S, S)
    sparkle(cv, 64, 64, 58)
    cv.save("T_UI_Sparkle")


# ------------------------------------------------------------------------------------ icons

def icon(name, shape_fn):
    S = 128
    cv = Canvas(S, S)
    m = np.clip(shape_fn(cv), 0, 1)
    icon_metal = Metal(hexc("#fff8dc"), hexc("#ffe08c"), hexc("#f8b850"), hexc("#c27428"))
    metal_shape(cv, m, icon_metal, 12, 116, outline=2.0, seed=101, glints=False)
    cv.paint(m * np.clip(1 - (cv.yy() - 12) / 40, 0, 1), GOLD_HI, 0.35)
    cv.save(name)


def ic_play(cv):
    return cv.mask_poly([(34, 16), (112, 64), (34, 112)])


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
    m = cv.mask_rrect(16, 74, 42, 112, 4)
    m = np.maximum(m, cv.mask_rrect(51, 50, 77, 112, 4))
    return np.maximum(m, cv.mask_rrect(86, 18, 112, 112, 4))


def ic_door(cv):
    """Door in a frame with a knob (the artboard's Quit icon)."""
    frame = cv.mask_rrect(22, 10, 106, 118, 10)
    hole = cv.mask_rrect(34, 22, 94, 118, 5)
    door = cv.mask_poly([(40, 26), (92, 20), (92, 118), (40, 112)])
    m = np.clip(frame - hole, 0, 1)
    m = np.maximum(m, door)
    knob = cv.mask_ellipse(76, 62, 86, 72)
    return np.clip(m - knob * 0.9, 0, 1)


def ic_back(cv):
    head = cv.mask_poly([(10, 64), (62, 16), (62, 112)])
    shaft = cv.mask_rrect(56, 44, 116, 84, 10)
    return np.maximum(head, shaft)


def ic_star(cv):
    return cv.mask_poly(star_pts(64, 68, 56, 25))


def ic_check(cv):
    return cv.mask_poly([(14, 66), (32, 48), (54, 70), (98, 22), (116, 40), (54, 104)])


def ic_people(cv):
    m = cv.mask_ellipse(46, 12, 82, 48)
    m = np.maximum(m, cv.mask_ellipse(30, 54, 98, 130) * (cv.yy() < 110))
    for ox in (-34, 34):
        m2 = cv.mask_ellipse(64 + ox - 14, 26, 64 + ox + 14, 54)
        m2 = np.maximum(m2, cv.mask_ellipse(64 + ox - 24, 60, 64 + ox + 24, 120) * (cv.yy() < 104))
        m = np.maximum(m, m2)
    return m


def ic_refresh(cv):
    ring = cv.mask_ellipse(20, 20, 108, 108) - cv.mask_ellipse(38, 38, 90, 90)
    cut = cv.mask_poly([(64, 64), (128, 30), (128, 0), (64, 0)])
    ring = np.clip(ring - cut, 0, 1)
    head = cv.mask_poly([(84, 6), (120, 40), (76, 50)])
    return np.maximum(ring, head)


# ------------------------------------------------------------------------------------ styles_menu_03 parts

def tab(name, state):
    """Settings tab: dark chamfered plate; selected glows with an orange-gold rim. UMG 96 x 32."""
    W, H = 192, 64
    cv = Canvas(W, H)
    x0, y0, x1, y1 = 8, 8, W - 8, H - 8
    c = 7
    o = cv.mask_poly(octagon(x0, y0, x1, y1, c))
    i = cv.mask_poly(oct_in(x0, y0, x1, y1, c, 3.0 if state == "selected" else 2.0))
    if state == "selected":
        cv.paint(o, painterly(cv, metal_fill(cv, GOLDM, y0, y1, 1.05), 111, amp=0.12, cell=5.0))
        cv.paint(i, painterly(cv, cv.vgrad([(0, hexc("#8a4ad6")), (1, hexc("#5a28a6"))], y0, y1), 112, amp=0.08, cell=12.0))
        cv.paint(i * np.clip(1 - (cv.yy() - y0) / ((y1 - y0) * 0.5), 0, 1), hexc("#ffffff"), 0.18)
        cv.paint(i * blur(1 - i, 2.0) * 1.5, hexc("#ffb060"), 0.5)
        cv.paint_under(blur(dilate(o, 1.5), 4.0), GOLD_GLOW, 0.9)
    else:
        k = 1.25 if state == "hover" else 1.0
        cv.paint(o, hexc("#5a3f86"), 0.95)
        g = cv.vgrad([(0, hexc("#3c2566")), (1, hexc("#2c1a4c"))], y0, y1)
        g[..., :3] = np.clip(g[..., :3] * k, 0, 1)
        cv.paint(i, painterly(cv, g, 113, amp=0.08, cell=12.0))
        cv.paint(np.clip(o - shift(o, 0, 1.2), 0, 1), hexc("#9a80c8"), 0.4)
    cv.save(name, 0.5)


def inset_panel():
    S = 128
    cv = Canvas(S, S)
    o = cv.mask_rrect(4, 4, S - 4, S - 4, 14)
    cv.paint(o, hexc("#44306c"), 0.9)
    i = cv.mask_rrect(5.5, 5.5, S - 5.5, S - 5.5, 13)
    cv.paint(i, painterly(cv, cv.vgrad([(0, hexc("#1c1036")), (1, hexc("#241544"))], 4, S - 4), 121, amp=0.06, cell=16.0), 0.9)
    cv.paint(i * np.clip(1 - (cv.yy() - 5.5) / 10, 0, 1), hexc("#000000"), 0.3)
    cv.save("T_UI_Inset", 0.5)


def score_row(name, me):
    W, H = 256, 72
    cv = Canvas(W, H)
    x0, y0, x1, y1 = 4, 4, W - 4, H - 4
    o = cv.mask_rrect(x0, y0, x1, y1, 12)
    cv.paint(o, GOLD if me else hexc("#4a3676"), 0.95 if me else 0.85)
    i = cv.mask_rrect(x0 + (2.4 if me else 1.6), y0 + (2.4 if me else 1.6), x1 - (2.4 if me else 1.6), y1 - (2.4 if me else 1.6), 10)
    top, bot = (hexc("#4c2c84"), hexc("#33196a")) if me else (hexc("#30205a"), hexc("#241646"))
    cv.paint(i, painterly(cv, cv.vgrad([(0, top), (1, bot)], y0, y1), 131 + me, amp=0.06, cell=14.0))
    cv.paint(i * np.clip(1 - (cv.yy() - y0) / ((y1 - y0) * 0.5), 0, 1), hexc("#ffffff"), 0.06)
    if me:
        cv.paint_under(blur(dilate(o, 1.0), 3.0), GOLD_GLOW, 0.6)
    cv.save(name, 0.5)


def rank_badge(name, metal):
    """Scalloped medallion (scoreboard ranks): notched rim, bevelled face."""
    S = 96
    cv = Canvas(S, S)
    cx, cy = 48, 48
    rim = star_pts(cx, cy, 42, 37, n=10, rot=-90)
    m = cv.mask_poly(rim)
    metal_shape(cv, m, metal, cy - 42, cy + 42, outline=2.0, seed=141, glints=False)
    face = cv.mask_poly([(cx + 31 * math.cos(math.radians(a)), cy + 31 * math.sin(math.radians(a))) for a in range(-90, 270, 36)])
    cv.paint(dilate(face, 1.0) - face, OUTLINE, 0.35)
    cv.paint(face, painterly(cv, cv.vgrad([(0, metal.lt), (0.6, metal.mid), (1, metal.dk)], cy - 31, cy + 31), 142, amp=0.08, cell=8.0))
    cv.paint(face * np.clip(1 - (cv.yy() - (cy - 31)) / 26, 0, 1), metal.hi, 0.4)
    cv.save(name)


# ------------------------------------------------------------------------------------ lobby parts (styles_lobby_host / _client)

def ic_crown(cv):
    """Three-pointed crown with ball tips over a band."""
    m = cv.mask_poly([(14, 98), (10, 36), (40, 66), (64, 22), (88, 66), (118, 36), (114, 98)])
    m = np.maximum(m, cv.mask_rrect(14, 92, 114, 114, 5))
    for cx, cy in ((10, 32), (64, 18), (118, 32)):
        m = np.maximum(m, cv.mask_ellipse(cx - 9, cy - 9, cx + 9, cy + 9))
    return m


def ic_hourglass(cv):
    top = cv.mask_rrect(22, 8, 106, 24, 6)
    bot = cv.mask_rrect(22, 104, 106, 120, 6)
    glass = cv.mask_poly([(32, 24), (96, 24), (96, 34), (70, 64), (96, 94), (96, 104), (32, 104), (32, 94), (58, 64), (32, 34)])
    hollow = cv.mask_poly([(42, 30), (86, 30), (86, 32), (66, 58), (66, 70), (86, 96), (86, 98), (42, 98), (42, 96), (62, 70), (62, 58), (42, 32)])
    sand = cv.mask_poly([(52, 44), (76, 44), (64, 58)])
    sand = np.maximum(sand, cv.mask_poly([(64, 78), (84, 98), (44, 98)]))
    return np.maximum(np.maximum(top, bot), np.maximum(np.clip(glass - hollow, 0, 1), sand))


def ic_heart(cv):
    m = cv.mask_ellipse(14, 22, 68, 76)
    m = np.maximum(m, cv.mask_ellipse(60, 22, 114, 76))
    return np.maximum(m, cv.mask_poly([(18, 62), (110, 62), (64, 116)]))


def ic_bolt(cv):
    return cv.mask_poly([(78, 6), (26, 72), (58, 72), (44, 122), (102, 50), (68, 50), (90, 6)])


def hat_mask(cv, s=1.0, ox=0.0, oy=0.0):
    """Wizard hat: bent cone over a wide brim (128 box)."""
    def t(pts):
        return [(ox + 64 + (x - 64) * s, oy + 64 + (y - 64) * s) for x, y in pts]
    cone = cv.mask_poly(t([(36, 86), (56, 34), (70, 14), (98, 6), (80, 24), (74, 46), (92, 86)]))
    brim = cv.mask_ellipse(*[v for v in (np.array(t([(8, 76), (120, 104)])).flatten())])
    return np.maximum(cone, brim)


def ic_hat(cv):
    return hat_mask(cv)


def avatar_frame():
    """Round portrait ring (gold, bevelled) around a transparent hole. UMG 64."""
    S = 128
    cv = Canvas(S, S)
    o = cv.mask_ellipse(4, 4, S - 4, S - 4)
    i = cv.mask_ellipse(13, 13, S - 13, S - 13)
    ring = np.clip(o - i, 0, 1)
    metal_shape(cv, ring, GOLDM, 4, S - 4, outline=1.6, seed=151, glints=True)
    cv.save("T_UI_AvatarFrame")


def avatar_hat():
    """Light, softly shaded hat for tinting with the house color (inside the portrait ring). UMG 64."""
    S = 128
    cv = Canvas(S, S)
    m = hat_mask(cv, 0.78, 0, 4)
    shade = cv.vgrad([(0, hexc("#ffffff")), (1, hexc("#b8b0c8"))], 14, 110)
    cv.paint(dilate(m, 2.0), hexc("#1e0820"), 0.55)
    cv.paint(m, painterly(cv, shade, 161, amp=0.05, cell=10.0))
    band = m * (np.abs(cv.yy() - 78) < 5) * (cv.xx() > 38) * (cv.xx() < 92)
    cv.paint(band, GOLD_LT, 0.95)
    cv.paint(m * np.clip(1 - (cv.xx() - 40) / 30, 0, 1) * (cv.yy() < 80), hexc("#ffffff"), 0.25)
    cv.save("T_UI_AvatarHat")


def empty_slot():
    """Dim person silhouette in a dark disc (an open seat). UMG 64."""
    S = 128
    cv = Canvas(S, S)
    disc = cv.mask_ellipse(6, 6, S - 6, S - 6)
    cv.paint(disc, hexc("#2a1c44"), 0.9)
    cv.paint(np.clip(disc - cv.mask_ellipse(9, 9, S - 9, S - 9), 0, 1), hexc("#6a5890"), 0.8)
    head = cv.mask_ellipse(46, 26, 82, 62)
    body = cv.mask_ellipse(28, 66, 100, 138) * disc
    cv.paint(np.maximum(head, body), hexc("#8e80aa"), 0.75)
    cv.save("T_UI_EmptySlot")


def ready_badge():
    """Green disc with a cream check (a ready wizard). UMG 32."""
    S = 96
    cv = Canvas(S, S)
    o = cv.mask_ellipse(6, 6, S - 6, S - 6)
    green = Metal(hexc("#d8ffb8"), hexc("#7ee05a"), hexc("#3caa34"), hexc("#14581c"))
    metal_shape(cv, o, green, 6, S - 6, outline=2.0, seed=171, glints=False)
    chk = cv.mask_poly([(24, 50), (34, 40), (44, 50), (68, 24), (78, 34), (44, 70)])
    cv.paint(dilate(chk, 1.2), hexc("#0c3a10"), 0.6)
    cv.paint(chk, hexc("#fffbe8"))
    cv.save("T_UI_ReadyBadge")


def random_arena():
    """Thumbnail for 'Random order': a night sky with three floating islands and a big gold question mark. 320 x 180."""
    from PIL import ImageFont
    W, H = 320, 180
    cv = Canvas(W, H)
    full = np.ones((cv.H, cv.W))
    cv.paint(full, painterly(cv, cv.vgrad([(0, hexc("#1a1048")), (0.6, hexc("#3a1f78")), (1, hexc("#6a3aa8"))], 0, H), 181, amp=0.08, cell=18.0))
    rng = np.random.default_rng(7)
    for _ in range(40):
        x, y, r = rng.uniform(4, W - 4), rng.uniform(4, H * 0.7), rng.uniform(0.6, 1.6)
        cv.paint(cv.mask_ellipse(x - r, y - r, x + r, y + r), hexc("#fff4d0"), rng.uniform(0.5, 1.0))
    for cx, cy, s in ((60, 128, 1.0), (260, 118, 0.8), (160, 150, 0.55)):
        top = cv.mask_ellipse(cx - 46 * s, cy - 10 * s, cx + 46 * s, cy + 10 * s)
        rock = cv.mask_poly([(cx - 44 * s, cy), (cx + 44 * s, cy), (cx + 10 * s, cy + 40 * s), (cx - 6 * s, cy + 46 * s)])
        cv.paint(rock, hexc("#3c2a5c"))
        cv.paint(top, hexc("#5aa04a"))
    cv.paint(cv.mask_ellipse(232, 14, 278, 60), hexc("#ffe9b8"), 0.9)
    font = ImageFont.truetype(os.path.join(os.path.dirname(OUT), "Fonts", "Alegreya-Black.ttf"), 150 * SS)
    img = Image.new("L", (cv.W, cv.H), 0)
    ImageDraw.Draw(img).text((cv.W / 2, cv.H * 0.47), "?", font=font, fill=255, anchor="mm")
    q = np.asarray(img, dtype=np.float64) / 255.0
    cv.paint(blur(dilate(q, 4), 6), GOLD_GLOW, 0.6)
    cv.paint(dilate(q, 2.5), OUTLINE, 0.9)
    metal_shape(cv, q, GOLDM, H * 0.15, H * 0.8, outline=0.0, seed=182, glints=False)
    cv.save("T_UI_ArenaRandom")


def lobby_parts():
    icon("T_UI_IconCrown", ic_crown)
    icon("T_UI_IconHourglass", ic_hourglass)
    icon("T_UI_IconHeart", ic_heart)
    icon("T_UI_IconBolt", ic_bolt)
    icon("T_UI_IconHat", ic_hat)
    avatar_frame()
    avatar_hat()
    empty_slot()
    ready_badge()
    random_arena()


# ------------------------------------------------------------------------------------ loading screen

ARTBOARD = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "Artboard")


def loading_image():
    """Artboard/style_loadingscreen_01 without its painted loading bar: the 16:9 frame above the bar."""
    src = Image.open(os.path.join(ARTBOARD, "style_loadingscreen_01.png")).convert("RGB")
    h = 760  # the bar's stars start at y ~775 of 941
    w = round(h * 16 / 9)
    x0 = 110  # keeps the lantern, the wizard with the cat and the castle gate
    img = src.crop((x0, 0, x0 + w, h))
    os.makedirs(OUT, exist_ok=True)
    img.save(os.path.join(OUT, "T_UI_LoadingScreen.png"))
    print("wrote T_UI_LoadingScreen", img.size)


def loading_spinner():
    """Ring of gold beads fading into a comet tail; the code spins it clockwise (head first, at 12 o'clock)."""
    S = 128
    cv = Canvas(S, S)
    cx = cy = S / 2
    ring_r = 44.0
    count = 12
    # soft dark halo so the beads read on any part of the painting
    cv.paint(blur(cv.mask_ellipse(cx - 58, cy - 58, cx + 58, cy + 58), 9), hexc("#140820"), 0.55)
    for i in reversed(range(count)):  # tail first, so the head paints on top
        t = i / (count - 1)
        a = math.radians(-i * 360.0 / count)
        x, y = cx + ring_r * math.sin(a), cy - ring_r * math.cos(a)
        r = 8.5 - 4.5 * t
        alpha = 1.0 - 0.85 * t
        if i == 0:
            cv.paint_under(blur(cv.mask_ellipse(x - r * 1.6, y - r * 1.6, x + r * 1.6, y + r * 1.6), r * 0.8), GOLD_GLOW, 0.75)
        dot = cv.mask_ellipse(x - r, y - r, x + r, y + r)
        cv.paint(dilate(dot, 1.6), OUTLINE, 0.7 * alpha)
        cv.paint(dot, cv.vgrad([(0, GOLD_HI), (0.5, GOLD_LT), (1, GOLD)], y - r, y + r), alpha)
        cv.paint(blur(cv.mask_ellipse(x - r * 0.45, y - r * 0.6, x + r * 0.15, y), r * 0.15), GOLD_HI, 0.8 * alpha)
    sparkle(cv, cx, cy - ring_r, 22, glow=False)
    cv.save("T_UI_LoadingSpinner")


def loading_parts():
    loading_image()
    loading_spinner()


if __name__ == "__main__":
    import sys
    loading_parts()
    if "loading" in sys.argv[1:]:
        sys.exit(0)
    lobby_parts()
    if "lobby" in sys.argv[1:]:
        sys.exit(0)
    for st in ("normal", "hover", "pressed", "disabled"):
        button("T_UI_BtnPrimary_" + st.capitalize(), True, st)
        button("T_UI_BtnSecondary_" + st.capitalize(), False, st)
    nub("T_UI_NubGold_L", HOTGOLDM, -1, gem=False)
    nub("T_UI_NubGold_R", HOTGOLDM, 1, gem=False)
    nub("T_UI_NubCopper_L", COPPERM, -1)
    nub("T_UI_NubCopper_R", COPPERM, 1)
    for st in ("normal", "hover", "pressed"):
        square_button("T_UI_BtnSquare_" + st.capitalize(), st)
    panel()
    plaque()
    crest()
    pendant()
    ribbon()
    for st in ("normal", "hover", "selected"):
        tab("T_UI_Tab_" + st.capitalize(), st)
    inset_panel()
    score_row("T_UI_ScoreRow", False)
    score_row("T_UI_ScoreRow_Me", True)
    rank_badge("T_UI_Rank1", GOLDM)
    rank_badge("T_UI_Rank2", SILVERM)
    rank_badge("T_UI_Rank3", BRONZEM)
    rank_badge("T_UI_RankN", VIOLETM)
    slider_fill()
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
