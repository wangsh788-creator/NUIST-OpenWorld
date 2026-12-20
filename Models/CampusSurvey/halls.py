"""The east residence roofs have hips. The west blocks have short stair towers."""

from mesh import Wall, rect
from central import PLASTER, FLASH, SLATE, MILK, STONE, DARK

SHUOYUAN = {"860503919", "860503920", "860503921"}


def collector(m, x, y, z, w, *, tank=True):
    # South-facing, sloped evacuated-tube bank with transverse stainless tank.
    a, b = x - w / 2, x + w / 2
    dy, rise = 1.63, 1.23
    m.face(0xAFBBBA, (a, y, z), (b, y, z), (b, y + dy, z + rise), (a, y + dy, z + rise))
    m.face(
        0x394754,
        (a, y + dy, z + rise - 0.062),
        (b, y + dy, z + rise - 0.062),
        (b, y, z - 0.062),
        (a, y, z - 0.062),
    )
    for i in range(3):
        p = a + 0.074 + i * (w - 0.096) / 3
        q = p + (w - 0.096) / 3 - 0.052
        m.face(
            0x345B78 if i != 1 else 0x2D5471,
            (p, y + 0.076, z + 0.085),
            (q, y + 0.076, z + 0.085),
            (q, y + dy - 0.091, z + rise - 0.041),
            (p, y + dy - 0.091, z + rise - 0.041),
        )
    # The cross-braces and feet are thin profiles, not full boxes for each tube.
    for x0 in (a + 0.139, b - 0.139):
        m.face(
            0x6C757D,
            (x0, y + dy, z - 0.543),
            (x0 + 0.081, y + dy, z - 0.543),
            (x0 + 0.081, y + dy, z + rise),
            (x0, y + dy, z + rise),
        )
        m.face(
            0x6C757D,
            (x0, y + dy + 0.043, z + rise),
            (x0 + 0.081, y + dy + 0.043, z + rise),
            (x0 + 0.081, y + dy + 0.043, z - 0.543),
            (x0, y + dy + 0.043, z - 0.543),
        )
    if tank:
        m.tube_x(a + 0.051, b - 0.051, y + dy, z + rise + 0.08, 0.236, 0xE3E8E6, 8)


def east(m):
    x, y, z = m.rx + 0.34, m.ry + 0.49, m.h + 0.706
    ridge, t = x - y * 0.87, z + 2.855
    m.part = "四坡檐与脊瓦"
    base = (0x785351, 0x81716B, 0x704D4D)[int(m.code) - 860503919]
    p = rect(-x, -y, x, y)
    m.prism(p, z - 0.09, z, 0x51494A, 0x666568, True)
    a, b, c, d = [(*q, z) for q in p]
    e, f = (-ridge, 0, t), (ridge, 0, t)
    m.face(base, a, b, f, e)
    m.face(base, c, d, e, f)
    m.face(0x634F4C, d, a, e)
    m.face(0x68524B, b, c, f)
    m.box(-ridge - 0.07, -0.13, t - 0.081, ridge + 0.07, 0.13, t + 0.098, 0x584440, 0x87665E)
    for side in (-1, 1):
        for end in (-1, 1):
            # Hip cover tiles, raised slightly above the two roof planes.
            m.face(
                0x56423D,
                (end * x - 0.11, side * y, z + 0.072),
                (end * x + 0.11, side * y, z + 0.072),
                (end * ridge + 0.11, 0, t + 0.084),
                (end * ridge - 0.11, 0, t + 0.084),
            )
    for j in range(5):
        u = j / 5
        m.solid(
            rect(-x + u * (x - ridge), -y * (1 - u), x - u * (x - ridge), y * (1 - u)),
            m.h if j == 0 else z + u * (t - z),
            z + (u + 0.2) * (t - z),
        )
    if m.code != "860503921":
        m.part = "双排太阳能热水器"
        count = 15 if m.code == "860503919" else 14
        for k in range(count):
            if m.code == "860503920" and k in (9, 10):
                continue
            px = 2.797 * (k - (count - 1) * 0.5)
            for dy in (-3.83, -1.77):
                collector(m, px, dy, t + 0.112 + dy * (t - z) / y, 2.676)
        m.solid(rect(-ridge + 0.67, -3.89, ridge - 0.67, -0.02), t - 0.833, t + 1.03)
    m.part = "山墙外挑平台"
    for side in (-1, 1):
        wall = Wall(m, (side * (x - 0.34), -side * 3.0), (side * (x - 0.34), side * 3.0))
        for k in range(1, 7):
            z0 = k * (m.h + 0.12) / 7 - 0.12
            wall.band(1.01, 4.99, z0 - 0.17, z0 + 0.034, 0x9BA8AD, 1.141, PLASTER, base=-0.07)
            wall.band(1.01, 4.99, z0 + 0.04, z0 + 0.565, 0xCFD6D3, 1.14, MILK, base=1.014)
            wall.band(1.01, 4.99, z0 + 0.94, z0 + 1.03, SLATE, 1.126, FLASH, base=1.037)
            for v in (1.01, 4.906):
                wall.band(v, v + 0.084, z0 + 0.03, z0 + 1.045, 0xAFB8B7, 1.141, PLASTER)
            for j in range(7):
                u = 1.542 + j * 0.484
                wall.plane(u, u + 0.034, z0 + 0.555, z0 + 0.966, 0x687682, 1.11)
            ring = [wall.p(u, 0, v)[:2] for u, v in ((1, 1.14), (5, 1.14), (5, -0.05), (1, -0.05))]
            m.solid(ring, z0 - 0.17, z0 + 1.048)


def west(m):
    m.part = "坡屋面与封檐"
    x, y, z = m.rx + 0.196, m.ry + 0.248, m.h + 0.713
    t = z + min(2.24, y * 0.208)
    roof = (0x944E48, 0x985752, 0x8F5352, 0x88504F, 0x904C48)[int(m.code) % 5]
    ridge = 0xBDB9AE if m.rx > 37 else 0x7B4644
    m.prism(rect(-x, -y, x, y), z - 0.086, z, 0xCACAC1, 0x8E8A7D, True)
    m.face(roof, (-x, -y, z), (x, -y, z), (x, 0, t), (-x, 0, t))
    m.face(roof, (-x, 0, t), (x, 0, t), (x, y, z), (-x, y, z))
    m.face(PLASTER, (-x, -y, z), (-x, 0, t), (-x, y, z))
    m.face(PLASTER, (x, y, z), (x, 0, t), (x, -y, z))
    m.box(-x - 0.027, -0.143, t - 0.062, x + 0.027, 0.143, t + 0.098, ridge)
    for sign in (-1, 1):
        yc = sign * y
        m.box(-x, yc - 0.121, z - 0.243, x, yc + 0.121, z + 0.051, FLASH, MILK, True)
    for j in range(4):
        v = y * (1 - j / 4)
        m.solid(rect(-x, -v, x, v), m.h if not j else z + j * (t - z) / 4, z + (j + 1) * (t - z) / 4)
    m.part = "端部楼梯间与白色顶框"
    for sign in (-1, 1):
        width = 5.566 if sign < 0 else 3.742
        lo, hi = sorted((sign * (x + 0.053), sign * (x - width)))
        sy = -y + 0.183 if sign < 0 else y - 5.38
        ey = sy + 5.172
        p = rect(lo, sy, hi, ey)
        top = t + 1.538 if sign < 0 else t + 0.624
        m.prism(p, m.h, top, 0xEEEEEA, 0x646566)
        m.solid(p, m.h, top + 1.473)
        for a, b in zip(p, p[1:] + p[:1]):
            m.trim(a, b, 0.19, top, top + 0.296, PLASTER, MILK)
            m.trim(a, b, 0.179, top + 1.287, top + 1.469, 0xEDE9E0, MILK)
            u, v = a
            m.box(u - 0.097, v - 0.097, top + 0.294, u + 0.097, v + 0.097, top + 1.287, PLASTER)
        m.box(lo + 0.72, sy + 0.972, top, hi - 0.529, ey - 1.3, top + 0.489, STONE, FLASH)
        end = Wall(
            m,
            (sign * (x + 0.053), sy if sign > 0 else ey),
            (sign * (x + 0.053), ey if sign > 0 else sy),
        )
        for k in range(2):
            end.plane(2.025, 3.02, m.h + 1.137 + k * 0.937, m.h + 1.452 + k * 0.937, SLATE, 0.021)
        # Raised stairwell windows mask the generic small gable openings only at this end.
        q = Wall(m, (sign * m.rx, sy if sign > 0 else ey), (sign * m.rx, ey if sign > 0 else sy))
        q.band(0.021, 5.132, 1.026, m.h + 0.044, 0xECEDE9, 0.259, PLASTER, base=-0.092)
        for k in range(6):
            base = 1.98 + 3.167 * k
            q.plane(1.935, 3.279, base, base + 0.659, DARK, 0.269)
            q.plane(1.985, 3.231, base + 0.055, base + 0.606, 0x66828D, 0.281)
            q.plane(2.582, 2.638, base + 0.045, base + 0.611, FLASH, 0.3)
    m.part = "背面检修连廊"
    m.box(-x + 0.061, y - 0.97, t + 0.11, x - 0.06, y - 0.806, t + 0.31, 0xE3E4E1, PLASTER)
    n = round(x / 3.096)
    for k in range(n + 1):
        px = (x - 0.21) * (2 * k / n - 1)
        m.box(px - 0.11, y - 1.021, z, px + 0.11, y - 0.766, t + 0.382, MILK)
    if m.name in ("文园18幢", "文园19栋"):
        m.part = "屋脊集热器"
        n = int((2 * x - 12) / 2.8)
        for k in range(n):
            collector(m, 2.72 * (k - (n - 1) * 0.5), -1.636, t - 0.124, 2.542)
        m.solid(rect(-n * 1.36, -1.65, n * 1.36, 0.186), t - 0.237, t + 1.424)
