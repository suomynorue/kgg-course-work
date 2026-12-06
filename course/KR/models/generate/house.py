"""Дом: белёные стены, шиферная двускатная крыша, синие рамы и ставни, крыльцо, вход в подвал из траншеи."""
import numpy as np

from materials import MATERIALS
from meshgen import Mesh, UP, vec, unit

HX, HZ = 5.0, 3.5           # половины сторон дома
BASE = 0.5                  # высота цоколя
WALL = 2.8                  # высота стен
TOP = BASE + WALL           # верх стен
RIDGE = TOP + 2.0           # конек крыши
EAVE = 0.5                  # свес крыши
WIN_W, WIN_H, SILL = 1.1, 1.3, 0.9      # окно: ширина, высота, высота подоконника над цоколем
DEPTH = 0.25                # глубина проемов

mesh = Mesh()


def frame(origin, along):
    """Матрица, переводящая координаты стены (вдоль стены, вверх, наружу) в координаты дома"""
    m = np.eye(4)
    along = unit(vec(*along))
    m[:3, 0], m[:3, 1], m[:3, 2], m[:3, 3] = along, UP, np.cross(along, UP), origin
    return m


def window(u0, v0, shutters=False, boarded=False):
    """Окно в проеме; рисуется в координатах стены"""
    u1, v1 = u0 + WIN_W, v0 + WIN_H
    mesh.box('dark', (u0, v0, -DEPTH - 0.02), (u1, v1, -DEPTH), skip='xXyYz')
    # раздвинутые занавески за стеклом
    mesh.box('curtain', (u0, v0, -DEPTH + 0.02), (u0 + 0.36, v1, -DEPTH + 0.03), skip='xXyYz')
    mesh.box('curtain', (u1 - 0.36, v0, -DEPTH + 0.02), (u1, v1, -DEPTH + 0.03), skip='xXyYz')
    if not boarded:
        mesh.box('glass', (u0, v0, -0.11), (u1, v1, -0.10), skip='xXyYz')
    # рама и переплет в виде буквы Т
    bar = 0.07
    for a, b in (((u0, v0), (u1, v0 + bar)), ((u0, v1 - bar), (u1, v1)), ((u0, v0), (u0 + bar, v1)), ((u1 - bar, v0), (u1, v1)),
                 ((u0 + WIN_W / 2 - bar / 2, v0), (u0 + WIN_W / 2 + bar / 2, v0 + WIN_H * 0.68)),
                 ((u0, v0 + WIN_H * 0.68 - bar / 2), (u1, v0 + WIN_H * 0.68 + bar / 2))):
        mesh.box('blue_planks', (a[0], a[1], -0.14), (b[0], b[1], -0.07), tile=0.6)
    # отлив под окном
    mesh.box('blue_planks', (u0 - 0.06, v0 - 0.05, -0.05), (u1 + 0.06, v0, 0.07), tile=0.6)
    if shutters:
        mesh.box('blue_planks', (u0 - WIN_W / 2 - 0.02, v0, 0.0), (u0 - 0.02, v1, 0.04), tile=0.8, turn=True)
        mesh.box('blue_planks', (u1 + 0.02, v0, 0.0), (u1 + WIN_W / 2 + 0.02, v1, 0.04), tile=0.8, turn=True)
    if boarded:
        # окно без стекла заколочено досками
        for v, tilt in ((v0 + 0.25, 0.06), (v0 + 0.68, -0.04), (v0 + 1.08, 0.03)):
            mesh.quad('planks', (u0 - 0.12, v - 0.08 - tilt, 0.03), (u1 + 0.12, v - 0.08 + tilt, 0.03),
                      (u1 + 0.12, v + 0.08 + tilt, 0.03), (u0 - 0.12, v + 0.08 - tilt, 0.03), tile=0.7, normal=vec(0, 0, 1))


def walls():
    # цоколь
    mesh.box('concrete', (-HX - 0.08, -0.4, -HZ - 0.08), (HX + 0.08, BASE, HZ + 0.08), tile=1.5, skip='y')

    # южная стена: два окна со ставнями и дверь
    south = [(0.85, SILL, WIN_W, WIN_H), (4.0, 0.0, 1.0, 2.05), (7.05, SILL, WIN_W, WIN_H)]
    mesh.wall('plaster', (-HX, BASE, HZ), (1, 0, 0), 2 * HX, WALL, south, tile=2.5, depth=DEPTH)
    with mesh.at(frame((-HX, BASE, HZ), (1, 0, 0))):
        window(0.85, SILL, shutters=True)
        window(7.05, SILL, shutters=True)
        door(4.0)

    # северная стена: одно окно целое, одно заколочено
    north = [(1.5, SILL, WIN_W, WIN_H), (7.4, SILL, WIN_W, WIN_H)]
    mesh.wall('plaster', (HX, BASE, -HZ), (-1, 0, 0), 2 * HX, WALL, north, tile=2.5, depth=DEPTH)
    with mesh.at(frame((HX, BASE, -HZ), (-1, 0, 0))):
        window(1.5, SILL)
        window(7.4, SILL, boarded=True)

    # восточная стена, к ней подходит траншея
    east = [(1.0, SILL, WIN_W, WIN_H)]
    mesh.wall('plaster', (HX, BASE, HZ), (0, 0, -1), 2 * HZ, WALL, east, tile=2.5, depth=DEPTH)
    with mesh.at(frame((HX, BASE, HZ), (0, 0, -1))):
        window(1.0, SILL)

    # западная стена
    west = [(3.2, SILL, WIN_W, WIN_H)]
    mesh.wall('plaster', (-HX, BASE, -HZ), (0, 0, 1), 2 * HZ, WALL, west, tile=2.5, depth=DEPTH)
    with mesh.at(frame((-HX, BASE, -HZ), (0, 0, 1))):
        window(3.2, SILL, boarded=True)


def door(u0):
    """Дверь в проеме южной стены; рисуется в координатах стены"""
    u1, v1 = u0 + 1.0, 2.05
    mesh.box('blue_planks', (u0 + 0.05, 0.0, -0.16), (u1 - 0.05, v1 - 0.05, -0.11), tile=0.9, turn=True)
    for a, b in (((u0, 0.0), (u0 + 0.06, v1)), ((u1 - 0.06, 0.0), (u1, v1)), ((u0, v1 - 0.06), (u1, v1))):
        mesh.box('planks', (a[0], a[1], -0.2), (b[0], b[1], -0.05), tile=0.8)
    mesh.box('drone_dark', (u1 - 0.2, 0.95, -0.11), (u1 - 0.14, 1.07, -0.07))      # ручка
    # фонарь над дверью
    mesh.box('drone_dark', (u0 + 0.44, 2.22, 0.0), (u0 + 0.56, 2.30, 0.16))
    mesh.ellipsoid('lamp', (u0 + 0.5, 2.17, 0.13), (0.07, 0.09, 0.07), n=8, m=6)


def roof():
    low = TOP - EAVE * (RIDGE - TOP) / HZ   # высота края свеса
    x, z = HX + 0.4, HZ + EAVE
    for side in (1, -1):
        a, b = vec(-x * side, low, z * side), vec(x * side, low, z * side)
        c, d = vec(x * side, RIDGE, 0), vec(-x * side, RIDGE, 0)
        mesh.quad('slate', a, b, c, d, tile=2.0)
        # подшивка снизу
        down = vec(0, -0.06, 0)
        normal = -unit(np.cross(b - a, d - a))
        mesh.quad('dark_planks', a + down, b + down, c + down, d + down, tile=1.5, normal=normal)
    mesh.cyl('slate', (-x - 0.03, RIDGE + 0.01, 0), (x + 0.03, RIDGE + 0.01, 0), 0.09, n=8, tile=2.0)    # конек

    # дощатые фронтоны со слуховым окном
    for side in (1, -1):
        pts = [vec(side * HX, TOP, side * HZ), vec(side * HX, TOP, -side * HZ), vec(side * HX, RIDGE, 0)]
        mesh.poly('planks', pts, [(p[2] / 1.2, p[1] / 1.2) for p in pts], vec(side, 0, 0))
        mesh.box('dark', (side * HX - 0.02, TOP + 0.55, -0.3), (side * HX + 0.02, TOP + 1.1, 0.3))
        for z0, z1, y0, y1 in ((-0.36, 0.36, 0.49, 0.56), (-0.36, 0.36, 1.09, 1.16), (-0.36, -0.29, 0.49, 1.16), (0.29, 0.36, 0.49, 1.16)):
            mesh.box('blue_planks', (side * HX - 0.04, TOP + y0, z0), (side * HX + 0.04, TOP + y1, z1), tile=0.6)

    # кирпичная труба
    mesh.box('brick', (1.7, 4.0, -1.5), (2.3, 6.1, -0.9), tile=1.0)
    mesh.box('concrete', (1.62, 6.1, -1.58), (2.38, 6.2, -0.82), tile=1.0)


def porch():
    mesh.box('concrete', (-1.75, 0.0, HZ), (0.75, BASE - 0.02, HZ + 1.5), tile=1.5, skip='yz')
    mesh.box('concrete', (-1.45, 0.0, HZ + 1.5), (0.45, 0.25, HZ + 1.9), tile=1.5, skip='yz')
    # навес на двух столбах
    for x in (-1.6, 0.6):
        mesh.box('planks', (x - 0.05, BASE - 0.02, HZ + 1.3), (x + 0.05, 2.72, HZ + 1.4), tile=0.8, turn=True)
    a, b = vec(-1.85, 2.70, HZ + 1.6), vec(0.85, 2.70, HZ + 1.6)
    c, d = vec(0.85, 3.02, HZ), vec(-1.85, 3.02, HZ)
    mesh.quad('slate', a, b, c, d, tile=2.0)
    down = vec(0, -0.05, 0)
    mesh.quad('dark_planks', a + down, b + down, c + down, d + down, tile=1.5, normal=-unit(np.cross(b - a, d - a)))


def cellar():
    """Вход в подвал: бетонный портал в конце траншеи у восточной стены"""
    x = HX + 0.27
    mesh.wall('concrete', (x, -2.0, 1.0), (0, 0, -1), 2.0, 2.05, [(0.55, 0.2, 0.9, 1.6)], tile=1.5, depth=0.25)
    mesh.quad('concrete', (HX, 0.05, 1.0), (x, 0.05, 1.0), (x, 0.05, -1.0), (HX, 0.05, -1.0), tile=1.5, normal=UP)
    with mesh.at(frame((x, -2.0, 1.0), (0, 0, -1))):
        mesh.box('dark', (0.55, 0.2, -0.27), (1.45, 1.8, -0.25), skip='xXyYz')
        for a, b in (((0.47, 0.2), (0.57, 1.8)), ((1.43, 0.2), (1.53, 1.8)), ((0.47, 1.8), (1.53, 1.92))):
            mesh.box('dark_planks', (a[0], a[1], -0.05), (b[0], b[1], 0.05), tile=0.8)


walls()
roof()
porch()
cellar()
mesh.save('../house', MATERIALS)
