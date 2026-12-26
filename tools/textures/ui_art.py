#!/usr/bin/env python3
"""Bakes the UI art (assets/ui/*.png). Run materials.py first: metals and stones are sampled from assets/textures.
Icons are small relief sculptures: polygon mask -> distance field -> height profile -> lit with a matcap-like studio light."""
import sys
from texlib import *
from PIL import ImageDraw, ImageFilter
from scipy.ndimage import distance_transform_edt as edt

UI = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'assets', 'ui')
W = 1024
Y, X = np.mgrid[0:W, 0:W].astype(np.float32) / W
LIGHT = np.array([-.48, .62, .62]); LIGHT = LIGHT / np.linalg.norm(LIGHT)


def tex(name, zoom=1.0):
    im = Image.open(f'{OUT}/{name}_albedo.jpg')
    if zoom != 1:
        s = int(W * zoom); im = im.resize((s, s), 3)
        t = Image.new('RGB', (W, W)); [t.paste(im, (x, y)) for x in range(0, W, s) for y in range(0, W, s)]; im = t
    return np.asarray(im, np.float32) / 255


class Shape:
    """accumulates polygons / ellipses in 0..1 canvas space; optional rotation about the centre"""

    def __init__(s, rot=0, size=(W, W)):
        s.im = Image.new('L', (size[0] * 2, size[1] * 2)); s.d = ImageDraw.Draw(s.im); s.size = size
        a = np.radians(rot); s.c, s.s = np.cos(a), np.sin(a)

    def tr(s, p):
        p = np.asarray(p, float) - .5
        q = np.stack([p[..., 0] * s.c - p[..., 1] * s.s, p[..., 0] * s.s + p[..., 1] * s.c], -1) + .5
        return [tuple(v * W * 2) for v in q]

    def poly(s, pts, fill=255):
        s.d.polygon(s.tr(pts), fill=fill); return s

    def ell(s, x, y, rx, ry=None, fill=255):
        ry = ry or rx; t = np.linspace(0, 2 * np.pi, 160)
        return s.poly(np.stack([x + rx * np.cos(t), y + ry * np.sin(t)], -1), fill)

    def box(s, x0, y0, x1, y1, fill=255):
        return s.poly([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], fill)

    def curve(s, pts, fill=255, n=16):
        """closed Catmull-Rom outline"""
        p = np.asarray(pts, float); o = []
        for i in range(len(p)):
            a, b, c, d = p[i - 1], p[i], p[(i + 1) % len(p)], p[(i + 2) % len(p)]
            for t in np.linspace(0, 1, n, False):
                o.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
        return s.poly(o, fill)

    def line(s, a, b, w, fill=255):
        a, b = np.array(a), np.array(b); d = (b - a) / np.linalg.norm(b - a); n = np.array([-d[1], d[0]]) * w / 2
        return s.poly([a + n, b + n, b - n, a - n], fill)

    @property
    def mask(s):
        return np.asarray(s.im.resize(s.size, Image.LANCZOS), np.float32) / 255


def dist(m):
    return edt(m > .5).astype(np.float32) / W


def dome(m, w, p=2.0):
    """rounded profile of width w (canvas units): 0 at the edge .. w"""
    t = np.clip(dist(m) / w, 0, 1)
    return (1 - (1 - t) ** p) ** (1 / p) * w


def g(a, s):
    return gaussian_filter(a, s * W / 1024, mode='nearest')


def env(n):
    """studio reflection for metals: dark horizon, bright sky, key light"""
    r = 2 * n[..., 2:] * n - np.array([0, 0, 1], np.float32)
    y = r[..., 1]; x = r[..., 0]
    e = .16 + .55 * sstep(-.05, .75, y) + .25 * sstep(-.35, -.9, y) - .10 * np.exp(-((y - .02) / .10) ** 2)
    e = e + .75 * np.exp(-((x + .55) ** 2 + (y - .55) ** 2) / .06) + .22 * np.exp(-((x - .75) ** 2 + (y - .1) ** 2) / .05)
    return e


def lit(h, alb, metal, rough=.4, tint=(1, 1, 1), amb=.36, k=1.0):
    """h in canvas units"""
    gy, gx = np.gradient(h * W * k)
    l = 1 / np.sqrt(gx * gx + gy * gy + 1)
    n = np.stack([-gx * l, gy * l, l], -1)
    d = np.clip(n @ LIGHT.astype(np.float32), 0, 1)
    H = LIGHT + [0, 0, 1]; H = H / np.linalg.norm(H)
    s = np.clip(n @ H.astype(np.float32), 0, 1) ** (2 / rough ** 2) * (.12 / rough)
    a = alb ** 2.2 * np.array(tint)
    dif = a * (amb * (.6 + .4 * n[..., 1:2]) + 1.15 * d[..., None]) + s[..., None] * .5
    met = a * (env(n) * 1.55)[..., None] + a * s[..., None] * 1.5
    c = dif * (1 - metal) + met * metal
    oc = np.exp(-4.0 * np.maximum(g(h, 14) - h, 0) * W / 14)
    return np.clip(c * oc[..., None], 0, None) ** (1 / 2.2)


class Canvas:
    def __init__(s, size=(W, W)):
        s.rgb = np.zeros((size[1], size[0], 3), np.float32); s.a = np.zeros((size[1], size[0]), np.float32)

    def over(s, rgb_, a):
        a = np.clip(a, 0, 1); o = a + s.a * (1 - a)
        s.rgb = np.where(o[..., None] > 1e-5, (rgb_ * a[..., None] + s.rgb * (s.a * (1 - a))[..., None]) / np.maximum(o, 1e-5)[..., None], s.rgb)
        s.a = o
        return s

    def layer(s, mask, h, alb, metal, rough=.4, shadow=.6, **kw):
        if shadow:
            sh = g(np.roll(mask, (10, 6), (0, 1)), 9)
            s.rgb = s.rgb * (1 - shadow * (sh * (1 - mask) * (s.a > .01))[..., None])
        return s.over(lit(h, alb, metal, rough, **kw), mask)

    def drop(s, off=12, sig=12, op=.6):
        sh = g(np.roll(s.a, (off, off // 2), (0, 1)), sig) * op
        c = Canvas((s.a.shape[1], s.a.shape[0])); c.a = sh
        return c.over(s.rgb, s.a)

    def save(s, name, size):
        os.makedirs(UI, exist_ok=True)
        pm = np.concatenate([s.rgb * s.a[..., None], s.a[..., None]], -1)
        im = [np.asarray(Image.fromarray(pm[..., i].astype(np.float32), 'F').resize(size, Image.LANCZOS)) for i in range(4)]
        a = np.clip(im[3], 0, 1)
        o = np.stack([np.clip(c / np.maximum(a, 1e-3), 0, 1) for c in im[:3]] + [a], -1)
        o[..., :3] = np.where(a[..., None] > 0, o[..., :3], 0)
        Image.fromarray((o * 255 + .5).astype(np.uint8)).save(f'{UI}/{name}.png', optimize=True)
        print(name, size, os.path.getsize(f'{UI}/{name}.png') // 1024, 'KB')


def pawn_outline(cx, top, h):
    """right half profile of a pawn, mirrored"""
    prof = [(.0, 0), (.085, .012), (.15, .06), (.178, .13), (.165, .20), (.125, .262), (.20, .285), (.215, .32), (.20, .35), (.115, .37), (.12, .46),
            (.14, .57), (.18, .68), (.24, .765), (.265, .80), (.26, .84), (.31, .87), (.335, .92), (.335, 1.0)]
    r = [(cx + x * h, top + y * h) for x, y in prof]
    return r + [(2 * cx - x, y) for x, y in r[::-1]]


# ------------------------------------------------------------------ icons
def sword(name, blade_tex, tint, broken=False, stone=False, gold_guard=False):
    rot = 45
    c = Canvas()
    top = .50 if broken else .015
    bw = .062 if stone else .048
    B = Shape(rot)
    if broken:
        B.poly([(.5 - bw, .72), (.5 - bw, .455), (.5 - bw * .55, .40), (.5 - .1 * bw, .425), (.5 + .3 * bw, .345), (.5 + .62 * bw, .40), (.5 + bw, .372), (.5 + bw, .72)])
    else:
        B.poly([(.5 - bw, .72), (.5 - bw * .86, .16), (.5, top), (.5 + bw * .86, .16), (.5 + bw, .72)])
    m = B.mask
    ridge_ = np.clip(dist(m) / (bw * .95), 0, 1)
    h = ridge_ * .030
    if not stone:                                            # fuller
        F = Shape(rot).box(.5 - .011, .24, .5 + .011, .72).mask
        h = h - .010 * g(F, 3) * m
    n = fbm(5, 3, 200, 1.7)
    if stone:
        nick = np.maximum(fbm(8, 10, 120, 1.6) - 1.1, 0)
        h = h + n * .0022 - nick * .004
        m = m * (1 - sstep(.5, .9, nick * 2.2 * sstep(.018, 0, dist(m))))
        cr = cracks(33, 26, 5, .55, 14) if broken else cracks(34, 14, 4, .3, 14)
        h = h - cr * .005
    a = tex(blade_tex, 1.0)
    c.layer(m, h, a, 0. if stone else 1., .7 if stone else .28, shadow=0, tint=tint)
    gu = Shape(rot).curve([(.5 - .165, .715), (.5 - .15, .690), (.5 - .06, .705), (.5, .698), (.5 + .06, .705), (.5 + .15, .690), (.5 + .165, .715), (.5 + .15, .752), (.5, .748), (.5 - .15, .752)]).mask
    gr = Shape(rot).box(.5 - .022, .74, .5 + .022, .905).mask
    u = ((X - .5) * -np.sin(np.radians(rot)) + (Y - .5) * np.cos(np.radians(rot)))
    wrap = np.abs(((u * 34 + (X - Y) * 9) % 1) - .5)
    c.layer(gr, dome(gr, .022) + .006 * wrap, np.ones((W, W, 3), np.float32) * rgb(74, 48, 32), 0, .5)
    gt = 'stone_rough' if stone else ('gold' if gold_guard else 'iron')
    gh = dome(gu, .024) + (n * .0012 if stone else 0)
    c.layer(gu, gh, tex(gt, .5), 0. if stone else 1., .6 if stone else .3)
    p = Shape(rot).ell(.5, .925, .040).mask
    c.layer(p, dome(p, .04) + (n * .001 if stone else 0), tex(gt, .5), 0. if stone else 1., .6 if stone else .3)
    if gold_guard:
        j = Shape(rot).ell(.5, .725, .022).mask
        c.layer(j, dome(j, .022), np.ones((W, W, 3)) * rgb(40, 90, 190), 0, .18)
    if broken:                                               # splinters flying off the break
        s = Shape(rot).poly([(.47, .30), (.50, .255), (.535, .29), (.515, .325)]).poly([(.545, .21), (.565, .185), (.58, .22), (.56, .24)]).poly([(.46, .20), (.475, .175), (.485, .205)]).mask
        c.layer(s, dome(s, .03) + n * .0015, a, 0, .7, shadow=0)
    c.drop().save(name, (256, 256))


def potion():
    c = Canvas()
    body = Shape().ell(.5, .62, .30, .295).box(.415, .20, .585, .42).mask
    body = sstep(.35, .65, g(body, 16))
    h = dome(body, .28)
    c.over(np.ones((W, W, 3), np.float32) * rgb(64, 74, 78), body * .55)
    liq = Shape().ell(.5, .63, .262, .25).mask * sstep(.505, .511, Y + .012 * np.sin(X * 22))
    r2 = ((X - .5) ** 2 + (Y - .64) ** 2) ** .5 / .27
    swirl = n01(warp(fbm(3, 3, 60, 2.2), fbm(4, 2, 30, 2) * 40, fbm(5, 2, 30, 2) * 40))
    L = mix(rgb(255, 96, 52), rgb(120, 6, 14), np.clip(r2 * 1.1 - .12 + .35 * (swirl - .5), 0, 1))
    c.over(L, liq * .97)
    top = Shape().ell(.5, .515, .222, .030).mask
    c.over(np.ones((W, W, 3), np.float32) * rgb(232, 74, 52), top * .85)
    bub = Shape()
    for x, y, q in ((.42, .66, .014), (.47, .74, .020), (.58, .69, .012), (.55, .58, .010), (.40, .57, .009), (.61, .78, .014)):
        bub.ell(x, y, q)
    c.over(np.ones((W, W, 3), np.float32) * rgb(255, 178, 130), g(bub.mask, 2) * .55)
    e = np.clip(1 - dist(body) / .035, 0, 1) * body                # glass rim
    c.over(np.ones((W, W, 3), np.float32) * rgb(196, 220, 224), e ** 2 * .75)
    hl = g(Shape().poly([(.29, .52), (.345, .435), (.375, .45), (.325, .55), (.305, .64), (.275, .63)]).mask, 7)
    c.over(np.ones((W, W, 3), np.float32), hl * .85)
    c.over(np.ones((W, W, 3), np.float32), g(Shape().ell(.66, .77, .035, .05).mask, 14) * .35)
    c.over(np.ones((W, W, 3), np.float32), g(Shape().box(.435, .24, .455, .40).mask, 5) * .6)
    lip = Shape().box(.388, .185, .612, .235).mask; lip = sstep(.3, .7, g(lip, 7))
    c.layer(lip, dome(lip, .025), np.ones((W, W, 3)) * rgb(150, 172, 176), .35, .2)
    ck = Shape().poly([(.425, .075), (.575, .075), (.560, .192), (.440, .192)]).mask; ck = sstep(.3, .7, g(ck, 5))
    c.layer(ck, dome(ck, .05) + fbm(9, 12, 200, 1) * .0018, mix(rgb(176, 130, 84), rgb(122, 82, 48), n01(fbm(10, 10, 200, 1))), 0, .8)
    tw = Shape().box(.405, .262, .595, .300).mask; tw = sstep(.3, .7, g(tw, 6))
    c.layer(tw, dome(tw, .019), tex('gold', .5), 1, .3)
    c.drop().save('potion', (256, 256))


def coin():
    c = Canvas(); a = tex('gold', .75)
    m = Shape().ell(.5, .5, .455).mask
    d = np.hypot(X - .5, Y - .5)
    rim = sstep(.395, .410, d) * sstep(.452, .440, d)
    ang = np.arctan2(Y - .5, X - .5)
    beads = np.clip(1 - (np.hypot((ang * 48 / (2 * np.pi) % 1 - .5) * 2 * np.pi * .36 / 48, d - .36) / .0125) ** 2, 0, 1) ** .5
    p = Shape().curve(pawn_outline(.5, .20, .56), n=6).mask
    ph = dome(p, .10, 2.2) * .55 + .006 * sstep(.0, .008, dist(p))
    wear = fbm(20, 3, 160, 1.6)
    h = g(rim, 4) * .017 + beads * .010 + ph + wear * .0009 - g(cracks(21, 12, 3, .2, 12), 1) * .004
    h = h - .02 * sstep(.44, .456, d)
    c.layer(m, h, a, 1., .3, shadow=0)
    # squares of a chess board behind the pawn, engraved
    c.rgb = c.rgb * (1 - .20 * ((((X * 9).astype(int) + (Y * 9).astype(int)) % 2) * (d < .335) * (1 - p))[..., None])
    c.rgb = np.clip(c.rgb * 1.30 + .02, 0, 1)
    c.drop(10, 10).save('chesscoin', (256, 256))


def knife():
    c = Canvas(); rot = 45
    b = Shape(rot).curve([(.478, .64), (.474, .40), (.476, .20), (.485, .10), (.512, .045), (.545, .13), (.560, .26), (.558, .42), (.545, .56), (.54, .64)], n=10).mask
    h = np.clip(dist(b) / .038, 0, 1) * .026
    c.layer(b, h, tex('steel'), 1, .25, shadow=0, tint=(.92, .96, 1))
    gu = Shape(rot).curve([(.43, .635), (.50, .628), (.59, .635), (.60, .66), (.50, .668), (.42, .66)]).mask
    hd = Shape(rot).curve([(.472, .66), (.548, .66), (.555, .74), (.545, .82), (.56, .90), (.535, .935), (.485, .93), (.468, .88), (.478, .80), (.466, .73)]).mask
    c.layer(hd, dome(hd, .042) + fbm(30, 6, 200, 1.4, 1, 1) * .0012, tex('wood', .5) * .75, 0, .45)
    rv = Shape(rot).ell(.51, .73, .011).ell(.513, .80, .011).ell(.512, .87, .011).mask
    c.layer(rv, dome(rv, .011), tex('gold', .5), 1, .3)
    c.layer(gu, dome(gu, .017), tex('gold', .5), 1, .3)
    c.drop().save('knife', (256, 256))


def armor():
    """breast plate for a pawn: collar, two shell halves with a medial ridge, gold trim"""
    c = Canvas()
    half = [(.5, .20), (.60, .155), (.70, .115), (.80, .15), (.875, .24), (.835, .33), (.80, .42), (.80, .52), (.775, .64), (.745, .74), (.70, .84), (.60, .90), (.5, .925)]
    o = half + [(1 - x, y) for x, y in half[::-1]][1:-1]
    m = Shape().curve(o, n=10).mask
    ne = Shape().ell(.5, .115, .155, .14).mask
    m = m * (1 - ne)
    h = dome(m, .23, 2) * .75 + .035 * np.exp(-np.abs(X - .5) / .05) * m
    pec = sstep(.56, .50, Y - .10 * np.cos((X - .5) * 9)) * m
    h = h + .010 * g(pec, 10)
    for y in (.63, .72, .80):
        q = Y - y + .20 * (X - .5) ** 2
        h = h + .006 * sstep(-.006, .006, q)
    h = h + fbm(40, 4, 120, 1.6) * .0006
    c.layer(m, h, tex('steel', 1), 1, .25, shadow=0, tint=(.86, .9, .98))
    tr = m * sstep(.034, .029, dist(m))
    c.layer(tr, dome(tr, .016), tex('gold', .5), 1, .3)
    e = Shape().curve(pawn_outline(.5, .33, .22), n=6).mask
    c.layer(e, dome(e, .03) * .7, tex('gold', .5), 1, .3)
    c.drop().save('armor', (256, 256))


def quest():
    c = Canvas()
    p = Shape().poly([(.22, .15), (.78, .13), (.77, .30), (.79, .5), (.775, .70), (.78, .86), (.23, .88), (.215, .70), (.225, .5), (.21, .3)]).mask
    tear = fbm(50, 8, 200, 1.5) * .008
    p = p * sstep(.004, .010, dist(p) + tear * (dist(p) < .03))
    stain = n01(fbm(51, 2, 200, 1.7))
    A = mix(rgb(222, 198, 150), rgb(176, 142, 92), stain ** 1.5)
    A = mix(A, rgb(112, 76, 42), .7 * np.exp(-dist(p) / .022))
    r = np.random.default_rng(52)
    ink = Shape()
    for i, y in enumerate((.30, .355, .41, .465, .52, .575)):
        x = .29
        while x < (.71 if i < 5 else .5):
            w = r.uniform(.03, .10); ink.line((x, y + r.uniform(-.003, .003)), (min(x + w, .715), y), .012); x += w + .018
    A = mix(A, rgb(58, 36, 24), .8 * g(ink.mask, 1.6) * n01(fbm(53, 20, 200, 1) + 1.5))
    c.layer(p, dome(p, .015) * .4 + fbm(54, 2, 60, 2) * .003, A, 0, .9, shadow=0)
    for y in (.145, .865):
        ro = Shape().curve([(.17, y - .045), (.5, y - .05), (.83, y - .045), (.845, y), (.83, y + .045), (.5, y + .05), (.17, y + .045), (.155, y)], n=8).mask
        c.layer(ro, dome(ro, .05), mix(rgb(208, 180, 130), rgb(160, 124, 78), stain), 0, .8)
    t = np.linspace(0, 2 * np.pi, 15, False)
    s = Shape().curve([(.63 + (.105 + .012 * r.uniform(-1, 1)) * np.cos(a), .69 + (.105 + .012 * r.uniform(-1, 1)) * np.sin(a)) for a in t]).mask
    d = np.hypot(X - .63, Y - .69)
    pw = Shape().curve(pawn_outline(.63, .622, .135), n=6).mask
    h = dome(s, .03) - .016 * sstep(.078, .072, d) + g(pw, 3) * .012
    c.layer(s, h, np.ones((W, W, 3)) * rgb(168, 22, 20), 0, .3)
    c.drop().save('quest', (256, 256))


def checkpoint():
    """shrine: stone bowl with a cold blue flame and gold sparks"""
    c = Canvas()
    wx = fbm(60, 2, 24, 2) * .012
    def flame(x0, w, top, bot):
        t = np.clip((bot - Y) / (bot - top), 0, 1.001)
        ww = w * (np.clip(np.sin(np.pi * np.clip(t, 0, 1) ** .55), 0, 1) ** .8 * .9 + .1 * (1 - t))
        cx = x0 + wx * 3.2 * t + .035 * np.sin(t * 7 + x0 * 9) * t
        return np.clip(1 - np.abs(X - cx) / np.maximum(ww, 1e-4), 0, 1) * (t > 0) * (t < 1)
    f = np.maximum.reduce([flame(.5, .16, .05, .68), .9 * flame(.40, .10, .22, .67), .9 * flame(.61, .095, .18, .67), .8 * flame(.33, .05, .40, .66), .8 * flame(.68, .05, .37, .66)])
    f = g(f, 5)
    glow = g(f, 60) * 1.5
    c.over(np.ones((W, W, 3), np.float32) * rgb(60, 140, 255), np.clip(glow, 0, .75) * sstep(.5, .42, np.hypot(X - .5, Y - .48)))
    F = mix(rgb(24, 84, 220), rgb(86, 190, 255), sstep(.05, .5, f)); F = mix(F, rgb(240, 252, 255), sstep(.45, .85, f))
    c.over(F, sstep(.02, .22, f))
    st = tex('stone_rough', .75) * .85
    bowl = Shape().curve([(.215, .665), (.5, .655), (.785, .665), (.765, .725), (.68, .79), (.575, .82), (.5, .825), (.425, .82), (.32, .79), (.235, .725)]).mask
    foot = Shape().curve([(.455, .80), (.545, .80), (.555, .87), (.64, .905), (.665, .945), (.5, .95), (.335, .945), (.36, .905), (.445, .87)]).mask
    n = fbm(61, 4, 200, 1.6) * .0016
    c.layer(foot, dome(foot, .05) + n, st, 0, .7)
    c.layer(bowl, dome(bowl, .07) + n, st, 0, .7)
    b = Shape().box(.245, .695, .755, .715).mask * bowl
    c.layer(b, dome(b, .01), tex('gold', .5), 1, .3)
    c.rgb = np.clip(c.rgb + (np.exp(-((X - .5) ** 2 + (Y - .60) ** 2) / .03) * .22)[..., None] * rgb(90, 170, 255), 0, 1)
    sp = Shape()
    for x, y, q in ((.27, .30, .008), (.72, .22, .009), (.36, .12, .007), (.63, .08, .006), (.78, .42, .007), (.22, .48, .006)):
        sp.ell(x, y, q)
    c.over(np.ones((W, W, 3), np.float32) * rgb(255, 214, 120), np.clip(sp.mask + g(sp.mask, 10) * 2, 0, 1))
    c.drop(6, 8, .4).save('checkpoint', (256, 256))


def rr(x0, y0, x1, y1, r):
    qx = np.abs(X - (x0 + x1) / 2) - (x1 - x0) / 2 + r; qy = np.abs(Y - (y0 + y1) / 2) - (y1 - y0) / 2 + r
    return -(np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r)


def keycap():
    c = Canvas(); n = fbm(70, 3, 300, 1.5)
    d = rr(.05, .05, .95, .95, .17); m = sstep(0, .004, d)
    i = rr(.15, .125, .85, .815, .12)
    h = np.minimum(np.clip(d, 0, .03), .03) * 1.0 + sstep(-.055, 0, i) * .055 - .012 * sstep(0, .35, i) + n * .0010
    c.layer(m, h, tex('castle_stone_dark', .5) * 0 + mix(rgb(70, 66, 62), rgb(48, 46, 46), n01(n)), 0, .55, shadow=0)
    e = m * sstep(.022, .016, d)
    c.layer(e, dome(e, .011), tex('gold', .5) * .8, 1, .35)
    c.drop(12, 10).save('keycap', (128, 128))


def slot():
    """item slot: sunken dark stone with a gold rim; place an icon at ~70% on top"""
    c = Canvas(); n = fbm(75, 3, 300, 1.5)
    d = np.minimum(rr(.03, .03, .97, .97, .06), 1.0)
    for cx in (.03, .97):                                        # scooped corners
        for cy in (.03, .97):
            d = np.minimum(d, np.hypot(X - cx, Y - cy) - .095)
    m = sstep(0, .004, d)
    h = np.clip(d, 0, .02) - .035 * sstep(.05, .085, d) + n * .0009
    c.layer(m, h, mix(rgb(58, 55, 53), rgb(34, 33, 35), n01(n) * .6 + .4 * sstep(.05, .25, d)), 0, .6, shadow=0)
    c.a = c.a * (1 - .22 * sstep(.05, .1, d))
    e = m * sstep(.040, .034, d) * sstep(.008, .013, d)
    c.layer(e, dome(e, .013), tex('gold', .5), 1, .3)
    c.drop(8, 8).save('slot', (256, 256))


# ------------------------------------------------------------------ wide ornaments: drawn on a WxW canvas, cropped
def crop_save(c, name, x0, y0, x1, y1, size):
    a = [int(v * W) for v in (y0, y1, x0, x1)]
    c.rgb = c.rgb[a[0]:a[1], a[2]:a[3]]; c.a = c.a[a[0]:a[1], a[2]:a[3]]
    c.save(name, size)


def ornament(name, simple):
    c = Canvas(); G = tex('gold', .5)
    s = Shape()
    for q in (-1, 1):
        t = np.linspace(0, 1, 60)
        x = .5 + q * (.07 + .42 * t); w = .0042 * (1 - t) ** .7 + .0006
        s.poly(np.concatenate([np.stack([x, .5 - w], -1), np.stack([x, .5 + w], -1)[::-1]]))
        if not simple:                                          # acanthus like scrolls
            for y, sc, x0 in ((-1, 1., .085), (1, 1., .085), (-1, .72, .175), (1, .72, .175), (-1, .5, .245), (1, .5, .245)):
                a = np.linspace(0, 4.6, 70); rad = .036 * sc * np.exp(-a * .30)
                px = .5 + q * (x0 + .036 * sc + rad * np.sin(a) * 1.15 + .010 * sc * a); py = .5 + y * (.004 + .036 * sc - rad * np.cos(a))
                th = .0062 * sc * (1 - a / 5.6)
                for k in range(len(a) - 1):
                    s.ell(px[k], py[k], th[k])
                s.ell(px[-1], py[-1], .0066 * sc)
            s.ell(.5 + q * .305, .5, .0085)
            s.poly([(.5 + q * .33, .5), (.5 + q * .345, .49), (.5 + q * .375, .5), (.5 + q * .345, .51)])
        else:
            s.poly([(.5 + q * .09, .5), (.5 + q * .115, .488), (.5 + q * .15, .5), (.5 + q * .115, .512)])
    m = s.mask
    c.layer(m, dome(m, .006), G, 1, .3, shadow=0)
    if simple:
        d = Shape().poly([(.45, .5), (.5, .472), (.55, .5), (.5, .528)]).mask
        c.layer(d, np.clip(dist(d), 0, .03) * .9, G, 1, .3)
        crop_save(c.drop(3, 3, .7), name, 0, .455, 1, .545, (1024, 92))
    else:
        d = Shape().poly([(.5, .418), (.565, .5), (.5, .582), (.435, .5)]).mask
        c.layer(d, np.clip(dist(d), 0, .010) * 1.1 - .006 * sstep(.012, .016, dist(d)), G, 1, .3)
        i = Shape().poly([(.5, .442), (.546, .5), (.5, .558), (.454, .5)]).mask
        c.layer(i, dome(i, .004), tex('black_marble', .5), 0, .25, shadow=0)
        p = Shape().curve(pawn_outline(.5, .457, .078), n=6).mask
        c.layer(p, dome(p, .012), tex('white_marble', .5), 0, .25)
        crop_save(c.drop(3, 3, .7), name, 0, .40, 1, .60, (1024, 205))


def bar_cap():
    """left end cap of a health bar (mirror for the right one): gold spear head with a ruby"""
    c = Canvas(); G = tex('gold', .5)
    s = Shape().curve([(.02, .5), (.20, .40), (.34, .22), (.52, .10), (.62, .07), (.58, .20), (.70, .16), (.93, .14), (.93, .86), (.70, .84), (.58, .80), (.62, .93), (.52, .90), (.34, .78), (.20, .60)], n=12).mask
    hole = sstep(.80, .815, X) * sstep(.20, .215, Y) * sstep(.80, .785, Y)
    m = s * (1 - hole)
    c.layer(m, dome(m, .10) * .8 + fbm(80, 4, 90, 1.6) * .001, G, 1, .3, shadow=0)
    r = Shape().ell(.50, .5, .135).mask
    c.layer(r, dome(r, .02), G, 1, .3)
    j = Shape().ell(.50, .5, .10).mask
    dd = np.hypot(X - .47, Y - .55)
    c.layer(j, dome(j, .1) * .8, mix(rgb(230, 40, 34), rgb(96, 6, 14), np.clip(dd / .12, 0, 1)), 0, .15, shadow=0)
    c.drop(12, 12).save('bar_cap', (128, 128))


def vignette():
    d = np.hypot((X - .5) * 1.02, (Y - .5) * 1.0) / .7071
    a = sstep(.42, 1.08, d) * .88
    a = a + np.random.default_rng(1).uniform(-.5, .5, a.shape) / 255 * (a > 0)
    c = Canvas(); c.a = np.clip(a, 0, 1).astype(np.float32); c.rgb[:] = rgb(6, 5, 7); c.save('vignette', (512, 512))


# ------------------------------------------------------------------ data maps for the carved stone shader (ui.frag)
def stone_maps():
    """stone_a: rgb = unlit albedo, a = chip noise.  stone_b: rg = normal xy, b = crack width (1 centre), a = height. Seamless 1024"""
    w = fbm(500, 2, 80, 1.8), fbm(501, 2, 80, 1.8)
    base, fine, mid = fbm(502, 2, 420, 1.75), fbm(503, 60, 480, .6), fbm(504, 14, 300, 1.2)
    pits = sstep(1.5, 2.7, fbm(505, 18, 260, 1.05))
    tool = fbm(506, 26, 160, .9, .22, 1.0)
    pts = scatter(507, 7, 1)
    e, _ = edge_dist(pts, w[0] * 15 + fbm(508, 20, 200, 1.5) * 3, w[1] * 15 + fbm(509, 20, 200, 1.5) * 3)
    wd = np.clip(.45 + .55 * fbm(510, 2, 18, 1.6), .06, 1.5) * .0021
    cr = np.clip(1 - e / wd, 0, 1); halo = np.exp(-e / .010) * np.clip(wd / .0021, 0, 1.2)
    h = base * .0026 + mid * .0012 + fine * .0005 + tool * .0009 - pits * .004 - cr * .010
    cav = np.clip((h - g(h, 7)) / .005, -1, 1)
    A = mix(rgb(112, 107, 100), rgb(148, 140, 127), n01(fbm(511, 2, 200, 1.7)))
    A = mix(A, rgb(136, 116, 92), .45 * sstep(.3, 2, fbm(512, 2, 160, 1.6)))
    A = A * (1 + .16 * cav + .06 * fine - .45 * cr - .30 * pits)[..., None]
    A = mix(A, rgb(84, 88, 62), .55 * sstep(1.2, 2.4, fbm(513, 4, 300, 1.3) - cav * .5))
    n = normal(h, 1.0, .75)
    chip = n01(.72 * fbm(514, 8, 90, 1.7) + .4 * fbm(515, 30, 200, 1.4), 2.2)
    f = lambda *c: Image.fromarray((np.clip(np.stack(c, -1), 0, 1) * 255 + .5).astype(np.uint8))
    os.makedirs(UI, exist_ok=True)
    f(A[..., 0], A[..., 1], A[..., 2], chip).save(f'{UI}/stone_a.png', compress_level=9)
    f(np.round((n[..., 0] * .5 + .5) * 85) / 85, np.round((n[..., 1] * .5 + .5) * 85) / 85, np.clip(np.maximum(cr, .55 * halo), 0, 1), n01(base)).save(f'{UI}/stone_b.png', compress_level=9)


JOBS = dict(stone_maps=stone_maps, potion=potion, chesscoin=coin, knife=knife, armor=armor, quest=quest, checkpoint=checkpoint, keycap=keycap, slot=slot,
            sword_broken=lambda: sword('sword_broken', 'stone_rough', (1, 1, 1), True, True), sword_stone=lambda: sword('sword_stone', 'stone_rough', (1.25, 1.28, 1.36), False, True),
            sword_steel=lambda: sword('sword_steel', 'steel', (.95, .97, 1), gold_guard=True),
            title_ornament=lambda: ornament('title_ornament', False), divider=lambda: ornament('divider', True), bar_cap=bar_cap, vignette=vignette)


def _run(n):
    JOBS[n]()


if __name__ == '__main__':
    from multiprocessing import Pool
    with Pool(2) as p:
        p.map(_run, sys.argv[1:] or list(JOBS), chunksize=1)
