"""Periodic noise, layouts and PBR export helpers for Chess Souls textures.
Everything is periodic on an N x N tile, heights are in METRES so that normals are physically scaled."""
import os
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.spatial import cKDTree

N = 1024
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'assets', 'textures')
R, C = np.meshgrid(np.arange(N, dtype=np.float32), np.arange(N, dtype=np.float32), indexing='ij')
_fy = np.fft.fftfreq(N, 1 / N)[:, None]
_fx = np.fft.rfftfreq(N, 1 / N)[None, :]


def sstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    if np.ndim(t) == 2 and any(np.ndim(q) in (1, 3) for q in (a, b)):
        t = t[..., None]
    return a * (1 - t) + b * t


def rgb(*c):
    """sRGB 0..255 colour -> float 0..1 (all colour mixing is done in sRGB space)."""
    return np.array(c, np.float32) / 255


def fbm(seed, lo=2, hi=400, beta=1.8, sx=1.0, sy=1.0):
    """Spectral periodic noise, zero mean, unit std. lo/hi: cycles per tile; beta: spectral slope (amplitude ~ f^-beta/2 per octave
    equal energy at 2.0). sx or sy < 1 stretches the features along that axis by 1/s."""
    rng = np.random.default_rng(seed)
    w = np.fft.rfft2(rng.standard_normal((N, N)))
    f = np.sqrt((_fx / sx) ** 2 + (_fy / sy) ** 2)
    a = np.where(f > 0, np.maximum(f, 1e-3) ** (-beta), 0)
    a = a * (1 - np.exp(-(f / lo) ** 4)) * np.exp(-(f / hi) ** 2)
    n = np.fft.irfft2(w * a, s=(N, N)).astype(np.float32)
    return (n - n.mean()) / (n.std() + 1e-9)


def n01(n, k=2.2):
    return np.clip(n / (2 * k) + .5, 0, 1)


def ridge(n, w=1.0):
    """1 on the zero line of n, falling off over w."""
    return np.clip(1 - np.abs(n) / w, 0, 1)


def warp(img, dx, dy, order=1):
    """dx, dy in pixels."""
    if img.ndim == 3:
        return np.stack([warp(img[..., i], dx, dy, order) for i in range(img.shape[2])], -1)
    return map_coordinates(img, [R + dy, C + dx], order=order, mode='grid-wrap')


def blur(a, s):
    return gaussian_filter(a, s, mode='wrap')


def scatter(seed, n, relax=2):
    """n periodic points in [0,1)^2, relaxed towards an even distribution."""
    rng = np.random.default_rng(seed)
    p = rng.random((n, 2))
    q = rng.random((60000, 2))
    for _ in range(relax):
        _, i = cKDTree(p, boxsize=1).query(q)
        d = q - p[i]
        d -= np.round(d)
        c = np.maximum(np.bincount(i, minlength=n), 1)
        p = p + np.stack([np.bincount(i, d[:, k], n) / c for k in (0, 1)], 1)
        p %= 1
    return p


def worley(p, dx=0, dy=0, k=2):
    """p: points as (row, col) in 0..1. Returns distances (tile units), ids."""
    q = np.stack([((R + dy) / N % 1).ravel(), ((C + dx) / N % 1).ravel()], 1).astype(np.float64)
    q[q >= 1] = 0
    d, i = cKDTree(p, boxsize=1).query(q, k=k)
    return d.reshape(N, N, k).astype(np.float32), i.reshape(N, N, k)


def edge_dist(p, dx=0, dy=0):
    """true distance to the voronoi edge (tile units) and the cell id"""
    q = np.stack([((R + dy) / N % 1), ((C + dx) / N % 1)], -1)
    d, i = worley(p, dx, dy, 4)
    a = p[i[..., 0]] - q
    a -= np.round(a)
    best = np.full((N, N), 9., np.float32)
    for k in (1, 2, 3):
        b = p[i[..., k]] - q
        b -= np.round(b)
        ab = b - a
        l = np.sqrt((ab ** 2).sum(-1)) + 1e-9
        best = np.minimum(best, ((a + b) / 2 * ab).sum(-1) / l)
    return best.astype(np.float32), i[..., 0]


def cracks(seed, cells=9, width=1.2, cover=.35, wob=14):
    """Thin branching cracks: warped voronoi edges, only where a mask allows, variable width. 0..1"""
    e, _ = edge_dist(scatter(seed, cells, 0), fbm(seed + 1, 3, 200, 1.7) * wob, fbm(seed + 2, 3, 200, 1.7) * wob)
    m = fbm(seed + 3, 2, 14, 1.5)
    t = np.quantile(m, 1 - cover)
    m = sstep(t - .1, t + .7, m)
    w = width * (.35 + m) / N
    return np.clip(1 - e / (w + 1e-9), 0, 1) * (m > .02)


class Blocks:
    """Running-bond layout with individually sized blocks; size = tile size in metres."""

    def __init__(s, seed, size, rows, wmin, wmax, row_var=.12, wob=.006, wob_lo=4, rnd=.02, offset=True):
        rng = np.random.default_rng(seed)
        px = size / N
        wx = fbm(seed + 11, wob_lo, 60, 1.6) * wob + fbm(seed + 13, 30, 300, 1.2) * wob * .25
        wy = fbm(seed + 12, wob_lo, 60, 1.6) * wob + fbm(seed + 14, 30, 300, 1.2) * wob * .25
        x, y = (C * px + wx) % size, (R * px + wy) % size
        h = 1 + rng.uniform(-row_var, row_var, rows)
        ye = np.concatenate([[0], np.cumsum(h / h.sum() * size)])
        ri = np.clip(np.searchsorted(ye, y, 'right') - 1, 0, rows - 1)
        s.id = np.zeros((N, N), np.int32)
        cx = np.zeros((N, N), np.float32); hw = cx.copy()
        base = 0
        for r in range(rows):
            w = []
            while sum(w) < size - wmin * .5:
                w.append(rng.uniform(wmin, wmax))
            w = np.array(w) * size / sum(w)
            off = rng.uniform(0, size) if offset else 0
            e = np.concatenate([[0], np.cumsum(w)])
            m = ri == r
            xx = (x[m] - off) % size
            k = np.clip(np.searchsorted(e, xx, 'right') - 1, 0, len(w) - 1)
            s.id[m] = base + k
            cx[m] = xx - (e[k] + e[k + 1]) / 2
            hw[m] = w[k] / 2
            base += len(w)
        s.n = base
        s.rng = rng
        s.hw, s.hh = hw, ((ye[1:] - ye[:-1]) / 2)[ri].astype(np.float32)
        s.lx, s.ly = cx, (y - ((ye[1:] + ye[:-1]) / 2)[ri]).astype(np.float32)
        r = rnd * (1 + .8 * s.per(-1, 1))
        qx, qy = np.abs(s.lx) - s.hw + r, np.abs(s.ly) - s.hh + r
        s.sd = -(np.sqrt(np.maximum(qx, 0) ** 2 + np.maximum(qy, 0) ** 2) + np.minimum(np.maximum(qx, qy), 0) - r)

    def per(s, a, b):
        return s.rng.uniform(a, b, s.n).astype(np.float32)[s.id]

    def shuffle(s, noise):
        """the same noise but with an individual offset per block, so features do not continue across joints"""
        ox, oy = s.rng.integers(0, N, s.n)[s.id], s.rng.integers(0, N, s.n)[s.id]
        return noise[(R.astype(int) + oy) % N, (C.astype(int) + ox) % N]


def normal(h, size, strength=1.0):
    px = size / N
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / (2 * px) * strength
    gr = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / (2 * px) * strength
    l = 1 / np.sqrt(gx * gx + gr * gr + 1)
    return np.stack([-gx * l, gr * l, l], -1)     # OpenGL: +Y is up in the image


def ao(h, size, k=1.0):
    px = size / N
    o = 0
    for s in (2, 5, 12, 30):
        o = o + np.maximum(blur(h, s) - h, 0) / (s * px)
    return np.exp(-k * 1.6 * o)


SCALE = {}


def save(name, albedo, h, size, rough, metal=0.0, aomul=None, k=1.0, nstep=3, q=90, strength=1.0):
    """albedo: sRGB 0..1, h: height in metres"""
    os.makedirs(OUT, exist_ok=True)
    a = np.clip(albedo, 0, 1) * 255
    a = a + np.random.default_rng(0).uniform(-.5, .5, a.shape)
    Image.fromarray(np.clip(a + .5, 0, 255).astype(np.uint8)).save(f'{OUT}/{name}_albedo.jpg', quality=q, subsampling=0 if q > 90 else 2)
    n = normal(h.astype(np.float32), size, strength)
    v = n * 127 + 128
    v[..., :2] = 128 + np.round((v[..., :2] - 128) / nstep) * nstep
    v[..., 2] = np.round(v[..., 2] / (2 * nstep)) * 2 * nstep if nstep > 1 else v[..., 2]
    Image.fromarray(np.clip(np.round(v), 0, 255).astype(np.uint8)).save(f'{OUT}/{name}_normal.png', optimize=False, compress_level=9)
    o = ao(h, size, k)
    if aomul is not None:
        o = o * aomul
    f = lambda x: np.broadcast_to(np.asarray(x, np.float32), (N, N))
    orm = np.stack([o, np.clip(f(rough), .04, 1), f(metal)], -1)
    Image.fromarray((np.clip(orm, 0, 1) * 255 + .5).astype(np.uint8)).save(f'{OUT}/{name}_orm.jpg', quality=88, subsampling=0)
