"""Квадрокоптер: корпус с лучами и моторами, винт, диск вращающегося винта и камера на подвесе.

Нос дрона смотрит против оси Z. Винт, диск и камера - отдельные модели с началом координат
в точке крепления: в программе у каждой своя матрица.
"""
from materials import MATERIALS
from meshgen import Mesh, rotate, vec

# Оси моторов; те же числа записаны в drone.cpp
MOTORS = [(-0.33, 0.03, -0.27), (0.33, 0.03, -0.27), (-0.36, -0.01, 0.25), (0.36, -0.01, 0.25)]
PROP_RADIUS = 0.26


def body():
    mesh = Mesh()
    mesh.ellipsoid('drone_body', (0, 0, 0), (0.105, 0.075, 0.24), n=14, m=10)
    mesh.box('drone_dark', (-0.07, 0.04, 0.02), (0.07, 0.088, 0.215))                # батарея
    for x in (-0.04, 0.04):                                                         # датчики препятствий
        mesh.ellipsoid('drone_lens', (x, 0.022, -0.222), (0.018, 0.018, 0.012), n=8, m=6)
    mesh.box('led_green', (-0.03, -0.01, 0.232), (0.03, 0.005, 0.242))              # задний огонь

    for x, y, z in MOTORS:
        side = 1 if x > 0 else -1
        root = (0.085 * side, 0.01 if z < 0 else -0.01, -0.12 if z < 0 else 0.13)
        mesh.cyl('drone_body', root, (x, y - 0.012, z), 0.024, 0.019, n=6)          # луч
        mesh.cyl('drone_dark', (x, y - 0.03, z), (x, y + 0.035, z), 0.045, n=12)    # мотор
        if z < 0:
            mesh.cyl('drone_dark', (x, y - 0.03, z), (x, y - 0.16, z - 0.01), 0.012, 0.009, n=6)     # передняя опора
            mesh.ellipsoid('led_red', (x, y - 0.012, z - 0.047), (0.012, 0.012, 0.012), n=6, m=4)    # передний огонь
    for x in (-0.05, 0.05):                                                         # задние опоры
        mesh.box('drone_dark', (x - 0.012, -0.13, 0.13), (x + 0.012, -0.06, 0.17))
    mesh.save('../drone_body', MATERIALS)


def propeller():
    mesh = Mesh()
    mesh.cyl('drone_dark', (0, -0.005, 0), (0, 0.02, 0), 0.022, n=8)
    for half in (0, 180):
        # лопасть повернута вокруг своей длинной оси
        with mesh.at(rotate('y', half), rotate('x', 12)):
            mesh.box('drone_prop', (0.015, 0.006, -0.022), (PROP_RADIUS * 0.6, 0.012, 0.022))
            mesh.box('drone_prop', (PROP_RADIUS * 0.6, 0.006, -0.017), (PROP_RADIUS, 0.012, 0.017))
    mesh.save('../drone_prop', MATERIALS)


def disc():
    """Полупрозрачный круг, который видно вместо быстро вращающихся лопастей"""
    mesh = Mesh()
    mesh.cyl('drone_disc', (0, 0.009, 0), (0, 0.010, 0), PROP_RADIUS, n=28)
    mesh.save('../drone_disc', MATERIALS)


def camera():
    mesh = Mesh()
    mesh.box('drone_dark', (-0.036, -0.012, -0.03), (0.036, 0.03, 0.03))
    mesh.ellipsoid('drone_dark', (0, -0.04, -0.012), (0.042, 0.042, 0.048), n=10, m=8)
    mesh.cyl('drone_lens', (0, -0.04, -0.05), (0, -0.04, -0.07), 0.026, n=12)
    mesh.save('../drone_camera', MATERIALS)


body()
propeller()
disc()
camera()
