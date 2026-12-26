#!/usr/bin/env python3
"""Generates every PBR material of Chess Souls.  usage: materials.py [-jN] [name ...]"""
import sys
import time
from texlib import *

# name: (metres per tile, normal strength, emissive rgb)
TABLE = {}
FN = {}


def mat(name, size, strength=1.0, em=(0, 0, 0)):
    def deco(f):
        TABLE[name] = (size, strength, em)
        FN[name] = lambda: f(name, size)
        return f
    return deco


# ---------------------------------------------------------------- marble
def marble(seed, dark, rot=0):
    """returns albedo, vein mask, roughness. Veins are zero lines of strongly domain-warped low frequency noise."""
    w1, w2 = fbm(seed, 2, 90, 2.5), fbm(seed + 1, 2, 90, 2.5)
    fx, fy = fbm(seed + 2, 12, 300, 1.6), fbm(seed + 3, 12, 300, 1.6)
    diag = np.sin(2 * np.pi * (2 * C + 1 * R) / N + 1.1 * w1)      # main direction of the bedding
    base = fbm(seed + 4, 2, 60, 2.2)
    v = np.zeros((N, N), np.float32); gold = v.copy(); soft = v.copy()
    for k, (lo, w, amp, cov) in enumerate([(2, .035, 1., .55), (3, .03, .8, .5), (4, .03, .55, .5), (7, .04, .4, .45)]):
        n = fbm(seed + 10 + k, lo, 40, 2.7)
        n = warp(n + (1.5, 1.1, .5, .3)[k] * diag, w1 * 26 + fx * 1.7, w2 * 26 + fy * 1.7)
        g = np.hypot(np.roll(n, -1, 0) - n, np.roll(n, -1, 1) - n) * N / 60 + .25     # constant width in space
        m = fbm(seed + 20 + k, 2, 20, 1.8)
        press = sstep(-.6, 1.5, m + (cov - .5) * 2)
        d = np.abs(n) / g
        line = np.exp(-(d / (w * (.18 + 1.0 * press))) ** 1.3) * press ** .8 * amp
        v = np.maximum(v, line)
        soft = np.maximum(soft, np.exp(-(d / (w * (4 + 9 * press))) ** 1.0) * press * amp * (1 if k < 2 else .6))
        if k == 1:
            gold = line * sstep(-.3, .7, fbm(seed + 31, 2, 12, 1.8))
    grain = fbm(seed + 40, 60, 400, .6)
    cloud = n01(warp(base, w1 * 26, w2 * 26), 1.8)
    hair = cracks(seed + 50, 18, 1.3, .3, 16)
    if dark:
        a = mix(rgb(17, 17, 20), rgb(33, 34, 39), cloud ** 1.6)
        a = mix(a, rgb(58, 59, 64), .34 * soft)
        a = mix(a, rgb(205, 202, 196), np.clip(v * .82 + hair * .28, 0, 1))
        a = mix(a, rgb(196, 148, 74), np.clip(gold * 1.25, 0, .95))
        a = a * (1 + .035 * grain[..., None])
        rough = .17 + .05 * cloud + .10 * v + .012 * grain
        metal = np.clip(gold * 1.1 - .25, 0, .75)
    else:
        a = mix(rgb(235, 230, 219), rgb(216, 212, 205), cloud ** 1.3)
        a = mix(a, rgb(226, 211, 184), .35 * sstep(.4, 1.6, fbm(seed + 41, 2, 14, 2)))       # warm iron stain
        a = mix(a, rgb(176, 175, 176), .5 * soft)
        a = mix(a, rgb(112, 110, 113), np.clip(v * .8 + hair * .25, 0, 1))
        a = mix(a, rgb(184, 150, 104), .5 * gold)
        a = a * (1 + .010 * grain[..., None])
        rough = .19 + .06 * cloud + .10 * v + .012 * grain
        metal = np.zeros((N, N), np.float32)
    return a, v, rough, metal


def marble_h(v, seed):
    return -v * .00025 + fbm(seed + 60, 2, 9, 2) * .0006


@mat('white_marble', 2)
def white_marble(name, size):
    a, v, r, m = marble(100, False)
    save(name, a, marble_h(v, 100), size, r, m, nstep=1, q=93)


@mat('black_marble', 2)
def black_marble(name, size):
    a, v, r, m = marble(205, True)
    save(name, a, marble_h(v, 205), size, r, m, nstep=1, q=94)


@mat('chess_floor', 4)
def chess_floor(name, size):
    px = size / N
    wx, wy = fbm(7, 20, 200, 1.4) * .0012, fbm(8, 20, 200, 1.4) * .0012
    x, y = (C + .5) * px + wx, (R + .5) * px + wy
    ix, iy = np.floor(x / 2).astype(int) % 2, np.floor(y / 2).astype(int) % 2
    lx, ly = np.abs(x % 2 - 1), np.abs(y % 2 - 1)
    q = np.maximum(lx, ly)
    sd = 1 - q
    chipn = fbm(9, 8, 160, 1.5)
    corner = sstep(1.72, 1.99, lx + ly)
    sd = sd - np.maximum(chipn - 1.7 + corner * 1.0, 0) * .022
    aw, vw, rw, _ = marble(100, False)
    ab, vb, rb, mb = marble(205, True)
    # every slab shows its own cut of the stone: roll/flip per cell (seams are hidden under the joints)
    def cut(t, i):
        t = np.roll(t, (i * 311, i * 173), (0, 1))
        return t[:, ::-1] if i % 2 else t[::-1]
    white = (ix + iy) % 2 == 0
    A = np.where(white[..., None], np.where((ix == 0)[..., None], cut(aw, 0), cut(aw, 3)), np.where((ix == 0)[..., None], cut(ab, 1), cut(ab, 2)))
    rr = np.where(white, np.where(ix == 0, cut(rw, 0), cut(rw, 3)), np.where(ix == 0, cut(rb, 1), cut(rb, 2)))
    mm = np.where(white, 0, np.where(ix == 0, cut(mb, 1), cut(mb, 2)))
    joint = 1 - sstep(.004, .009, sd)
    bev = sstep(.004, .022, sd)
    wear = n01(fbm(12, 2, 50, 1.7), 2)                      # foot traffic dulls the polish
    cr = cracks(15, 5, 2.4, .22, 22)
    scr = sstep(1.9, 3, fbm(13, 40, 400, .7, 1, .12)) + sstep(1.9, 3, fbm(14, 40, 400, .7, .12, 1))
    dirt = np.clip(blur(joint, 9) * 1.6, 0, 1) * n01(fbm(16, 3, 60, 1.6))
    A = mix(A, rgb(74, 66, 56), np.clip(.6 * dirt + .10 * sstep(.55, .95, wear), 0, 1))
    A = mix(A, rgb(52, 48, 43), .85 * cr)
    A = mix(A, rgb(58, 53, 47) * (1 + .12 * fbm(17, 40, 400, .8)[..., None]), joint)
    tilt = (((ix * 2 + iy) * 7 % 5) - 2) * .0006
    h = tilt + bev * .006 - cr * .003 + fbm(18, 2, 12, 2) * .0006 - joint * .002 + joint * fbm(19, 60, 400, .8) * .0006
    r = mix(np.clip(rr + .16 * sstep(.35, .9, wear) + .05 * scr + .3 * dirt, 0, 1), .85, np.maximum(joint, cr * .8))
    save(name, A, h, size, r, mm * (1 - joint), aomul=1 - .45 * joint, nstep=1, q=92)


# ---------------------------------------------------------------- masonry
def masonry(seed, size, rows, wmin, wmax, cols, mortar, mossy, erosion, joint_w, bev_w, relief):
    b = Blocks(seed, size, rows, wmin, wmax, row_var=.13, wob=.006 + .009 * erosion, rnd=.018 + .025 * erosion)
    rough_n = b.shuffle(fbm(seed + 30, 3, 420, 1.45))
    fine = b.shuffle(fbm(seed + 31, 60, 480, .7))
    big = b.shuffle(fbm(seed + 32, 2, 12, 2))
    chip = fbm(seed + 33, 9, 140, 1.5)
    # chips are flat-ish facets cut from the arrises
    fac, fid = worley(scatter(seed + 40, 420, 1), chip * 6, big * 4, 2)
    facet = np.random.default_rng(seed + 41).random(420).astype(np.float32)[fid[..., 0]]
    corner = sstep(-.10, .02, np.abs(b.lx) - b.hw) * sstep(-.10, .02, np.abs(b.ly) - b.hh)
    sd = b.sd - joint_w * (1 + .5 * n01(fbm(seed + 34, 4, 40, 1.5)))
    sd = sd - np.maximum(chip * .5 + facet * 1.9 + corner * .9 - 1.75 + .5 * erosion, 0) * (.030 + .02 * erosion)
    m = sstep(-.004, .004, sd)                                # 1 = stone
    prof = 1 - np.exp(-np.maximum(sd, 0) / bev_w)
    pits = sstep(1.5, 2.9, b.shuffle(fbm(seed + 35, 14, 260, 1.15)))
    tool = b.shuffle(fbm(seed + 36, 18, 120, 1.1, .35, 1.6)) * (b.per(0, 1) > .55)      # chisel dressing on some blocks
    cr = cracks(seed + 37, 16, 2.6, .20 + .16 * erosion, 16) * m
    st = relief * (b.per(-.5, .5) + b.lx / np.maximum(b.hw, .1) * b.per(-.3, .3) + b.ly / b.hh * b.per(-.35, .35))
    h_st = st + prof * relief * 1.7 + rough_n * .0021 * (1 + 1.1 * erosion) + big * .0035 * (1 + erosion) \
        + tool * .0009 - pits * .0045 * (1 + erosion) - cr * .008 + fine * .00035
    h_mo = -relief * .35 + fbm(seed + 38, 8, 300, 1.2) * .0021 + fbm(seed + 39, 90, 480, .4) * .0007
    h = np.where(sd > 0, np.maximum(h_st, h_mo), h_mo)
    # colour: per block hue/value, mottling, lighter arrises, dark pits, weather streaks
    t = b.per(0, 1); u = b.per(0, 1)
    A = mix(mix(cols[0], cols[1], t), cols[2], (u ** 2) * .8)
    mott = b.shuffle(fbm(seed + 50, 3, 160, 1.7))
    A = A * (1 + .085 * mott[..., None] + .035 * fine[..., None] + b.per(-.10, .10)[..., None])
    A = mix(A, cols[3], .45 * sstep(.4, 1.8, b.shuffle(fbm(seed + 51, 3, 60, 1.8))))          # iron/ochre stain
    A = A * (1 + .10 * np.clip(rough_n, -2, 2)[..., None] * .5)
    edge = np.exp(-np.maximum(sd, 0) / .010) * m
    A = mix(A, A * 1.16 + .015, .55 * edge * n01(chip))
    A = A * (1 - .42 * pits - .62 * cr)[..., None]
    streak = sstep(.3, 1.9, fbm(seed + 52, 4, 160, 1.5, 1, .14) + .5 * fbm(seed + 53, 2, 6, 1.5))
    A = mix(A, A * rgb(150, 146, 136), .5 * streak)
    Mo = mortar * (1 + .11 * fbm(seed + 54, 20, 480, .7)[..., None] + .07 * fbm(seed + 55, 2, 16, 1.5)[..., None])
    A = np.where((sd > 0)[..., None], mix(Mo, A, m), Mo)
    r = np.clip(.80 + .05 * mott + .05 * pits - .06 * edge, 0, 1)
    if mossy > 0:
        # moss grows in joints, in hollows and just above the ledges
        hol = np.clip((blur(h, 10) - h) / (.010 + .006 * erosion), -1, 1)
        g = fbm(seed + 60, 2, 90, 1.7) * .62 + hol * .8 + (1 - prof) * .55 + mossy - 1.55
        fz = fbm(seed + 61, 70, 480, .3)
        ms = sstep(0, .55, g + fz * .12)
        mc = mix(rgb(38, 45, 20), rgb(92, 98, 42), n01(fbm(seed + 62, 6, 480, .9), 2))
        mc = mix(mc, rgb(112, 104, 52), .35 * sstep(.6, 2, fbm(seed + 63, 4, 60, 1.6)))
        A = mix(A, mc * (1 + .16 * fz[..., None]), .93 * ms)
        li = sstep(1.3, 2.1, warp(fbm(seed + 64, 9, 260, 1.25), fz, fz)) * m * (1 - ms)       # pale lichen
        A = mix(A, rgb(150, 153, 132) * (1 + .1 * fz[..., None]), .6 * li)
        h = h + ms * (.0035 + .0021 * fz) + li * .0006
        r = mix(r, .94, ms)
    return A, h, r, b, m


@mat('castle_stone', 4)
def castle_stone(name, size):
    A, h, r, *_ = masonry(1000, size, 8, .55, 1.15, [rgb(146, 138, 123), rgb(122, 117, 108), rgb(163, 151, 129), rgb(140, 112, 78)],
                          rgb(120, 111, 97), .12, .25, .007, .012, .008)
    save(name, A, h, size, r, k=.8)


@mat('castle_stone_dark', 3)
def castle_stone_dark(name, size):
    A, h, r, *_ = masonry(2004, size, 7, .38, .85, [rgb(88, 87, 83), rgb(68, 69, 70), rgb(104, 98, 88), rgb(84, 68, 50)],
                          rgb(56, 52, 46), .62, 1.0, .009, .018, .012)
    save(name, A, h, size, r, k=.8)


@mat('floor_tiles', 3)
def floor_tiles(name, size):
    A, h, r, b, m = masonry(3010, size, 5, .45, .95, [rgb(134, 128, 117), rgb(112, 108, 102), rgb(150, 139, 121), rgb(118, 96, 70)],
                            rgb(70, 63, 54), .02, .15, .005, .009, .0035)
    wear = sstep(-.2, 1.2, b.shuffle(fbm(3090, 2, 14, 2)) - 2.0 * np.maximum(np.abs(b.lx) / b.hw, np.abs(b.ly) / b.hh) ** 3 + 1.0) * m
    h = mix(h, blur(h, 4), .75 * wear) - .002 * wear              # hollowed and polished by feet
    A = mix(A, A * 1.07, wear)
    save(name, A, h, size, r - .27 * wear, k=.8)


@mat('cobblestone', 2)
def cobblestone(name, size):
    p = scatter(41, 240, 3)
    w = fbm(42, 5, 60, 1.6), fbm(43, 5, 60, 1.6)
    e, i = edge_dist(p, w[0] * 3.5, w[1] * 3.5)
    d, _ = worley(p, w[0] * 3.5, w[1] * 3.5)
    e = e * size
    rng = np.random.default_rng(44); n = len(p)
    per = lambda a, b: rng.uniform(a, b, n).astype(np.float32)[i]
    ox, oy = rng.integers(0, N, n)[i], rng.integers(0, N, n)[i]
    sh = lambda z: z[(R.astype(int) + oy) % N, (C.astype(int) + ox) % N]
    rn, fine = sh(fbm(45, 4, 300, 1.6)), sh(fbm(46, 60, 480, .6))
    gap = .011 + .004 * fbm(47, 6, 60, 1.5)
    sd = e - gap
    q = np.clip(sd / .045, 0, 1)
    dome = np.sqrt(1 - (1 - q) ** 2.2)
    m = sstep(0, .004, sd)
    ang = (R / N - p[i][..., 0] + .5) % 1 - .5, (C / N - p[i][..., 1] + .5) % 1 - .5
    tilt = (ang[0] * per(-1, 1) + ang[1] * per(-1, 1)) * size * .10
    hs = dome * .022 + per(-.004, .005) + tilt + rn * .0014 + fine * .0002 - .004 * sstep(1.2, 2.4, sh(fbm(48, 14, 160, 1.1)))
    hd = -.001 + fbm(49, 6, 300, 1.2) * .0022 + sstep(1, 2.5, fbm(50, 50, 200, .5)) * .003
    h = np.maximum(hs * m + (1 - m) * -.01, hd)
    st = sstep(-.0005, .0015, hs * m - hd)
    A = mix(mix(rgb(126, 121, 113), rgb(88, 87, 88), per(0, 1)), rgb(140, 118, 96), per(0, 1) ** 3 * .9)
    A = A * (1 + per(-.13, .13)[..., None] + .08 * rn[..., None] + .04 * fine[..., None])
    A = mix(A, A * 1.12, sstep(.6, 1, dome) * .8)
    S = mix(rgb(74, 62, 47), rgb(104, 90, 70), n01(fbm(51, 5, 480, 1.1)))
    g = sstep(.7, 1.3, fbm(52, 3, 200, 1.4))
    S = mix(S, mix(rgb(48, 54, 24), rgb(88, 92, 42), n01(fine)), .8 * g)
    dirt = sstep(.010, 0, hs - hd) * .5
    A = mix(S, mix(A, S, dirt * .8), st)
    pol = sstep(.55, 1, dome) * sstep(-.6, 1.2, rn)
    save(name, A, h, size, mix(.95, .74 - .24 * pol, st), k=.75)




@mat('stone_rough', 2)
def stone_rough(name, size):
    w = fbm(61, 2, 80, 1.8), fbm(62, 2, 80, 1.8)
    # faceted rock: several scales of tilted voronoi planes
    h = fbm(60, 2, 300, 2.0) * .012
    rng = np.random.default_rng(63)
    for n, amp, wb in ((22, .55, 26), (110, .42, 12), (600, .30, 5)):
        p = scatter(64 + n, n, 1)
        d, i = worley(p, w[0] * wb, w[1] * wb, 2)
        k = i[..., 0]
        dy, dx = ((R / N - p[k][..., 0] + .5) % 1 - .5), ((C / N - p[k][..., 1] + .5) % 1 - .5)
        a, b = rng.uniform(-1, 1, (2, n)).astype(np.float32)
        h = h + (dy * a[k] + dx * b[k]) * size * amp * .55 + (d[..., 1] - d[..., 0]) * size * amp * .10 + rng.uniform(-.5, .5, n).astype(np.float32)[k] * size * amp * n ** -.5 * .12
    h = mix(blur(h, 1.2), h, .4)
    cr = cracks(66, 10, 3.5, .5, 26)
    fine = fbm(67, 40, 480, .9)
    pits = sstep(1.2, 2.4, fbm(68, 20, 220, 1.1))
    h = h + fine * .0009 - cr * .013 - pits * .004
    cav = np.clip((h - blur(h, 9)) / .008, -1, 1)
    A = mix(rgb(98, 95, 90), rgb(136, 129, 117), n01(fbm(69, 2, 120, 1.8)))
    A = mix(A, rgb(128, 103, 76), .5 * sstep(.4, 1.8, fbm(70, 2, 60, 1.8)))
    A = A * (1 + .17 * cav + .055 * fine - .4 * cr - .25 * pits)[..., None]
    A = mix(A, rgb(152, 154, 136), .5 * sstep(1.25, 1.7, fbm(71, 6, 200, 1.5)))
    save(name, A, h, size, .86 - .10 * np.clip(cav, 0, 1) + .04 * fine, k=.6)


@mat('plaster', 3)
def plaster(name, size):
    trowel = fbm(80, 3, 90, 1.9, .55, 1.2)
    lump = fbm(81, 2, 20, 2)
    fine = fbm(82, 60, 480, .5)
    # broken patches show rough stone/brick render below
    e = fbm(83, 2, 160, 1.9)
    hole = sstep(1.62, 1.72, e)
    rim = sstep(1.45, 1.62, e) * (1 - hole)
    cr = np.maximum(cracks(84, 9, 1.7, .4, 24), .7 * cracks(85, 40, 1.2, .25, 14))
    under = fbm(86, 6, 300, 1.2)
    h = trowel * .0014 + lump * .003 + fine * .00022 - cr * .003 - hole * (.010 - .0025 * under) + rim * .0012
    A = mix(rgb(203, 191, 166), rgb(184, 170, 143), n01(fbm(87, 2, 200, 1.8)))
    A = mix(A, rgb(158, 138, 106), .5 * sstep(.2, 2, fbm(88, 2, 100, 1.6, 1, .22)))
    A = A * (1 + .035 * trowel + .02 * fine - .45 * cr)[..., None]
    A = mix(A, rgb(214, 205, 184), rim * .6)
    A = mix(A, mix(rgb(118, 100, 78), rgb(146, 126, 98), n01(under)), hole)
    save(name, A, h, size, .86 + .03 * trowel + .05 * hole, k=.9)


# ---------------------------------------------------------------- wood
def grain(seed, idx=None, rng=None, knots=5, along=0.06):
    """wood figure running along image rows (vertical). returns (rings 0..1, fibres, knot mask)"""
    x = C / N
    w = fbm(seed, 2, 24, 2.1, 1, along * 4)
    ks = np.zeros((N, N), np.float32); bend = ks.copy()
    r = np.random.default_rng(seed + 5)
    for _ in range(knots):
        kx, ky, s = r.random(), r.random(), r.uniform(.010, .020)
        dx, dy = (x - kx + .5) % 1 - .5, (R / N - ky + .5) % 1 - .5
        d = np.sqrt((dx / s) ** 2 + (dy / (s * 1.9)) ** 2)
        ks = np.maximum(ks, np.exp(-d ** 2.2))
        bend = bend + np.sign(dx) * -.030 * np.exp(-(dy / (s * 4.2)) ** 2) * np.exp(-np.abs(dx) / (s * 3))
    u = x + bend + w * .012
    ph = u * 46 + 1.5 * fbm(seed + 1, 2, 8, 2.4, 1, along * 2.2)
    saw = ph % 1
    rings = saw ** 1.7 * (1 - sstep(.90, 1, saw)) * (.55 + .45 * n01(fbm(seed + 3, 3, 40, 1.4, 1, along)))
    fib = fbm(seed + 2, 24, 500, .75, 1, along * .5)
    return rings, fib, ks


@mat('wood', 1)
def wood(name, size):
    rings, fib, ks = grain(90, knots=3)
    pores = sstep(1.3, 2.6, fbm(93, 40, 500, .5, 1, .03))
    A = mix(rgb(138, 98, 61), rgb(88, 56, 32), np.clip(rings * .8 + .12 * fib, 0, 1))
    A = mix(A, rgb(150, 112, 74), .35 * sstep(0, 2, fbm(94, 2, 20, 2, 1, .2)))
    A = mix(A, rgb(48, 29, 17), np.clip(ks * .9 + pores * .5, 0, 1))
    A = A * (1 + .07 * fib)[..., None]
    h = -rings * .00022 + fib * .00022 - pores * .0007 + ks * .0006 + fbm(95, 2, 14, 2) * .0007
    save(name, A, h, size, .52 + .12 * rings + .05 * fib + .1 * pores, k=.7)


@mat('planks', 2)
def planks(name, size):
    n = 9
    rng = np.random.default_rng(100)
    w = rng.uniform(.8, 1.2, n); e = np.concatenate([[0], np.cumsum(w) / w.sum()]) * size
    x = (C * size / N + fbm(101, 2, 40, 1.8, 1, .25) * .0025) % size
    k = np.clip(np.searchsorted(e, x, 'right') - 1, 0, n - 1)
    lx = x - ((e[1:] + e[:-1]) / 2)[k]; hw = ((e[1:] - e[:-1]) / 2)[k]
    cut = rng.random(n)[k] * size                            # one butt joint per plank per tile
    y = (R * size / N - cut + fbm(102, 6, 60, 1.6) * .0015) % size
    ey = np.minimum(y, size - y)
    sd = np.minimum(hw - np.abs(lx), ey + .001)
    ox = rng.integers(0, N, n)[k]; oy = rng.integers(0, N, n)[k]
    G = [grain(110 + j, knots=9) for j in range(2)]
    sel = (k % 2) == 0
    pick = lambda j: np.where(sel, G[0][j], G[1][j])[(R.astype(int) + oy) % N, (C.astype(int) + ox) % N]
    rings, fib = pick(0), pick(1)
    ks = pick(2)
    split = cracks(120, 12, 2.5, .5, 5)
    long = sstep(1.55, 2.5, fbm(121, 12, 300, 1.0, 1, .035))
    chip = np.maximum(fbm(122, 10, 160, 1.4, 1, .4) - .7, 0) * .004
    s2 = sd - chip - .0035
    m = sstep(0, .0025, s2)
    per = lambda a, b: rng.uniform(a, b, n)[k].astype(np.float32)
    A = mix(mix(rgb(124, 96, 68), rgb(96, 70, 47), per(0, 1)), rgb(122, 112, 98), per(0, .75))
    A = A * (1 - .34 * rings + .11 * fib + per(-.10, .10))[..., None]
    A = mix(A, rgb(140, 131, 116), .38 * sstep(.1, 1.8, fbm(123, 2, 200, 1.4, 1, .3)))          # silvered by weather
    A = mix(A, rgb(44, 29, 19), np.clip(ks * .8 + long * .75, 0, 1))
    h = m * .012 * (1 - np.exp(-np.maximum(s2, 0) / .006)) + per(-.002, .002) - rings * .0006 + fib * .0005 - long * .0035 + ks * .0012 \
        - .0012 * (lx / hw) ** 2 * per(-1, 1.5)
    r = .72 + .08 * fib + .08 * long
    metal = np.zeros((N, N), np.float32)
    for j in range(n):                                       # forged nails at the butt joints
        cx = (e[j] + e[j + 1]) / 2; hwj = (e[j + 1] - e[j]) / 2
        for sx in (-.55, .55):
            for sy in (-.045, .045):
                dx = (C * size / N - cx - sx * hwj + size / 2) % size - size / 2
                dy = (R * size / N - (rng.random() * .004 + cut[0, int(cx / size * N)]) - sy + size / 2) % size - size / 2
                d = np.sqrt(dx ** 2 + dy ** 2) + .0006 * fbm(130, 60, 300, 1) if (j + sx + sy) == 1e9 else np.sqrt(dx ** 2 + dy ** 2)
                q = sstep(.0085, .0065, d)
                stain = np.exp(-np.maximum(np.sqrt(dx ** 2 + (dy * .45) ** 2) - .005, 0) / .010)
                A = mix(A, A * rgb(92, 74, 62), .7 * stain)
                A = mix(A, rgb(62, 52, 46), q); h = h + q * .0025 * np.sqrt(np.clip(1 - (d / .009) ** 2, 0, 1))
                r = mix(r, .55, q); metal = np.maximum(metal, q * .8)
    A = mix(rgb(22, 16, 11), A, m)
    save(name, A, h, size, r, metal, k=.8)


@mat('bark', 1.5)
def bark(name, size):
    w = fbm(141, 3, 60, 1.8, 1, .4), fbm(142, 3, 60, 1.8)
    p = scatter(143, 110, 1)
    # long vertical plates: anisotropic voronoi (squeezed rows), periodic through integer replication
    p2 = np.concatenate([np.stack([p[:, 0], p[:, 1]], 1) for j in (0,)])
    q = R / N, C / N
    from scipy.spatial import cKDTree as T
    t = T(p2 * [1, 4.5], boxsize=[1, 4.5])
    pts = np.stack([((R + w[1] * 16) / N % 1).ravel(), ((C + w[0] * 9) / N % 1).ravel() * 4.5], 1).astype(np.float64)
    d, i = t.query(pts, k=2)
    d = d.reshape(N, N, 2).astype(np.float32); i = i.reshape(N, N, 2)[..., 0]
    e = (d[..., 1] - d[..., 0])
    e = e * (1 + .35 * fbm(144, 8, 120, 1.4, 1, .4))
    plate = sstep(.0, .085, e)
    fib = fbm(145, 14, 420, 1.0, 1, .22); lay = fbm(146, 8, 260, 1.4, .8, 1.3)
    rng = np.random.default_rng(147)
    h = plate * .017 + rng.uniform(-.004, .004, 110).astype(np.float32)[i] + fib * .0014 * (.4 + plate) + lay * .0016 * plate
    cav = np.clip((h - blur(h, 10)) / .008, -1, 1)
    A = mix(rgb(50, 38, 29), rgb(116, 99, 82), np.clip(plate * .75 + .13 * lay + .10 * fib, 0, 1))
    A = mix(A, rgb(128, 118, 104), .35 * np.clip(cav, 0, 1))
    g = sstep(.7, 2.2, fbm(148, 2, 300, 1.3) + cav * .3)
    A = mix(A, mix(rgb(62, 68, 34), rgb(108, 112, 68), n01(fbm(149, 20, 480, .7))), .6 * g)
    save(name, A, h, size, .92 - .06 * plate, k=.6)


# ---------------------------------------------------------------- roof
@mat('roof_tiles', 2)
def roof_tiles(name, size):
    """hand made clay shingles; the lower edge of every course is towards the image bottom"""
    rows, cols = 9, 10
    rng = np.random.default_rng(160)
    px = size / N; rh = size / rows; cw = size / cols
    x, y = C * px + fbm(161, 3, 80, 1.6) * .0016, R * px + fbm(162, 3, 80, 1.6) * .0016
    H = np.full((N, N), -1., np.float32); ID = np.zeros((N, N), np.int32); LX = H.copy(); LV = H.copy(); SD = H.copy()
    jit = rng.uniform(-1, 1, (rows, cols, 5)).astype(np.float32)
    ln = rh * 1.62
    en = fbm(163, 14, 200, 1.3) * .0022
    for r in range(rows):
        for back in (0, 1):                                   # the shingle of this course and its upper neighbour
            yy = (y - r * rh) % size
            v = yy                                           # 0 at the top of the shingle
            off = (r % 2) * .5 * cw
            u = (x - off) % size
            c = np.clip((u / cw).astype(int), 0, cols - 1)
            J = jit[r][c]
            lx = u - (c + .5) * cw + J[..., 4] * .003
            L = ln + J[..., 0] * .010
            curve = .010 * (lx / (cw / 2)) ** 2               # slightly rounded lower edge
            sdv = np.minimum(np.minimum(cw / 2 - .0028 - np.abs(lx) + en * .5, L - curve - v + en), v)
            broken = (J[..., 3] > .80) * np.maximum(0, (np.abs(lx * np.sign(J[..., 2])) + lx * np.sign(J[..., 2])) * .5 + (v - L) * .8 + .075 + en * 2)
            sdv = sdv - broken * .9
            hh = .007 + (v / ln) * .026 + J[..., 1] * .0022 + lx * J[..., 2] * .05 + .0035 * (1 - (lx / (cw / 2)) ** 2) - .004 * np.exp(-np.maximum(sdv, 0) / .0035)
            ok = (sdv > 0) & (v < L + .02) & (hh > H)
            H = np.where(ok, hh, H); ID = np.where(ok, r * cols + c, ID); LV = np.where(ok, v / ln, LV); SD = np.where(ok, sdv, SD); LX = np.where(ok, lx, LX)
            break
    ok = H > 0
    n = rows * cols
    per = lambda a, b: rng.uniform(a, b, n).astype(np.float32)[ID]
    ox, oy = rng.integers(0, N, n)[ID], rng.integers(0, N, n)[ID]
    sh = lambda z: z[(R.astype(int) + oy) % N, (C.astype(int) + ox) % N]
    rn, fine = sh(fbm(165, 4, 300, 1.5)), sh(fbm(166, 60, 480, .5))
    h = np.where(ok, H + rn * .0009 + fine * .00028, 0)
    A = mix(mix(rgb(128, 82, 63), rgb(102, 66, 55), per(0, 1)), rgb(88, 76, 70), per(0, 1) ** 1.4)
    A = mix(A, rgb(150, 106, 82), .5 * per(0, 1) ** 3)
    A = A * (1 + .10 * rn[..., None] + .04 * fine[..., None] + per(-.10, .10)[..., None])
    soot = sstep(-.2, 1.8, fbm(167, 2, 80, 1.5, 1, .3))
    A = mix(A, rgb(60, 52, 47), .45 * soot)
    A = mix(A, A * 1.18, np.exp(-np.maximum(SD, 0) / .004) * .7)
    li = sstep(1.0, 2.0, fbm(168, 12, 300, 1.1)) ; ms = sstep(1.3, 2.1, fbm(169, 3, 260, 1.4) + .7 * sstep(.62, .40, LV))
    A = mix(A, rgb(152, 150, 122), .55 * li)
    A = mix(A, mix(rgb(52, 58, 28), rgb(92, 96, 48), n01(fine)), .85 * ms)
    A = np.where(ok[..., None], A, rgb(28, 22, 18))
    h = h + ms * .002 * (1 + .4 * fine)
    save(name, A, h, size, np.clip(.82 + .05 * rn + .08 * ms, 0, 1), k=.75)


# ---------------------------------------------------------------- metal
@mat('iron', 1)
def iron(name, size):
    d, i = worley(scatter(180, 420, 2), fbm(181, 4, 60, 1.6) * 4, fbm(182, 4, 60, 1.6) * 4, 2)
    dent = np.clip(d[..., 0] / .030, 0, 1.4) ** 2                   # hammer marks: shallow bowls
    fine = fbm(183, 50, 500, .6)
    rn = fbm(184, 3, 300, 1.5)
    rust = sstep(.75, 1.7, rn + .35 * dent + .2 * fine)
    scale = n01(fbm(185, 3, 120, 1.6))
    scr = sstep(2.1, 3.2, fbm(186, 40, 500, .7, .15, 1.2) + .4 * fbm(187, 3, 20, 1.5))
    A = mix(rgb(96, 94, 93), rgb(64, 63, 65), scale)
    A = mix(A, rgb(150, 148, 146), .7 * scr) * (1 + .03 * fine[..., None])
    A = mix(A, mix(rgb(84, 54, 38), rgb(54, 39, 31), n01(fbm(188, 12, 400, 1))), .85 * rust)
    h = dent * .0011 + rn * .00025 + rust * (.0003 + .0002 * fine) - scr * .0002
    save(name, A, h, size, np.clip(.44 + .13 * scale + .38 * rust - .1 * scr + .02 * fine, 0, 1), np.clip(.96 - .85 * rust, 0, 1), k=.4, nstep=2)


@mat('steel', 1)
def steel(name, size):
    br = fbm(190, 40, 500, .5, 1.0, .02)                               # brushed along the image columns
    scr = np.zeros((N, N), np.float32)
    for k, (a, b) in enumerate(((1, 3), (2, -1), (3, 2), (1, -4))):
        u = (a * C + b * R) / N
        n = fbm(191 + k, 2, 40, .6)
        t = (u * 9 + .05 * fbm(200 + k, 2, 6, 2)) % 1
        scr = np.maximum(scr, np.clip(1 - np.abs(t - .5) / .012, 0, 1) * sstep(.9, 1.5, n))
    blot = n01(fbm(196, 2, 60, 1.8))
    stain = sstep(.4, 3.0, fbm(197, 3, 400, 1.1))
    A = mix(rgb(196, 198, 202), rgb(170, 172, 178), blot) * (1 + .018 * br[..., None])
    A = mix(A, rgb(128, 120, 112), .22 * stain)
    h = br * .000035 + fbm(198, 2, 14, 2) * .0005 - scr * .00018
    save(name, A, h, size, np.clip(.24 + .13 * blot + .025 * br + .12 * scr + .16 * stain, 0, 1), 1 - .12 * stain, k=.4, nstep=1)


@mat('gold', 1)
def gold(name, size):
    d, i = worley(scatter(210, 650, 2), fbm(211, 4, 60, 1.6) * 3, fbm(212, 4, 60, 1.6) * 3, 2)
    dent = np.clip(d[..., 0] / .024, 0, 1.4) ** 2
    blot = n01(fbm(213, 2, 90, 1.7)); fine = fbm(214, 50, 500, .5)
    tar = sstep(.3, 3.0, fbm(215, 3, 400, 1.1) + .8 * (dent - .6))
    A = mix(rgb(232, 184, 98), rgb(214, 160, 76), blot) * (1 + .012 * fine[..., None])
    A = mix(A, rgb(140, 96, 46), .5 * tar)
    h = dent * .0007 + fbm(216, 2, 30, 1.8) * .0003 + fine * .00002
    save(name, A, h, size, np.clip(.22 + .1 * blot + .25 * tar + .015 * fine, 0, 1), 1 - .15 * tar, k=.4, nstep=1)


# ---------------------------------------------------------------- vegetation / ground
def stamp(H, A, Rf, cx, cy, ang, L, W, z0, shape, col, rough=None):
    """Draws one element (blade, straw, leaf) periodically with a z test. shape(u,v)->(mask bool, height, shade)"""
    s, c = np.sin(ang), np.cos(ang)
    rx = int(abs(c) * L / 2 + abs(s) * W / 2) + 2; ry = int(abs(s) * L / 2 + abs(c) * W / 2) + 2
    yy, xx = np.mgrid[-ry:ry + 1, -rx:rx + 1].astype(np.float32)
    u, v = (xx * c + yy * s) / (L / 2), (-xx * s + yy * c) / (W / 2)
    m, h, sh = shape(u, v)
    iy, ix = (yy + int(cy)).astype(int) % N, (xx + int(cx)).astype(int) % N
    z = z0 + h
    m &= z > H[iy, ix]
    iy, ix = iy[m], ix[m]
    H[iy, ix] = z[m]
    A[iy, ix] = col[None] * sh[m][:, None]
    return iy, ix


def soil(seed, a=rgb(70, 54, 38), b=rgb(112, 91, 66)):
    h = fbm(seed, 2, 400, 1.7) * .006 + fbm(seed + 1, 30, 480, .8) * .0014
    A = mix(a, b, n01(fbm(seed + 2, 2, 400, 1.3))) * (1 + .1 * fbm(seed + 3, 40, 480, .5)[..., None])
    return h.astype(np.float32), A.astype(np.float32)


@mat('grass', 2)
def grass(name, size):
    H, A = soil(230, rgb(40, 34, 20), rgb(64, 54, 32))
    H = H - .03
    rng = np.random.default_rng(231)
    clump = n01(fbm(232, 3, 20, 1.6)); dry = n01(fbm(233, 2, 24, 1.8)); flow = fbm(234, 2, 8, 2)
    pal = np.array([rgb(58, 76, 28), rgb(76, 94, 36), rgb(94, 108, 46), rgb(50, 66, 28)])
    dr = np.array([rgb(140, 126, 72), rgb(120, 112, 60)])
    for k in range(26000):
        x, y = rng.random(2) * N
        c = clump[int(y), int(x)]
        t = k / 26000
        L = rng.uniform(26, 62) * (.7 + .6 * c); W = rng.uniform(3.2, 6.0)
        ang = flow[int(y), int(x)] * 1.1 + rng.normal(0, .95) + 1.57
        col = pal[rng.integers(4)]
        if rng.random() < .08 + .34 * dry[int(y), int(x)] ** 2:
            col = dr[rng.integers(2)]
        col = col * rng.uniform(.80, 1.2)
        bend = rng.uniform(-1, 1) * 1.6

        def shape(u, v, t=t, bend=bend, c=c):
            vv = v - bend * (u * u - .3)
            w = np.clip(1 - np.clip(u, -1, 1) ** 2, 0, 1) ** .6 * (1 - .45 * np.clip(u, 0, 1))
            m = (np.abs(vv) < w) & (np.abs(u) < 1)
            return m, .018 * (u + 1) * .5 + .004 * np.abs(vv) - .004, (.70 + .30 * (u + 1) * .5) * (.90 + .13 * np.abs(vv))
        z = -.022 + .030 * t + .012 * c
        stamp(H, A, None, x, y, ang, L, W * 2.2, z, shape, col)
    deep = sstep(.004, -.024, H - blur(H, 14))
    save(name, A * (1 - .30 * deep)[..., None], H * .55, size, .80 + .1 * deep, k=.38, q=88, nstep=5)


@mat('dirt', 2)
def dirt(name, size):
    H, A = soil(250)
    H = H + fbm(254, 2, 10, 2) * .006
    rng = np.random.default_rng(255)
    n1, n2 = fbm(256, 10, 200, 1.4), fbm(257, 10, 200, 1.4)
    for k in range(1500):
        big = rng.random() ** 5
        L = 6 + 52 * big + rng.random() * 8; W = L * rng.uniform(.6, 1)
        x, y = rng.random(2) * N
        col = mix(mix(rgb(124, 114, 100), rgb(92, 84, 76), rng.random()), rgb(140, 108, 78), rng.random() ** 2) * rng.uniform(.8, 1.15)
        ph = rng.uniform(0, 6.28, 3)

        def shape(u, v, L=L, ph=ph):
            a = np.arctan2(v, u)
            r = np.sqrt(u * u + v * v) * (1 + .10 * np.sin(2 * a + ph[0]) + .07 * np.sin(3 * a + ph[1]) + .05 * np.sin(5 * a + ph[2]))
            q = np.clip(1 - r * r * 1.25, 0, 1) ** .5
            return r < .88, q * L * .0009 * .55, .93 + .1 * q
        stamp(H, A, None, x, y, rng.uniform(0, 3.14), L, W, H[int(y), int(x)] - L * .00012, shape, col)
    H = H + n1 * .0004
    A = A * (1 + .05 * n2)[..., None]
    straw = 0
    save(name, A, H, size, .93 - .05 * n01(n2), k=.7, nstep=4)


@mat('hay', 1.5)
def hay(name, size):
    H = np.full((N, N), -.05, np.float32); A = np.ones((N, N, 3), np.float32) * rgb(60, 44, 20)
    rng = np.random.default_rng(260)
    flow = fbm(261, 2, 8, 2)
    tone = n01(fbm(262, 2, 40, 1.6))
    pal = np.array([rgb(196, 160, 88), rgb(178, 140, 70), rgb(212, 182, 112), rgb(156, 122, 62), rgb(166, 146, 84)])
    K = 9000
    for k in range(K):
        x, y = rng.random(2) * N; t = k / K
        L = rng.uniform(90, 300); W = rng.uniform(4, 8.5)
        ang = flow[int(y), int(x)] * .55 + rng.normal(0, .42)
        col = pal[rng.integers(5)] * rng.uniform(.8, 1.08) * (.82 + .25 * tone[int(y), int(x)])
        b = rng.uniform(-1.5, 1.5); tl = rng.uniform(-1, 1) * .006; g = rng.uniform(3, 9)

        def shape(u, v, t=t, b=b, tl=tl, g=g):
            vv = v * 2.4 - b * (u * u - .33)
            m = (np.abs(vv) < 1) & (np.abs(u) < 1)
            q = np.clip(1 - vv * vv, 0, 1) ** .5
            return m, q * .0035 + tl * u, (.86 + .16 * q) * (1 + .06 * np.sin(vv * g))
        stamp(H, A, None, x, y, ang, L, W * 2.4, -.045 + .05 * t, shape, col)
    d = sstep(0, -.018, H - blur(H, 12))
    save(name, A * (1 - .38 * d)[..., None], H * .8, size, .74 + .1 * d, k=.45, q=87, nstep=5)


@mat('leaves', 1.5)
def leaves(name, size):
    H = np.full((N, N), -.09, np.float32); A = np.ones((N, N, 3), np.float32) * rgb(20, 26, 12)
    rng = np.random.default_rng(270)
    tone = n01(fbm(271, 2, 20, 1.6))
    pal = np.array([rgb(56, 82, 30), rgb(72, 98, 38), rgb(88, 112, 46), rgb(46, 68, 28), rgb(104, 116, 50)])
    K = 3600
    for k in range(K):
        x, y = rng.random(2) * N; t = k / K
        L = rng.uniform(56, 96); W = L * rng.uniform(.48, .62)
        ang = rng.uniform(0, 6.283); cup = rng.uniform(-.6, 1); ty, tx = rng.uniform(-1, 1, 2) * .012
        col = pal[rng.integers(5)] * rng.uniform(.78, 1.12) * (.8 + .3 * tone[int(y), int(x)])
        if rng.random() < .025:
            col = rgb(146, 116, 48)

        def shape(u, v, t=t, cup=cup, tx=tx, ty=ty):
            w = np.clip((1 - np.abs(u) ** 1.7), 0, 1) * (1 - .30 * u) * .82 * (1 + .05 * np.sin(u * 46))
            m = (np.abs(v) < w) & (np.abs(u) < 1)
            m |= (np.abs(v) < .045) & (u < -.75) & (u > -1.2)
            mid = np.exp(-(v / .05) ** 2)
            veins = np.clip(np.cos((u - np.abs(v) * .55) * 22), 0, 1) ** 10
            q = np.abs(v) / (w + .05)
            return m, .007 * np.clip(q, 0, 1) * cup * .7 - .0012 * mid - .0008 * veins + tx * u + ty * v, (.93 + .10 * (1 - q)) * (1 + .22 * mid + .10 * veins)
        stamp(H, A, None, x, y, ang, L, W, -.075 + .085 * t, shape, col)
    d = sstep(0, -.035, H - blur(H, 16))
    save(name, A * (1 - .45 * d)[..., None], H * .65, size, .50 + .25 * d, k=.35, q=88, nstep=4)


# ---------------------------------------------------------------- cloth
def cloth(name, size, col, col2, seed):
    n = 128                                                     # threads per tile
    wx, wy = fbm(seed, 2, 60, 1.8) * 1.6, fbm(seed + 1, 2, 60, 1.8) * 1.6
    u, v = (C + wx) / N * n, (R + wy) / N * n
    iu, iv = np.floor(u).astype(int) % n, np.floor(v).astype(int) % n
    fu, fv = u % 1 - .5, v % 1 - .5
    over = (iu + iv * 1) % 4 < 2                                 # 2/2 twill
    ph = lambda a: np.sqrt(np.clip(1 - (a * 2) ** 2 * .92, 0, 1))
    phase = ((iu + iv) % 4)
    along_w = np.where(over, (fu + (phase % 2) - .5) / 2, 0); along_f = np.where(~over, (fv + (phase % 2) - .5) / 2, 0)
    hw = ph(fv) * (.55 + .45 * np.cos(along_w * 3.0)); hf = ph(fu) * (.55 + .45 * np.cos(along_f * 3.0))
    t = np.where(over, hw, hf)
    rng = np.random.default_rng(seed + 2)
    th = np.where(over, rng.uniform(-1, 1, n)[iv], rng.uniform(-1, 1, n)[iu]).astype(np.float32)
    fuzz = fbm(seed + 3, 60, 500, .4)
    twist = np.where(over, np.sin((fv * 1.2 + u * 1.5) * 6.28), np.sin((fu * 1.2 + v * 1.5) * 6.28))
    wear = sstep(.3, 1.9, fbm(seed + 4, 2, 300, 1.2)); dirtm = sstep(-1, 3, fbm(seed + 5, 2, 200, 1.4))
    crease = ridge(warp(fbm(seed + 6, 2, 12, 2), wx * 8, wy * 8), .10) * sstep(0, 1, fbm(seed + 7, 2, 10, 1.6))
    A = mix(col, col2, np.where(over, .15, .75) * .5 + .25 * n01(fbm(seed + 8, 2, 90, 1.6)))
    A = A * (.72 + .30 * t + .05 * th + .04 * fuzz + .03 * twist)[..., None]
    A = mix(A, A * .7 + rgb(148, 134, 112) * .28, .28 * wear)
    A = mix(A, A * rgb(150, 138, 122), .42 * dirtm)
    h = t * .0016 + th * .00015 + twist * .00008 + fuzz * .00010 + fbm(seed + 9, 2, 12, 2) * .0030 + crease * .0008
    save(name, A, h, size, np.clip(.84 + .05 * wear + .04 * fuzz, 0, 1), k=.35, q=86, nstep=5)


for _n, _c, _c2, _s in (('cloth_red', rgb(138, 26, 26), rgb(106, 16, 20), 300), ('cloth_blue', rgb(36, 58, 112), rgb(24, 40, 84), 320),
                        ('cloth_black', rgb(40, 38, 42), rgb(26, 25, 29), 340), ('cloth_white', rgb(206, 198, 180), rgb(182, 172, 152), 360)):
    mat(_n, 1)(lambda name, size, c=_c, c2=_c2, s=_s: cloth(name, size, c, c2, s))


# ---------------------------------------------------------------- emissive / water
@mat('fire', 1, em=(6, 5, 3.6))
def fire(name, size):
    wx, wy = fbm(400, 2, 60, 2.0), fbm(401, 2, 60, 2.0)
    a = 0
    for k, (lo, am) in enumerate(((2, 1.), (4, .6), (8, .35))):
        a = a + am * ridge(warp(fbm(402 + k, lo, 60, 2.2, 1, .4), wx * 40, wy * 40), 1.1) ** 1.6
    t = np.clip((a - .25) / 1.45, 0, 1)
    A = mix(rgb(70, 8, 2), rgb(226, 74, 8), sstep(0, .5, t)); A = mix(A, rgb(255, 176, 48), sstep(.4, .8, t)); A = mix(A, rgb(255, 236, 168), sstep(.78, 1, t))
    save(name, A, t * .004, size, .9, k=.1)


@mat('window_glow', 1, em=(4, 3.4, 2.6))
def window_glow(name, size):
    """leaded diamond panes with lit antique glass"""
    n = 6
    wx, wy = fbm(420, 2, 30, 2) * 1.8, fbm(421, 2, 30, 2) * 1.8
    a, b = ((C + wx) * n * .5 + (R + wy) * n * .5) / N * 2, ((C + wx) * n * .5 - (R + wy) * n * .5) / N * 2
    a, b = a / 1, b / 1
    d = np.minimum(np.abs((a + .5) % 1 - .5), np.abs((b + .5) % 1 - .5)) / n / 1.414 * size
    # cell id must be periodic: (a,b) -> (a+n,b+n) and (a+n,b-n) are the same pane
    ia, ib = np.floor(a).astype(int), np.floor(b).astype(int)
    x, y = (ia + ib) % (2 * n), (ia - ib) % (2 * n)
    rng = np.random.default_rng(422)
    per = lambda lo, hi: rng.uniform(lo, hi, (2 * n, 2 * n)).astype(np.float32)[y, x]
    lead = sstep(.0085, .0065, d)
    glass = fbm(423, 3, 80, 1.8); bub = sstep(2.2, 3, fbm(424, 30, 200, .8))
    glow = .84 + .06 * glass + .16 * np.cos(2 * np.pi * C / N) * np.cos(2 * np.pi * R / N)
    A = mix(rgb(255, 186, 92), rgb(246, 142, 52), per(0, 1)); A = mix(A, rgb(255, 214, 142), per(0, .7))
    A = A * np.clip(glow + per(-.16, .12) - .12 * bub, .2, 1.05)[..., None]
    A = mix(A, rgb(20, 18, 17), lead)
    h = lead * .0035 * np.clip(1 - (d / .0095) ** 2, 0, 1) + glass * .0006 * (1 - lead) + per(-.01, .01) * 0
    save(name, A, h, size, mix(.14, .5, lead), lead * .8, k=.5)


@mat('rune_glow', 1, em=(3.0, 3.6, 4.6))
def rune_glow(name, size):
    """dark stone veined with blue light, gold inlaid chess-like sigils"""
    wx, wy = fbm(440, 2, 60, 2.0), fbm(441, 2, 60, 2.0)
    v = 0
    for k, lo in enumerate((2, 3, 5)):
        r = np.abs(warp(fbm(442 + k, lo, 40, 2.2), wx * 26, wy * 26))
        v = np.maximum(v, (np.exp(-(r / .045)) + .35 * np.exp(-(r / .25))) * (1 - .22 * k))
    puff = n01(fbm(446, 2, 60, 1.9))
    A = mix(rgb(8, 16, 34), rgb(20, 64, 130), puff * .7)
    A = mix(A, rgb(92, 190, 255), np.clip(v, 0, 1)); A = mix(A, rgb(226, 248, 255), sstep(.85, 1.2, v))
    g = np.exp(-np.abs(warp(fbm(447, 2, 30, 2.2), wx * 30, wy * 30)) / .05) * sstep(-.2, .8, fbm(448, 2, 12, 1.8))
    A = mix(A, rgb(255, 196, 84), np.clip(g * 1.1, 0, .95))
    save(name, A, -v * .002, size, .35, k=.2)


@mat('water', 4)
def water(name, size):
    h = fbm(460, 3, 40, 2.4) * .020 + fbm(461, 10, 120, 1.9, 1, .7) * .005
    A = mix(rgb(20, 38, 44), rgb(34, 58, 60), n01(fbm(462, 2, 60, 1.9)))
    foam = sstep(1.9, 3.0, fbm(463, 6, 300, 1.2) + h * 18)
    A = mix(A, rgb(150, 164, 160), .35 * foam)
    save(name, A, h, size, .06 + .2 * foam, k=.08, nstep=1)


def run(n):
    import traceback
    t = time.time()
    try:
        FN[n]()
    except Exception:
        traceback.print_exc()
    return n, time.time() - t


def table():
    with open(f'{OUT}/materials.txt', 'w') as f:
        f.write('# name metresPerTile normalStrength emissiveR emissiveG emissiveB   (generated by tools/textures/materials.py)\n')
        f.write('# image top = +V: load with a vertical flip. emissive is multiplied by the albedo texture\n')
        for n, (s, k, e) in TABLE.items():
            f.write(f'{n} {s:g} {k:g} {e[0]:g} {e[1]:g} {e[2]:g}\n')


if __name__ == '__main__':
    from multiprocessing import Pool
    a = sys.argv[1:]; j = 2
    if a and a[0].startswith('-j'):
        j = int(a.pop(0)[2:])
    os.makedirs(OUT, exist_ok=True); table()
    with Pool(j, maxtasksperchild=4) as p:
        for n, t in p.imap_unordered(run, a or list(FN), chunksize=1):
            print(f'{n} {t:.1f}s', flush=True)
