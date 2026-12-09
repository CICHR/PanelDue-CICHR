#!/usr/bin/env python3
"""PanelDue CICHR icon set.

Every icon is a small program on a 48x48 grid.

    py icons.py cpp              print the iconProgram/iconStart table for src/UI/Display.cpp
    py icons.py sheet out.png    render every icon at the sizes the UI uses (needs Pillow)

The sheet uses the same integer maths as DrawVectorGlyph, so it shows the pixels the panel draws.
"""
import math, sys

# Order must match enum class VectorIcon in Display.hpp
ORDER = ["Logo", "Home", "Print", "Console", "Settings", "Files", "Move", "Extrude", "Retract", "Macro",
         "HomeAll", "BedMesh", "Nozzle", "Bed", "Chamber", "Spindle", "Cnc", "Laser", "Fan", "Output", "Plus",
         "ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "Stop", "Pause", "Play", "Close", "Backspace",
         "Enter", "Shift", "Keyboard", "KeyboardHide", "Objects", "Quick", "MotorOff", "Edit", "Filament"]

OP = dict(END=0, LINE=1, LOOP=2, FILL=3, CIRCLE=4, DISC=5, RECT=6, FRECT=7, ARC=8)

def L(*p): return ("LINE", p)          # open polyline
def P(*p): return ("LOOP", p)          # closed polyline
def F(*p): return ("FILL", p)          # filled convex polygon
def C(x, y, r): return ("CIRCLE", (x, y, r))
def D(x, y, r): return ("DISC", (x, y, r))
def R(x1, y1, x2, y2, r): return ("RECT", (x1, y1, x2, y2, r))
def B(x1, y1, x2, y2, r): return ("FRECT", (x1, y1, x2, y2, r))
def A(x, y, r, a0, a1): return ("ARC", (x, y, r, a0 // 15, a1 // 15))   # degrees, 0 = right, 90 = down

def rot(pts, deg, c=24):
    a = math.radians(deg)
    out = []
    for x, y in pts:
        dx, dy = x - c, y - c
        out.append((round(c + dx * math.cos(a) - dy * math.sin(a)), round(c + dx * math.sin(a) + dy * math.cos(a))))
    return tuple(out)

def gear():
    pts = []
    for i in range(8):
        a = i * 45 - 90
        for r, da in ((14, -16), (20, -9), (20, 9), (14, 16)):
            t = math.radians(a + da)
            pts.append((round(24 + r * math.cos(t)), round(24 + r * math.sin(t))))
    return pts

BLADE = ((23, 20), (17, 15), (16, 8), (21, 4), (27, 6), (27, 15))

NOZZLE_BLOCK = R(12, 5, 36, 18, 3)
NOZZLE_CONE = F((16, 18), (32, 18), (27, 29), (24, 33), (21, 29))

ICONS = {
    # Brand mark: rounded square with three bars (a stylised panel)
    "Logo": [R(5, 5, 43, 43, 10), L((14, 17), (34, 17)), L((14, 24), (28, 24)), L((14, 31), (34, 31))],
    # House
    "Home": [L((5, 23), (24, 7), (43, 23)), L((11, 18), (11, 41), (37, 41), (37, 18)), L((20, 41), (20, 30), (28, 30), (28, 41))],
    # 3D printer: frame, gantry, nozzle, part on the bed
    "Print": [R(5, 4, 43, 44, 6), L((5, 14), (43, 14)), F((19, 14), (29, 14), (26, 20), (22, 20)),
              B(17, 27, 31, 37, 2), L((11, 38), (37, 38))],
    # Terminal window with prompt and cursor
    "Console": [R(4, 7, 44, 41, 6), L((12, 17), (19, 24), (12, 31)), L((23, 31), (35, 31))],
    # Gear with hub
    "Settings": [P(*gear()), C(24, 24, 6)],
    # Folder
    "Files": [P((5, 41), (5, 8), (18, 8), (22, 13), (43, 13), (43, 41)), L((5, 19), (43, 19))],
    # Four-way move
    "Move": [L((24, 5), (24, 43)), L((5, 24), (43, 24)), L((18, 11), (24, 5), (30, 11)), L((18, 37), (24, 43), (30, 37)),
             L((11, 18), (5, 24), (11, 30)), L((37, 18), (43, 24), (37, 30))],
    # Nozzle with arrow out of it (down) / into it (up)
    "Extrude": [R(14, 3, 34, 13, 2), F((17, 13), (31, 13), (27, 21), (21, 21)),
                L((24, 26), (24, 44)), L((16, 36), (24, 44), (32, 36))],
    "Retract": [R(14, 3, 34, 13, 2), F((17, 13), (31, 13), (27, 21), (21, 21)),
                L((24, 44), (24, 26)), L((16, 34), (24, 26), (32, 34))],
    # Script page with a play mark
    "Macro": [R(9, 4, 39, 44, 5), F((19, 15), (19, 33), (32, 24))],
    # Home all axes: house with an origin dot
    "HomeAll": [L((5, 23), (24, 7), (43, 23)), L((11, 18), (11, 41), (37, 41), (37, 18)), D(24, 30, 5)],
    # Bed mesh: perspective grid with a probe point
    "BedMesh": [P((14, 11), (43, 11), (34, 37), (5, 37)), L((24, 11), (15, 37)), L((33, 11), (25, 37)),
                L((11, 20), (40, 20)), L((8, 28), (37, 28))],
    # Hotend: heater block and nozzle
    "Nozzle": [NOZZLE_BLOCK, NOZZLE_CONE, L((14, 40), (34, 40))],
    # Heated bed: plate with rising heat
    "Bed": [B(5, 33, 43, 39, 2), L((15, 27), (12, 21), (15, 15), (12, 9)), L((25, 27), (22, 21), (25, 15), (22, 9)),
            L((35, 27), (32, 21), (35, 15), (32, 9))],
    # Enclosure with thermometer
    "Chamber": [R(5, 5, 43, 43, 6), L((24, 13), (24, 28)), D(24, 32, 5), L((28, 15), (31, 15)), L((28, 21), (31, 21))],
    # Spindle motor, collet, cutter
    "Spindle": [R(13, 3, 35, 19, 3), F((18, 19), (30, 19), (27, 25), (21, 25)), L((24, 25), (24, 45)),
                L((20, 31), (28, 35)), L((20, 38), (28, 42))],
    # End mill
    "Cnc": [R(18, 3, 30, 19, 2), L((24, 19), (18, 25), (30, 31), (18, 37), (24, 44))],
    # Laser head, beam and spark
    "Laser": [R(13, 3, 35, 17, 3), F((18, 17), (30, 17), (27, 23), (21, 23)), L((24, 23), (24, 33)),
              L((17, 40), (31, 40)), L((24, 33), (24, 46)), L((19, 35), (29, 45)), L((29, 35), (19, 45))],
    # Three-blade fan
    "Fan": [C(24, 24, 22), F(*BLADE), F(*rot(BLADE, 90)), F(*rot(BLADE, 180)), F(*rot(BLADE, 270)), D(24, 24, 4)],
    # Output: lightning bolt
    "Output": [F((29, 3), (12, 28), (27, 28)), F((21, 20), (37, 20), (19, 45))],
    "Plus": [L((24, 8), (24, 40)), L((8, 24), (40, 24))],
    "ArrowUp": [L((9, 31), (24, 16), (39, 31))],
    "ArrowDown": [L((9, 17), (24, 32), (39, 17))],
    "ArrowLeft": [L((31, 9), (16, 24), (31, 39))],
    "ArrowRight": [L((17, 9), (32, 24), (17, 39))],
    "Stop": [B(9, 9, 39, 39, 7)],
    "Pause": [B(11, 8, 20, 40, 3), B(28, 8, 37, 40, 3)],
    "Play": [F((13, 6), (13, 42), (41, 24))],
    "Close": [L((10, 10), (38, 38)), L((38, 10), (10, 38))],
    "Backspace": [P((3, 24), (15, 9), (45, 9), (45, 39), (15, 39)), L((24, 18), (36, 30)), L((36, 18), (24, 30))],
    "Enter": [L((40, 8), (40, 29), (9, 29)), L((18, 20), (9, 29), (18, 38))],
    "Shift": [P((24, 5), (43, 24), (32, 24), (32, 42), (16, 42), (16, 24), (5, 24))],
    "Keyboard": [R(3, 10, 45, 38, 5)] + [B(x - 2, y - 2, x + 2, y + 2, 0) for y in (18, 25) for x in (11, 18, 25, 32, 38)]
                + [L((15, 31), (33, 31))],
    "KeyboardHide": [R(4, 3, 44, 29, 5)] + [B(x - 2, y - 2, x + 2, y + 2, 0) for y in (10, 16) for x in (11, 18, 25, 32, 38)]
                    + [L((16, 22), (32, 22)), L((16, 36), (24, 44), (32, 36))],
    # Build plate with three parts, one crossed out
    "Objects": [R(3, 7, 45, 41, 6), B(10, 15, 22, 33, 2), B(27, 13, 38, 21, 2), R(27, 26, 38, 35, 1), L((27, 26), (38, 35))],
    # Quick page: four tiles, one filled
    "Quick": [R(5, 5, 21, 21, 4), R(27, 5, 43, 21, 4), R(5, 27, 21, 43, 4), B(27, 27, 43, 43, 4)],
    # Motors off: stepper motor face with a slash
    "MotorOff": [R(7, 7, 41, 41, 6), C(24, 24, 9), D(24, 24, 3), L((5, 43), (43, 5))],
    # Edit: pencil
    "Edit": [P((31, 6), (42, 17), (18, 41), (7, 41), (7, 30)), L((26, 11), (37, 22))],
    # Filament spool with the strand running off it
    "Filament": [C(20, 26, 16), C(20, 26, 5), L((20, 10), (42, 10), (42, 44))],
}

# ---------------------------------------------------------------------------------------------
def encode():
    data, starts = [], []
    for name in ORDER:
        starts.append(len(data))
        for kind, args in ICONS[name]:
            data.append(OP[kind])
            if kind in ("LINE", "LOOP", "FILL"):
                assert 2 <= len(args) <= 32, name
                data.append(len(args))
                for x, y in args:
                    assert 0 <= x <= 48 and 0 <= y <= 48, (name, x, y)
                    data += [x, y]
            else:
                for v in args:
                    assert 0 <= v <= 48, (name, args)
                data += list(args)
        data.append(OP["END"])
    return data, starts

def cpp():
    data, starts = encode()
    lines = ["// BEGIN generated icon data (Tools/IconSet/icons.py cpp)",
             f"const uint8_t iconProgram[{len(data)}] =", "{"]
    for name, s in zip(ORDER, starts):
        e = starts[ORDER.index(name) + 1] if ORDER.index(name) + 1 < len(starts) else len(data)
        body = ", ".join(str(v) for v in data[s:e])
        lines.append(f"\t/* {name:12s} */ {body},")
    lines.append("};")
    lines.append(f"const uint16_t iconStart[{len(starts)}] = {{ " + ", ".join(map(str, starts)) + " };")
    lines.append("// END generated icon data")
    return "\n".join(lines)

# --------------------------- pixel-exact mirror of the firmware interpreter ------------------
SIN15 = [0, 259, 500, 707, 866, 966, 1000]

def isin(k):
    k %= 24
    if k <= 6: return SIN15[k]
    if k <= 12: return SIN15[12 - k]
    if k <= 18: return -SIN15[k - 12]
    return -SIN15[24 - k]

def icos(k): return isin(k + 6)

def rdiv(a, b):
    """Round-half-away division, b > 0 (matches RoundDiv in Display.cpp)."""
    return (a + b // 2) // b if a >= 0 else -((-a + b // 2) // b)

def isqrt(n):
    r = 0
    while (r + 1) * (r + 1) <= n: r += 1
    return r

class Canvas:
    def __init__(self, w, h, bg):
        from PIL import Image
        self.img = Image.new("RGB", (w, h), bg)
        self.px = self.img.load()
        self.w, self.h = w, h
        self.col = (255, 255, 255)
    def set(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h: self.px[x, y] = self.col
    def fillRect(self, x1, y1, x2, y2):
        if x1 > x2: x1, x2 = x2, x1
        if y1 > y2: y1, y2 = y2, y1
        for y in range(y1, y2 + 1):
            for x in range(x1, x2 + 1): self.set(x, y)
    def drawLine(self, x1, y1, x2, y2):
        if y1 == y2 or x1 == x2:
            self.fillRect(x1, y1, x2, y2); return
        dx, dy = abs(x2 - x1), abs(y2 - y1)
        sx = 1 if x1 < x2 else -1
        sy = 1 if y1 < y2 else -1
        err = dx - dy
        while True:
            self.set(x1, y1)
            if x1 == x2 and y1 == y2: break
            e2 = 2 * err
            if e2 > -dy: err -= dy; x1 += sx
            if e2 < dx: err += dx; y1 += sy

def draw_icon(cv, name, cx, cy, size):
    data, starts = encode()
    i = starts[ORDER.index(name)]
    t = max(1, min(3, (size + 20) // 22))
    lo = -((t - 1) // 2)
    sc = lambda d: rdiv(d * size, 48)
    X = lambda v: cx + sc(v - 24)
    Y = lambda v: cy + sc(v - 24)

    def seg(x1, y1, x2, y2):
        flat = abs(x2 - x1) >= abs(y2 - y1)
        for k in range(lo, lo + t):
            if flat: cv.drawLine(x1, y1 + k, x2, y2 + k)
            else: cv.drawLine(x1 + k, y1, x2 + k, y2)
    def joint(x, y):
        if t > 1: cv.fillRect(x + lo, y + lo, x + lo + t - 1, y + lo + t - 1)
    def poly(xs, ys, closed):
        n = len(xs)
        for j in range(n - 1): seg(xs[j], ys[j], xs[j + 1], ys[j + 1])
        if closed: seg(xs[-1], ys[-1], xs[0], ys[0])
        for j in range(n): joint(xs[j], ys[j])
    def fill(xs, ys):
        n = len(xs)
        for y in range(min(ys), max(ys) + 1):
            xl, xr = 10 ** 6, -10 ** 6
            for j in range(n):
                k = (j + 1) % n
                y1, y2, x1, x2 = ys[j], ys[k], xs[j], xs[k]
                if min(y1, y2) <= y <= max(y1, y2):
                    if y1 == y2:
                        xl = min(xl, x1, x2); xr = max(xr, x1, x2)
                    else:
                        if y2 < y1: y1, y2, x1, x2 = y2, y1, x2, x1
                        x = x1 + rdiv((y - y1) * (x2 - x1), y2 - y1)
                        xl = min(xl, x); xr = max(xr, x)
            if xl <= xr: cv.fillRect(xl, y, xr, y)
    def disc(x, y, r):
        for dy in range(-r, r + 1):
            w = isqrt(r * r + r - dy * dy)
            cv.fillRect(x - w, y + dy, x + w, y + dy)
    def arcpts(x, y, r, k0, k1, xs, ys):
        for k in range(k0, k1 + 1):
            xs.append(x + rdiv(r * icos(k), 1000)); ys.append(y + rdiv(r * isin(k), 1000))
    def rad(r): return max(1, rdiv(r * size, 48))

    while data[i] != 0:
        op = data[i]; i += 1
        if op in (1, 2, 3):
            n = data[i]; i += 1
            xs = [X(data[i + 2 * j]) for j in range(n)]
            ys = [Y(data[i + 2 * j + 1]) for j in range(n)]
            i += 2 * n
            if op == 3: fill(xs, ys)
            else: poly(xs, ys, op == 2)
        elif op == 4:
            x, y, r = X(data[i]), Y(data[i + 1]), rad(data[i + 2]); i += 3
            xs, ys = [], []
            arcpts(x, y, r, 0, 23, xs, ys)
            poly(xs, ys, True)
        elif op == 5:
            x, y, r = X(data[i]), Y(data[i + 1]), rad(data[i + 2]); i += 3
            disc(x, y, r)
        elif op in (6, 7):
            x1, y1, x2, y2 = X(data[i]), Y(data[i + 1]), X(data[i + 2]), Y(data[i + 3])
            r = rdiv(data[i + 4] * size, 48); i += 5
            r = min(r, (x2 - x1) // 2, (y2 - y1) // 2)
            if op == 7:
                if r < 1: cv.fillRect(x1, y1, x2, y2)
                else:
                    cv.fillRect(x1 + r, y1, x2 - r, y2); cv.fillRect(x1, y1 + r, x2, y2 - r)
                    for ax, ay in ((x1 + r, y1 + r), (x2 - r, y1 + r), (x1 + r, y2 - r), (x2 - r, y2 - r)): disc(ax, ay, r)
            else:
                if r < 2: poly([x1, x2, x2, x1], [y1, y1, y2, y2], True)
                else:
                    xs, ys = [], []
                    arcpts(x2 - r, y1 + r, r, 18, 24, xs, ys)
                    arcpts(x2 - r, y2 - r, r, 0, 6, xs, ys)
                    arcpts(x1 + r, y2 - r, r, 6, 12, xs, ys)
                    arcpts(x1 + r, y1 + r, r, 12, 18, xs, ys)
                    poly(xs, ys, True)
        elif op == 8:
            x, y, r = X(data[i]), Y(data[i + 1]), rad(data[i + 2]); k0, k1 = data[i + 3], data[i + 4]; i += 5
            xs, ys = [], []
            arcpts(x, y, r, k0, k1, xs, ys)
            poly(xs, ys, False)
        else:
            raise ValueError(op)

def sheet(path):
    from PIL import Image, ImageDraw
    sizes = [16, 24, 28, 34, 58]
    cols = 7
    rows = (len(ORDER) + cols - 1) // cols
    bg, card, fg = (11, 15, 20), (24, 30, 38), (232, 238, 245)
    # one block per icon: the sizes side by side
    block_w = sum(s + 14 for s in sizes) + 10
    block_h = 58 + 34
    W = cols * block_w
    H = rows * block_h + 10
    cv = Canvas(W, H, bg)
    d = ImageDraw.Draw(cv.img)
    for n, name in enumerate(ORDER):
        bx, by = (n % cols) * block_w, (n // cols) * block_h + 6
        d.rounded_rectangle((bx + 4, by, bx + block_w - 6, by + block_h - 8), 8, fill=card)
        x = bx + 10
        for s in sizes:
            cv.col = fg
            draw_icon(cv, name, x + s // 2, by + 6 + 58 // 2, s)
            x += s + 14
        d.text((bx + 12, by + block_h - 24), name, fill=(150, 160, 175))
    big = cv.img.resize((W * 2, H * 2), Image.NEAREST)
    big.save(path)
    return path

if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "cpp":
        print(cpp())
    elif len(sys.argv) >= 3 and sys.argv[1] == "sheet":
        print(sheet(sys.argv[2]))
    else:
        print(__doc__)
        sys.exit(2)
