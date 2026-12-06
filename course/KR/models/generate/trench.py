"""Траншея: обшивка стенок досками, блиндаж с накатом из бревен, ящик, мешки с землей.
А также дальние объекты: столб, противотанковый еж и террикон."""
import math

import numpy as np

from materials import MATERIALS
from meshgen import Mesh, rotate, translate, vec


def sandbag(mesh, x, y, z, turn=0.0):
    with mesh.at(translate(x, y, z), rotate('y', turn)):
        mesh.ellipsoid('sack', (0, 0, 0), (0.3, 0.11, 0.19), n=8, m=6, tile=0.5)


def revetment():
    """Щит обшивки длиной 3 м: доски прижаты к стенке кольями. Стенка в плоскости z = 0, траншея со стороны +Z"""
    mesh = Mesh()
    for i in range(5):
        y = 0.05 + i * 0.31
        mesh.box('dark_planks', (-1.5, y, -0.04), (1.5, y + 0.28, 0.0), tile=1.2)
    for x in (-1.2, 0.0, 1.2):
        mesh.cyl('bark', (x, -0.25, 0.05), (x, 1.78, 0.05), 0.05, n=6, tile=0.6)
    mesh.save('../revetment', MATERIALS)


def blindage():
    """Перекрытый участок траншеи длиной 6 м. Ось траншеи вдоль X, начало координат на уровне земли"""
    mesh = Mesh()
    rng = np.random.default_rng(3)
    for i in range(23):     # накат: бревна поперек траншеи
        x = -2.95 + i * 0.265
        mesh.cyl('bark', (x, 0.14, -1.95 + rng.uniform(-0.15, 0.1)), (x, 0.14, 1.95 + rng.uniform(-0.1, 0.15)),
                 0.13, n=8, tile=0.8)
    mesh.cyl('bark', (-3.1, 0.42, -2.1), (-3.1, 0.42, 2.1), 0.16, n=8, tile=0.8)        # бревно над входом
    mesh.ellipsoid('soil', (0.25, 0.2, 0), (3.0, 0.8, 2.35), n=18, m=6, tile=2.0, lowest=0.0)   # земляная обсыпка

    # мешки с землей по обе стороны от входа
    for side in (-1, 1):
        for layer, count in enumerate((3, 2, 1)):
            for k in range(count):
                sandbag(mesh, -3.45, 0.11 + layer * 0.2, side * (0.95 + 0.3 * layer + 0.58 * k), 90 + rng.uniform(-8, 8))
    for k in range(5):
        sandbag(mesh, -2.4 + k * 0.6, 0.4, -2.25, rng.uniform(-8, 8))

    # труба печки
    mesh.cyl('rust', (1.3, 0.6, 0.7), (1.34, 1.75, 0.72), 0.06, n=8, tile=0.6)
    mesh.cyl('rust', (1.34, 1.75, 0.72), (1.34, 1.9, 0.72), 0.11, 0.0, n=8, tile=0.6)
    mesh.save('../blindage', MATERIALS)


def crate():
    mesh = Mesh()
    mesh.box('dark_planks', (-0.45, 0.0, -0.2), (0.45, 0.34, 0.2), tile=0.9)
    for x in (-0.3, 0.3):
        mesh.box('planks', (x - 0.04, 0.0, -0.215), (x + 0.04, 0.36, 0.215), tile=0.9)
    mesh.save('../crate', MATERIALS)


def pole():
    """Бетонный столб с траверсой; провода оборваны, остался один обрывок"""
    mesh = Mesh()
    mesh.cyl('concrete', (0, -0.5, 0), (0, 8.5, 0), 0.14, 0.09, n=6, tile=1.2)
    mesh.box('rust', (-0.9, 7.9, -0.04), (0.9, 7.98, 0.04), tile=1.0)
    for x in (-0.8, -0.35, 0.35, 0.8):
        mesh.cyl('curtain', (x, 7.98, 0), (x, 8.12, 0), 0.035, n=8)
    wire = [(0.8, 8.1, 0), (0.86, 6.6, 0.1), (0.97, 5.1, 0.16), (1.02, 3.9, 0.1), (1.12, 3.2, 0.2)]
    for a, b in zip(wire, wire[1:]):
        mesh.cyl('drone_dark', a, b, 0.009, n=4, caps=False)
    mesh.save('../pole', MATERIALS)


def hedgehog():
    """Противотанковый еж: три балки под прямым углом друг к другу, стоит на трех концах"""
    mesh = Mesh()
    half, w = 0.8, 0.06
    with mesh.at(translate(0, half / math.sqrt(3) + 0.02, 0), rotate('x', 35.26), rotate('z', 45)):
        mesh.box('rust', (-half, -w, -w), (half, w, w), tile=0.8)
        mesh.box('rust', (-w, -half, -w), (w, half, w), tile=0.8)
        mesh.box('rust', (-w, -w, -half), (w, w, half), tile=0.8)
    mesh.save('../hedgehog', MATERIALS)


def terricon():
    """Террикон: конус пустой породы с неровными склонами и срезанной вершиной"""
    mesh = Mesh()
    height, base, top, n, m = 75.0, 160.0, 12.0, 40, 10

    def point(i, j):
        a, t = 2 * math.pi * i / n, j / m
        r = top + (base - top) * (1 - t) ** 1.25
        r *= 1 + (0.07 * math.sin(3 * a + 1.0) + 0.04 * math.sin(7 * a) + 0.03 * math.sin(13 * a + 2.0)) * (1 - t)
        return vec(r * math.cos(a), height * t, r * math.sin(a))

    for j in range(m):
        for i in range(n):
            pts = [point(i, j), point(i + 1, j), point(i + 1, j + 1), point(i, j + 1)]
            normal = np.cross(pts[3] - pts[0], pts[1] - pts[0])
            mesh.poly('waste_rock', pts, [((i + di) * 4.0, (j + dj) * 2.0) for di, dj in ((0, 0), (1, 0), (1, 1), (0, 1))],
                      normal / np.linalg.norm(normal))
    pts = [point(i, m) for i in range(n)]
    mesh.poly('waste_rock', pts, [(p[0] / 20, p[2] / 20) for p in pts], vec(0, 1, 0))
    mesh.save('../terricon', MATERIALS)


revetment()
blindage()
crate()
pole()
hedgehog()
terricon()
