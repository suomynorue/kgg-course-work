"""Деревья поздней осенью, без листьев: тополь, акация, абрикос, орех, сломанное дерево и куст.

Дерево строится рекурсивно: ветка состоит из отрезков-конусов, от нее отходят ветки следующего уровня.
Виды отличаются только набором параметров.
"""
import math

import numpy as np

from materials import MATERIALS
from meshgen import Mesh, UP, vec, unit

# Параметры по уровням: 0 - ствол, 1 - крупные ветви, 2 - ветки, 3 - прутья
#   length  - длина ствола; shrink - во сколько раз ветка короче той, от которой растет
#   radius  - радиус ствола у земли; thin - во сколько раз ветка тоньше
#   steps   - число отрезков ветки; taper - какая доля толщины теряется к концу
#   bare    - доля длины без боковых веток; count - боковых веток на один отрезок
#   angle   - угол отхода боковой ветки, градусы (от и до)
#   bend    - случайный изгиб; lift - насколько ветка тянется вверх
KINDS = {
    'poplar': dict(length=15.0, radius=0.27, levels=3, shrink=(0.30, 0.30, 0.32), thin=(0.30, 0.38, 0.5),
                   steps=(10, 5, 3, 1), taper=(0.8, 0.8, 0.8, 0.9), bare=(0.12, 0.25, 0.3),
                   count=(2.6, 1.6, 1.0), angle=((16, 30), (18, 35), (20, 40)), bend=0.035, lift=(0.5, 0.45, 0.3, 0.2)),
    'acacia': dict(length=4.2, radius=0.23, levels=4, shrink=(1.15, 0.55, 0.5, 0.45), thin=(0.62, 0.5, 0.5, 0.5),
                   steps=(4, 5, 4, 3, 1), taper=(0.25, 0.7, 0.75, 0.8, 0.9), bare=(0.76, 0.3, 0.3, 0.3),
                   count=(3.6, 1.2, 1.2, 0.9), angle=((18, 42), (25, 60), (25, 60), (25, 60)),
                   bend=0.16, lift=(0.5, 0.16, 0.1, 0.05, 0.0)),
    'apricot': dict(length=1.3, radius=0.13, levels=4, shrink=(1.7, 0.6, 0.5, 0.45), thin=(0.6, 0.5, 0.5, 0.5),
                    steps=(2, 5, 4, 3, 1), taper=(0.15, 0.7, 0.75, 0.8, 0.9), bare=(0.51, 0.25, 0.2, 0.2),
                    count=(4.4, 1.4, 1.4, 1.0), angle=((35, 60), (25, 55), (25, 60), (25, 60)),
                    bend=0.13, lift=(0.5, 0.2, 0.12, 0.05, 0.0)),
    'walnut': dict(length=2.6, radius=0.30, levels=4, shrink=(1.9, 0.55, 0.5, 0.45), thin=(0.58, 0.5, 0.5, 0.5),
                   steps=(3, 6, 4, 3, 1), taper=(0.2, 0.7, 0.75, 0.8, 0.9), bare=(0.67, 0.3, 0.25, 0.2),
                   count=(4.5, 1.3, 1.3, 1.0), angle=((30, 55), (25, 55), (25, 60), (25, 60)),
                   bend=0.10, lift=(0.5, 0.14, 0.1, 0.05, 0.0)),
    'bush': dict(length=0.15, radius=0.035, levels=3, shrink=(10.0, 0.5, 0.45), thin=(0.75, 0.55, 0.6),
                 steps=(1, 5, 3, 1), taper=(0.0, 0.7, 0.8, 0.9), bare=(0.0, 0.25, 0.2),
                 count=(8.0, 1.3, 1.0), angle=((12, 50), (25, 60), (25, 60)), bend=0.14, lift=(0.5, 0.12, 0.05, 0.0)),
}


def sides(radius):
    """Чем тоньше ветка, тем меньше граней"""
    return 8 if radius > 0.12 else 6 if radius > 0.045 else 4 if radius > 0.018 else 3


def turned(direction, degrees, rng):
    """Направление, отклоненное на заданный угол в случайную сторону"""
    side = unit(np.cross(direction, UP if abs(direction[1]) < 0.95 else vec(1, 0, 0)))
    other = np.cross(direction, side)
    phi = rng.uniform(0, 2 * math.pi)
    axis = side * math.cos(phi) + other * math.sin(phi)
    a = math.radians(degrees)
    return unit(direction * math.cos(a) + axis * math.sin(a))


def branch(mesh, rng, start, direction, length, radius, level, p):
    pos = np.asarray(start, dtype=float)
    steps = p['steps'][level]
    for i in range(steps):
        direction = unit(direction + rng.normal(0, p['bend'], 3) + UP * p['lift'][level] * 0.3)
        end = pos + direction * length / steps
        r0 = radius * (1 - p['taper'][level] * i / steps)
        r1 = radius * (1 - p['taper'][level] * (i + 1) / steps)
        mesh.cyl('bark', pos, end, r0, r1, n=sides(r0), tile=0.9, caps=False)

        if level < p['levels'] and (i + 1) / steps > p['bare'][level]:
            count = p['count'][level]
            for _ in range(int(count) + (rng.random() < count % 1)):
                child = turned(direction, rng.uniform(*p['angle'][level]), rng)
                origin = pos + (end - pos) * rng.uniform(0.2, 1.0)
                branch(mesh, rng, origin, child, length * p['shrink'][level] * rng.uniform(0.7, 1.1),
                       max(r1 * p['thin'][level], 0.012), level + 1, p)
        pos = end


def tree(name, kind, seed):
    mesh = Mesh()
    rng = np.random.default_rng(seed)
    p = KINDS[kind]
    # ствол начинается ниже земли, чтобы на склоне под ним не было просвета
    branch(mesh, rng, vec(0, -0.4, 0), UP, p['length'] + 0.4, p['radius'], 0, p)
    mesh.save('../' + name, MATERIALS)


def broken(name, seed):
    """Ствол, переломленный на высоте, с расщепленной верхушкой и упавшей кроной рядом"""
    mesh = Mesh()
    rng = np.random.default_rng(seed)
    top = vec(0.25, 3.6, 0.1)
    mesh.cyl('bark', (0, -0.4, 0), (0.1, 1.6, 0.03), 0.27, 0.24, n=8, tile=0.9, caps=False)
    mesh.cyl('bark', (0.1, 1.6, 0.03), top, 0.24, 0.21, n=8, tile=0.9, caps=False)
    for _ in range(7):      # щепа на изломе
        base = top + vec(rng.uniform(-0.14, 0.14), -0.05, rng.uniform(-0.14, 0.14))
        tip = base + turned(UP, rng.uniform(0, 22), rng) * rng.uniform(0.3, 0.9)
        mesh.cyl('planks', base, tip, 0.06, 0.0, n=4, tile=0.6, caps=False)
    for height, length in ((2.2, 1.6), (3.0, 1.1)):     # обломанные сучья
        d = turned(UP, rng.uniform(50, 75), rng)
        mesh.cyl('bark', (0.12, height, 0.04), vec(0.12, height, 0.04) + d * length, 0.08, 0.05, n=6, tile=0.9)
    # упавшая верхняя часть лежит на земле
    p = dict(KINDS['acacia'], levels=3)
    lying = unit(vec(1.0, 0.07, 0.35))
    mesh.cyl('bark', (0.9, 0.22, 0.3), vec(0.9, 0.22, 0.3) + lying * 2.5, 0.2, 0.17, n=8, tile=0.9)
    branch(mesh, rng, vec(0.9, 0.22, 0.3) + lying * 2.5, lying, 3.2, 0.16, 1, dict(p, lift=(0.5, 0.02, 0.05, 0.05, 0.0)))
    mesh.save('../' + name, MATERIALS)


tree('tree_poplar1', 'poplar', 11)
tree('tree_poplar2', 'poplar', 12)
tree('tree_acacia1', 'acacia', 21)
tree('tree_acacia2', 'acacia', 25)
tree('tree_apricot', 'apricot', 31)
tree('tree_walnut', 'walnut', 41)
tree('bush1', 'bush', 51)
tree('bush2', 'bush', 52)
broken('tree_broken', 61)
