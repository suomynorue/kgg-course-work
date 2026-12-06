#ifndef DRONE_H
#define DRONE_H

#include <QMatrix4x4>
#include <QVector>
#include <QVector3D>

// Команды оператора: каждая величина от -1 до 1
struct Controls
{
    float forward = 0.0f;   // вперед (+) или назад (-)
    float right = 0.0f;     // вправо (+) или влево (-)
    float up = 0.0f;        // вверх (+) или вниз (-)
    float turn = 0.0f;      // поворот вправо (+) или влево (-)
};

// Препятствие в виде вертикального цилиндра: ствол дерева, колодец, столб
struct Obstacle
{
    float x;
    float z;
    float radius;
    float height;   // высота верха над уровнем моря сцены
};

// Квадрокоптер: движение, столкновения и матрицы его частей. Здесь нет OpenGL — только математика.
class Drone
{
public:
    void addObstacle(const Obstacle &obstacle);
    void update(const Controls &controls, float seconds);   // один шаг движения
    void tiltCamera(float degrees);                         // наклонить камеру подвеса

    QMatrix4x4 bodyMatrix() const;              // матрица моделирования корпуса
    QMatrix4x4 propellerMatrix(int i) const;    // матрица винта i (0-3)
    QMatrix4x4 cameraMatrix() const;            // матрица камеры на подвесе

    QVector3D position() const;
    QVector3D forward() const;          // единичный вектор по курсу
    QVector3D lensPosition() const;     // точка, из которой смотрит бортовая камера
    QVector3D lensDirection() const;    // куда она смотрит
    float speed() const;

private:
    QVector3D right() const;
    void collide();     // не дать пройти сквозь землю, дом, блиндаж и деревья

    QVector<Obstacle> obstacles;

    QVector3D pos = QVector3D(-4.0f, 4.0f, 23.0f);
    QVector3D velocity;
    float yaw = 0.0f;           // курс, градусы; 0 - нос смотрит на север, положительный угол - поворот влево
    float pitch = 0.0f;         // наклон корпуса: отрицательный - нос вниз
    float roll = 0.0f;          // крен: отрицательный - правый борт вниз
    float cameraPitch = -12.0f; // наклон камеры подвеса: отрицательный - вниз
    float propAngle = 0.0f;     // поворот винтов
};
#endif // DRONE_H
