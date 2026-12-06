"""Построение моделей из простых фигур и запись в файлы Wavefront obj/mtl.

Оси: X - вправо (восток), Y - вверх, Z - на зрителя (юг). Единица длины - метр.
Текстурные координаты считаются в метрах, деленных на размер плитки текстуры (tile),
поэтому рисунок текстуры на всех объектах имеет настоящий масштаб.
"""
import math
import os
from contextlib import contextmanager

import numpy as np

UP = np.array([0.0, 1.0, 0.0])


def vec(*p):
    return np.array(p, dtype=float)


def unit(v):
    n = np.linalg.norm(v)
    return v / n if n > 1e-9 else v


def translate(x, y, z):
    m = np.eye(4)
    m[:3, 3] = (x, y, z)
    return m


def scale(x, y, z):
    return np.diag([x, y, z, 1.0])


def rotate(axis, degrees):
    """Поворот вокруг оси 'x', 'y' или 'z'"""
    a = math.radians(degrees)
    c, s = math.cos(a), math.sin(a)
    m = np.eye(4)
    if axis == 'x':
        m[1:3, 1:3] = [[c, -s], [s, c]]
    elif axis == 'y':
        m[0, 0], m[0, 2], m[2, 0], m[2, 2] = c, s, -s, c
    else:
        m[0:2, 0:2] = [[c, -s], [s, c]]
    return m


class Mesh:
    def __init__(self):
        self.v, self.vt, self.vn = [], [], []
        self.cache = ({}, {}, {})   # повторяющиеся координаты записываются в файл один раз
        self.faces = {}             # материал -> список граней из троек индексов (v, vt, vn)
        self.matrix = np.eye(4)     # преобразование, которое применяется к добавляемым вершинам

    @contextmanager
    def at(self, *matrices):
        """Все, что добавлено внутри блока, преобразуется матрицами (первая применяется последней)"""
        old = self.matrix
        for m in matrices:
            self.matrix = self.matrix @ m
        yield
        self.matrix = old

    def _index(self, kind, value):
        store, cache = (self.v, self.vt, self.vn)[kind], self.cache[kind]
        key = tuple(round(float(x), 4) for x in value)
        if key not in cache:
            store.append(key)
            cache[key] = len(store)     # индексы в obj начинаются с 1
        return cache[key]

    def _corner(self, p, uv, n):
        p = self.matrix @ np.append(p, 1.0)
        n = unit(self.matrix[:3, :3] @ n)
        return (self._index(0, p[:3]), self._index(1, uv), self._index(2, n))

    def poly(self, mat, points, uvs, normals):
        """Грань: normals - одна нормаль на всю грань или по нормали на вершину"""
        if isinstance(normals, np.ndarray) and normals.ndim == 1:
            normals = [normals] * len(points)
        self.faces.setdefault(mat, []).append([self._corner(p, uv, n) for p, uv, n in zip(points, uvs, normals)])

    def quad(self, mat, a, b, c, d, tile=1.0, turn=False, normal=None):
        """Четырехугольник a-b-c-d; сторона ab идет вдоль оси U текстуры (при turn - вдоль V)"""
        a, b, c, d = (np.asarray(p, dtype=float) for p in (a, b, c, d))
        if normal is None:
            normal = unit(np.cross(b - a, d - a))
        w, h = np.linalg.norm(b - a) / tile, np.linalg.norm(d - a) / tile
        uvs = [(0, 0), (w, 0), (w, h), (0, h)]
        if turn:
            uvs = [(v, u) for u, v in uvs]
        self.poly(mat, [a, b, c, d], uvs, normal)

    def box(self, mat, lo, hi, tile=1.0, turn=False, skip=''):
        """Прямоугольный брусок от угла lo до угла hi; skip - какие грани не строить: буквы из 'xXyYzZ'"""
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        sides = {
            'Z': ((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), (0, 0, 1)),
            'z': ((x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0), (0, 0, -1)),
            'X': ((x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (1, 0, 0)),
            'x': ((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0), (-1, 0, 0)),
            'Y': ((x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0), (0, 1, 0)),
            'y': ((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), (0, -1, 0)),
        }
        for key, (a, b, c, d, n) in sides.items():
            if key not in skip:
                self.quad(mat, a, b, c, d, tile, turn, vec(*n))

    def cyl(self, mat, p0, p1, r0, r1=None, n=8, tile=1.0, caps=True):
        """Цилиндр или усеченный конус от точки p0 до точки p1 с радиусами r0 и r1"""
        p0, p1 = np.asarray(p0, dtype=float), np.asarray(p1, dtype=float)
        r1 = r0 if r1 is None else r1
        axis = unit(p1 - p0)
        length = np.linalg.norm(p1 - p0)
        # два направления, перпендикулярных оси
        side = unit(np.cross(axis, UP if abs(axis[1]) < 0.99 else vec(1, 0, 0)))
        other = np.cross(axis, side)
        around = max(1, round(2 * math.pi * max(r0, r1) / tile))     # сколько раз текстура повторится по окружности
        ring = []
        for i in range(n + 1):
            a = 2 * math.pi * i / n
            direction = side * math.cos(a) + other * math.sin(a)
            ring.append((direction, around * i / n))
        for (d0, u0), (d1, u1) in zip(ring, ring[1:]):
            pts = [p0 + d0 * r0, p0 + d1 * r0, p1 + d1 * r1, p1 + d0 * r1]
            uvs = [(u0, 0), (u1, 0), (u1, length / tile), (u0, length / tile)]
            self.poly(mat, pts, uvs, [d0, d1, d1, d0])
        if caps:
            for centre, radius, normal in ((p0, r0, -axis), (p1, r1, axis)):
                if radius > 1e-6:
                    pts = [centre + d * radius for d, _ in ring[:-1]]
                    uvs = [((d @ side) * radius / tile, (d @ other) * radius / tile) for d, _ in ring[:-1]]
                    self.poly(mat, pts, uvs, normal)

    def ellipsoid(self, mat, centre, radii, n=12, m=8, tile=1.0, lowest=-90.0):
        """Эллипсоид; lowest - с какой широты (в градусах) начинать: 0 дает верхнюю половину"""
        centre, radii = np.asarray(centre, dtype=float), np.asarray(radii, dtype=float)

        def point(i, j):
            lat = math.radians(lowest + (90.0 - lowest) * j / m)
            lon = 2 * math.pi * i / n
            d = vec(math.cos(lat) * math.cos(lon), math.sin(lat), math.cos(lat) * math.sin(lon))
            p = centre + d * radii
            return p, (lon * max(radii[0], radii[2]) / tile, lat * radii[1] / tile), unit(d / radii)

        for j in range(m):
            for i in range(n):
                corners = [point(i, j), point(i + 1, j), point(i + 1, j + 1), point(i, j + 1)]
                self.poly(mat, [c[0] for c in corners], [c[1] for c in corners], [c[2] for c in corners])

    def wall(self, mat, origin, along, length, height, openings=(), tile=1.0, depth=0.25):
        """Стена с проемами. origin - нижний левый угол при взгляде снаружи, along - направление вправо.
        openings - список (u0, v0, ширина, высота); откосы проемов уходят внутрь на depth"""
        origin, along = np.asarray(origin, dtype=float), unit(np.asarray(along, dtype=float))
        normal = np.cross(along, UP)
        us = sorted({0.0, length} | {o[0] for o in openings} | {o[0] + o[2] for o in openings})
        vs = sorted({0.0, height} | {o[1] for o in openings} | {o[1] + o[3] for o in openings})

        def point(u, v, inside=0.0):
            return origin + along * u + UP * v - normal * inside

        for u0, u1 in zip(us, us[1:]):
            for v0, v1 in zip(vs, vs[1:]):
                cu, cv = (u0 + u1) / 2, (v0 + v1) / 2
                if any(o[0] < cu < o[0] + o[2] and o[1] < cv < o[1] + o[3] for o in openings):
                    continue
                uvs = [(u0 / tile, v0 / tile), (u1 / tile, v0 / tile), (u1 / tile, v1 / tile), (u0 / tile, v1 / tile)]
                self.poly(mat, [point(u0, v0), point(u1, v0), point(u1, v1), point(u0, v1)], uvs, normal)
        for u0, v0, w, h in openings:
            u1, v1 = u0 + w, v0 + h
            self.quad(mat, point(u0, v0), point(u0, v0, depth), point(u0, v1, depth), point(u0, v1), tile, normal=along)
            self.quad(mat, point(u1, v0, depth), point(u1, v0), point(u1, v1), point(u1, v1, depth), tile, normal=-along)
            self.quad(mat, point(u0, v0), point(u1, v0), point(u1, v0, depth), point(u0, v0, depth), tile, normal=UP)
            self.quad(mat, point(u0, v1, depth), point(u1, v1, depth), point(u1, v1), point(u0, v1), tile, normal=-UP)

    def save(self, path, materials):
        """Записать path.obj и path.mtl; materials - словарь свойств всех материалов"""
        name = os.path.basename(path)
        with open(path + '.obj', 'w', encoding='utf-8', newline='\n') as f:
            f.write('mtllib %s.mtl\n' % name)
            f.writelines('v %g %g %g\n' % p for p in self.v)
            f.writelines('vt %g %g\n' % p for p in self.vt)
            f.writelines('vn %g %g %g\n' % p for p in self.vn)
            for mat, faces in self.faces.items():
                f.write('usemtl %s\n' % mat)
                for face in faces:
                    f.write('f ' + ' '.join('%d/%d/%d' % c for c in face) + '\n')
        with open(path + '.mtl', 'w', encoding='utf-8', newline='\n') as f:
            for mat in self.faces:
                props = materials[mat]
                f.write('newmtl %s\n' % mat)
                f.write('Kd %g %g %g\n' % tuple(props.get('Kd', (1, 1, 1))))
                f.write('Ks %g %g %g\n' % tuple(props.get('Ks', (0, 0, 0))))
                f.write('Ns %g\n' % props.get('Ns', 1))
                if 'Ke' in props:
                    f.write('Ke %g %g %g\n' % tuple(props['Ke']))
                if 'd' in props:
                    f.write('d %g\n' % props['d'])
                if 'map' in props:
                    f.write('map_Kd ../textures/%s\n' % props['map'])
                f.write('\n')
        triangles = sum(len(face) - 2 for faces in self.faces.values() for face in faces)
        print('%-14s вершин %6d, треугольников %6d' % (name, len(self.v), triangles))
