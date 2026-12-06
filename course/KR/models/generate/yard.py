"""Двор: колодец, секции шиферного забора, ворота, газовая труба, лавка, бочка, поленница, будка."""
import math

import numpy as np

from materials import MATERIALS
from meshgen import Mesh, UP, rotate, translate, unit, vec


def ring(mesh, mat, y, r0, r1, n=16, tile=1.0):
    """Плоское кольцо между радиусами r0 и r1 на высоте y"""
    for i in range(n):
        a0, a1 = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
        pts = [vec(r * math.cos(a), y, r * math.sin(a)) for r, a in ((r0, a0), (r1, a0), (r1, a1), (r0, a1))]
        mesh.poly(mat, pts, [(p[0] / tile, p[2] / tile) for p in pts], UP)


def gable_roof(mesh, x0, x1, z, y0, y1, mat='slate'):
    """Двускатная крыша с коньком вдоль X: от высоты y0 на краях до y1 на коньке"""
    for side in (1, -1):
        a, b = vec(x0 if side > 0 else x1, y0, z * side), vec(x1 if side > 0 else x0, y0, z * side)
        c, d = vec(x1 if side > 0 else x0, y1, 0), vec(x0 if side > 0 else x1, y1, 0)
        mesh.quad(mat, a, b, c, d, tile=2.0)
        down = vec(0, -0.04, 0)
        mesh.quad('dark_planks', a + down, b + down, c + down, d + down, tile=1.2, normal=-unit(np.cross(b - a, d - a)))


def well():
    mesh = Mesh()
    mesh.cyl('concrete', (0, -0.2, 0), (0, 0.85, 0), 0.6, n=16, tile=1.2, caps=False)
    mesh.cyl('concrete', (0, -0.2, 0), (0, 0.85, 0), 0.5, n=16, tile=1.2, caps=False)
    ring(mesh, 'concrete', 0.85, 0.5, 0.6, tile=1.2)
    ring(mesh, 'water', 0.3, 0.0, 0.5)
    for x in (-0.75, 0.75):     # столбы навеса
        mesh.box('planks', (x - 0.06, -0.2, -0.06), (x + 0.06, 2.2, 0.06), tile=0.8, turn=True)
    gable_roof(mesh, -1.05, 1.05, 0.7, 2.15, 2.55)
    for x in (-0.81, 0.81):     # дощатые торцы навеса
        pts = [vec(x, 2.15, 0.62), vec(x, 2.15, -0.62), vec(x, 2.5, 0)]
        mesh.poly('planks', pts, [(p[2], p[1]) for p in pts], vec(1 if x > 0 else -1, 0, 0))
    # ворот с рукояткой
    mesh.cyl('planks', (-0.69, 1.45, 0), (0.69, 1.45, 0), 0.09, n=10, tile=0.8)
    for a, b in (((0.69, 1.45, 0), (0.95, 1.45, 0)), ((0.95, 1.45, 0), (0.95, 1.18, 0)), ((0.95, 1.18, 0), (1.13, 1.18, 0))):
        mesh.cyl('rust', a, b, 0.018, n=6)
    # цепь и ведро на краю кольца
    mesh.cyl('rust', (0.2, 1.37, 0.04), (0.33, 1.1, 0.42), 0.01, n=4)
    mesh.cyl('tin', (0.33, 0.85, 0.42), (0.33, 1.11, 0.42), 0.11, 0.14, n=12, caps=False)
    ring(mesh, 'tin', 0.86, 0.0, 0.11, n=12)
    mesh.save('../well', MATERIALS)


def fence_posts(mesh, rails=(0.5, 1.4)):
    for x in (-1.25, 1.25):
        mesh.box('concrete', (x - 0.06, -0.3, -0.06), (x + 0.06, 1.9, 0.06), tile=1.2)
    for y in rails:
        mesh.box('planks', (-1.25, y, -0.07), (1.25, y + 0.07, -0.02), tile=0.8)


def fence():
    """Секция забора длиной 2,5 м: два столба, две жерди и лист шифера"""
    mesh = Mesh()
    fence_posts(mesh)
    mesh.box('slate', (-1.19, 0.1, -0.012), (1.19, 1.75, 0.012), tile=2.0)
    mesh.save('../fence', MATERIALS)

    # секция с выбитым куском листа
    mesh = Mesh()
    fence_posts(mesh, rails=(0.5,))
    pts = [vec(*p, 0) for p in ((-1.19, 0.1), (1.19, 0.1), (1.19, 0.65), (0.55, 0.9), (0.25, 1.5), (-0.3, 1.2), (-1.19, 1.75))]
    mesh.poly('slate', pts, [(p[0] / 2.0, p[1] / 2.0) for p in pts], vec(0, 0, 1))
    mesh.save('../fence_broken', MATERIALS)

    # остались только столбы и жердь
    mesh = Mesh()
    fence_posts(mesh, rails=(0.5,))
    mesh.save('../fence_frame', MATERIALS)

    # отдельный лист шифера, который лежит на земле или прислонен к столбам
    mesh = Mesh()
    mesh.box('slate', (-1.19, 0.0, -0.012), (1.19, 1.65, 0.012), tile=2.0)
    mesh.save('../slate_sheet', MATERIALS)


def gate_leaf(mesh):
    """Створка ворот: лист с рамкой; петли на оси Y, створка уходит вдоль +X"""
    mesh.box('green_metal', (0.0, 0.12, -0.012), (1.5, 1.9, 0.012), tile=1.5)
    for a, b in (((0.0, 0.12), (1.5, 0.19)), ((0.0, 1.83), (1.5, 1.9)), ((0.0, 0.12), (0.07, 1.9)),
                 ((1.43, 0.12), (1.5, 1.9)), ((0.0, 0.97), (1.5, 1.04))):
        mesh.box('green_metal', (a[0], a[1], -0.03), (b[0], b[1], 0.03), tile=1.5)


def gate():
    """Ворота шириной 3,1 м: левая створка закрыта, правая распахнута во двор и покосилась"""
    mesh = Mesh()
    for x in (-1.6, 1.6):
        mesh.box('rust', (x - 0.05, -0.3, -0.05), (x + 0.05, 2.2, 0.05), tile=1.0)
    with mesh.at(translate(-1.55, 0, 0)):
        gate_leaf(mesh)
    with mesh.at(translate(1.55, 0, 0), rotate('y', 180 - 62), rotate('z', -5)):
        gate_leaf(mesh)
    mesh.save('../gate', MATERIALS)


def gaspipe():
    """Надземный газопровод вдоль улицы: стойки, арка над воротами и отвод к дому. Координаты сцены"""
    mesh = Mesh()
    z, y, r = 13.9, 2.3, 0.035
    line = [(-20, -0.3, z), (-20, y, z), (-2.6, y, z), (-2.6, 3.7, z), (1.6, 3.7, z), (1.6, y, z), (15, y, z), (15, -0.3, z)]
    branch = [(4.4, y, z), (4.4, y, 3.68), (4.4, 1.3, 3.68)]
    for path in (line, branch):
        for a, b in zip(path, path[1:]):
            mesh.cyl('yellow_metal', a, b, r, n=8, tile=0.5)
            mesh.ellipsoid('yellow_metal', b, (r * 1.15,) * 3, n=8, m=6, tile=0.5)     # колено
    for x in (-14.5, -8.5, 7.5, 11.5):      # стойки вдоль улицы
        mesh.cyl('yellow_metal', (x, -0.3, z), (x, y - r, z), 0.025, n=6, tile=0.5)
    mesh.cyl('yellow_metal', (4.4, -0.3, 9.0), (4.4, y - r, 9.0), 0.025, n=6, tile=0.5)
    mesh.box('yellow_metal', (4.22, 1.0, 3.52), (4.58, 1.3, 3.74), tile=0.5)    # шкаф с краном у стены
    mesh.save('../gaspipe', MATERIALS)


def bench():
    mesh = Mesh()
    for x in (-0.6, 0.6):
        mesh.cyl('bark', (x, -0.2, 0), (x, 0.45, 0), 0.09, n=8, tile=0.6)
    mesh.box('planks', (-0.85, 0.45, -0.17), (0.85, 0.5, 0.17), tile=0.8)
    mesh.save('../bench', MATERIALS)


def barrel():
    mesh = Mesh()
    mesh.cyl('rust', (0, 0, 0), (0, 0.9, 0), 0.3, n=16, tile=0.9, caps=False)
    for y in (0.3, 0.6, 0.89):      # ребра жесткости
        mesh.cyl('rust', (0, y - 0.012, 0), (0, y + 0.012, 0), 0.312, n=16, tile=0.9, caps=False)
    ring(mesh, 'water', 0.8, 0.0, 0.3)
    mesh.save('../barrel', MATERIALS)


def woodpile():
    """Поленница: колотые чурки в четыре ряда"""
    mesh = Mesh()
    rng = np.random.default_rng(7)
    for row in range(4):
        for i in range(8 - row % 2):
            r = rng.uniform(0.075, 0.1)
            x = -0.75 + i * 0.2 + (0.1 if row % 2 else 0.0)
            y = 0.09 + row * 0.165
            mesh.cyl('bark', (x, y, -0.25), (x, y, 0.25 + rng.uniform(-0.04, 0.04)), r, n=7, tile=0.6, caps=False)
            for z in (-0.25, 0.25):
                ring_at = vec(x, y, z)
                pts = [ring_at + vec(r * math.cos(a), r * math.sin(a), 0) for a in np.linspace(0, 2 * math.pi, 7, endpoint=False)]
                mesh.poly('planks', pts, [(p[0] * 2, p[1] * 2) for p in pts], vec(0, 0, 1 if z > 0 else -1))
    mesh.save('../woodpile', MATERIALS)


def kennel():
    mesh = Mesh()
    mesh.box('planks', (-0.45, 0.0, -0.4), (0.45, 0.55, 0.4), tile=0.8, skip='y')
    gable_roof(mesh, -0.55, 0.55, 0.5, 0.5, 0.82)
    for x in (-0.45, 0.45):
        pts = [vec(x, 0.55, 0.4), vec(x, 0.55, -0.4), vec(x, 0.8, 0)]
        mesh.poly('planks', pts, [(p[2], p[1]) for p in pts], vec(1 if x > 0 else -1, 0, 0))
    with mesh.at(translate(0.455, 0.27, 0), rotate('z', -90)):
        ring(mesh, 'dark', 0.0, 0.0, 0.17, n=12)       # лаз
    mesh.save('../kennel', MATERIALS)


well()
fence()
gate()
gaspipe()
bench()
barrel()
woodpile()
kennel()
