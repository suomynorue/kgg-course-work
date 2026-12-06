#include "drone.h"

#include <QtMath>

#include "terrain.h"
#include "layout.h"

// Движение
const float MAX_SPEED = 9.0f;       // горизонтальная скорость, м/с
const float CLIMB_SPEED = 4.0f;     // вертикальная скорость, м/с
const float TURN_SPEED = 80.0f;     // поворот, градусов в секунду
const float RESPONSE = 2.2f;        // как быстро скорость догоняет заданную, 1/с
const float MAX_TILT = 22.0f;       // наклон корпуса на полной скорости, градусы
const float PROP_SPEED = 1700.0f;   // вращение винтов, градусов в секунду

// Зона полета: круг вокруг центра участка и потолок
const QVector3D FIELD_CENTER(10.0f, 0.0f, 0.0f);
const float FIELD_RADIUS = 90.0f;
const float MAX_HEIGHT = 60.0f;

// Размеры дрона для столкновений
const float BODY_RADIUS = 0.6f;     // от центра до концов винтов
const float LEGS = 0.14f;           // от центра до низа опор

// Дом: крыша поднимается от свесов к коньку
const float ROOF_RIDGE = 5.3f;
const float ROOF_SLOPE = 2.0f / 3.5f;
const float BLINDAGE_TOP = 1.1f;    // высота обсыпки блиндажа над землей

// Точки крепления частей в координатах корпуса; числа те же, что в models/generate/drone.py
const QVector3D MOTORS[4] = {QVector3D(-0.33f, 0.075f, -0.27f), QVector3D(0.33f, 0.075f, -0.27f),
                             QVector3D(-0.36f, 0.035f, 0.25f), QVector3D(0.36f, 0.035f, 0.25f)};
const QVector3D GIMBAL(0.0f, -0.055f, -0.2f);
const QVector3D LENS(0.0f, -0.04f, -0.09f);     // объектив относительно оси подвеса

void Drone::addObstacle(const Obstacle &obstacle)
{
    obstacles.append(obstacle);
}

void Drone::update(const Controls &controls, float seconds)
{
    yaw -= controls.turn * TURN_SPEED * seconds;

    // Скорость плавно догоняет заданную оператором: так получается инерция
    QVector3D target = forward() * controls.forward * MAX_SPEED + right() * controls.right * MAX_SPEED
                     + QVector3D(0.0f, controls.up * CLIMB_SPEED, 0.0f);
    velocity += (target - velocity) * qMin(RESPONSE * seconds, 1.0f);

    QVector3D before = pos;
    pos += velocity * seconds;
    collide();
    if (seconds > 0.0f)
        velocity = (pos - before) / seconds;    // после столкновения скорость равна тому, что удалось пройти

    // Корпус наклоняется в сторону движения пропорционально скорости
    pitch = -MAX_TILT * QVector3D::dotProduct(velocity, forward()) / MAX_SPEED;
    roll = -MAX_TILT * QVector3D::dotProduct(velocity, right()) / MAX_SPEED;

    // При наборе высоты винты крутятся быстрее
    propAngle += PROP_SPEED * (1.0f + 0.3f * controls.up) * seconds;
    if (propAngle >= 360.0f)
        propAngle -= 360.0f;
}

void Drone::tiltCamera(float degrees)
{
    cameraPitch = qBound(-85.0f, cameraPitch + degrees, 20.0f);     // строго вниз камера не смотрит: для матрицы вида нужен "верх"
}

QMatrix4x4 Drone::bodyMatrix() const
{
    // Матрицы применяются к вершине в порядке, обратном записи
    QMatrix4x4 matrix;
    matrix.translate(pos);                      // 4) положение в сцене
    matrix.rotate(yaw, 0.0f, 1.0f, 0.0f);       // 3) курс
    matrix.rotate(pitch, 1.0f, 0.0f, 0.0f);     // 2) наклон вперед или назад
    matrix.rotate(roll, 0.0f, 0.0f, 1.0f);      // 1) крен
    return matrix;
}

QMatrix4x4 Drone::propellerMatrix(int i) const
{
    // Соседние винты вращаются в разные стороны
    float direction = (i == 0 || i == 3) ? 1.0f : -1.0f;

    QMatrix4x4 matrix = bodyMatrix();           // винт движется вместе с корпусом
    matrix.translate(MOTORS[i]);                // 2) перенос на ось мотора
    matrix.rotate(direction * propAngle + i * 45.0f, 0.0f, 1.0f, 0.0f);    // 1) вращение вокруг своей оси
    return matrix;
}

QMatrix4x4 Drone::cameraMatrix() const
{
    // Подвес удерживает горизонт: камера повторяет только курс корпуса, но не его наклоны
    QMatrix4x4 matrix;
    matrix.translate(bodyMatrix().map(GIMBAL));
    matrix.rotate(yaw, 0.0f, 1.0f, 0.0f);
    matrix.rotate(cameraPitch, 1.0f, 0.0f, 0.0f);
    return matrix;
}

QVector3D Drone::position() const
{
    return pos;
}

QVector3D Drone::forward() const
{
    float a = qDegreesToRadians(yaw);
    return QVector3D(-qSin(a), 0.0f, -qCos(a));
}

QVector3D Drone::right() const
{
    float a = qDegreesToRadians(yaw);
    return QVector3D(qCos(a), 0.0f, -qSin(a));
}

QVector3D Drone::lensPosition() const
{
    return cameraMatrix().map(LENS);
}

QVector3D Drone::lensDirection() const
{
    return cameraMatrix().mapVector(QVector3D(0.0f, 0.0f, -1.0f));
}

float Drone::speed() const
{
    return velocity.length();
}

void Drone::collide()
{
    // Границы зоны полета
    QVector3D offset(pos.x() - FIELD_CENTER.x(), 0.0f, pos.z() - FIELD_CENTER.z());
    if (offset.length() > FIELD_RADIUS)
    {
        offset = offset.normalized() * FIELD_RADIUS;
        pos.setX(FIELD_CENTER.x() + offset.x());
        pos.setZ(FIELD_CENTER.z() + offset.z());
    }
    pos.setY(qMin(pos.y(), MAX_HEIGHT));

    // Стволы деревьев и другие столбы: дрон выталкивается от оси наружу
    for (const Obstacle &obstacle : obstacles)
    {
        QVector3D away(pos.x() - obstacle.x, 0.0f, pos.z() - obstacle.z);
        float reach = obstacle.radius + BODY_RADIUS;
        if (pos.y() < obstacle.height && away.length() < reach && away.length() > 0.0f)
        {
            away = away.normalized() * reach;
            pos.setX(obstacle.x + away.x());
            pos.setZ(obstacle.z + away.z());
        }
    }

    // Дом и блиндаж: прямоугольник в плане и наименьшая разрешенная высота над ним
    for (int i=0; i<2; i++)
    {
        float centerX = (i == 0) ? 0.0f : BLINDAGE.x();
        float centerZ = (i == 0) ? 0.0f : BLINDAGE.y();
        float halfX = ((i == 0) ? Terrain::HOUSE_HALF_X + 0.4f : BLINDAGE_HALF + 0.3f) + BODY_RADIUS;
        float halfZ = ((i == 0) ? Terrain::HOUSE_HALF_Z + 0.5f : 2.4f) + BODY_RADIUS;

        float dx = pos.x() - centerX;
        float dz = pos.z() - centerZ;
        if (qAbs(dx) >= halfX || qAbs(dz) >= halfZ)
            continue;

        float top = (i == 0) ? ROOF_RIDGE - qMax(qAbs(dz) - BODY_RADIUS, 0.0f) * ROOF_SLOPE : BLINDAGE_TOP;
        top += LEGS;
        if (pos.y() >= top)
            continue;

        if (top - pos.y() < 0.5f)
            pos.setY(top);      // дрон немного ниже крыши: он садится на нее
        else if (halfX - qAbs(dx) < halfZ - qAbs(dz))
            pos.setX(centerX + (dx > 0.0f ? halfX : -halfX));   // иначе выталкивается к ближайшей стене
        else
            pos.setZ(centerZ + (dz > 0.0f ? halfZ : -halfZ));
    }

    // Земля; функция высоты учитывает траншею и воронки, поэтому в них можно опуститься
    float ground = Terrain::height(pos.x(), pos.z()) + LEGS;
    if (pos.y() < ground)
        pos.setY(ground);
}
