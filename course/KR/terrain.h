#ifndef TERRAIN_H
#define TERRAIN_H

#include <QVector>
#include <QVector2D>
#include <QVector3D>
#include <qopengl.h>  // тип GLuint

// Рельеф участка: функция высоты и сетка, построенная по ней. Здесь нет OpenGL — только математика.
// Оси сцены: X — восток, Y — вверх, Z — юг. Единица длины — метр. Центр дома в начале координат.
namespace Terrain
{
// Половины сторон дома: под ним площадка ровная
const float HOUSE_HALF_X = 5.0f;
const float HOUSE_HALF_Z = 3.5f;

// Ось траншеи: ломаная с прямыми углами от восточной стены дома до блиндажа, точки (x, z)
const QVector<QVector2D> TRENCH = {{5.0f, 0.0f}, {14.0f, 0.0f}, {14.0f, 6.0f}, {24.0f, 6.0f},
                                   {24.0f, -4.0f}, {36.0f, -4.0f}, {36.0f, 3.0f}, {47.0f, 3.0f}};
const float TRENCH_HALF_WIDTH = 0.5f;   // половина ширины дна
const float TRENCH_DEPTH = 1.8f;

float height(float x, float z);             // высота поверхности в точке
float trenchDistance(float x, float z);     // расстояние от точки до оси траншеи

// Сетка рельефа: вершины, нормали, доля грунта в каждой вершине и индексы треугольников
void build(QVector<QVector3D> &outVertices, QVector<QVector3D> &outNormals,
           QVector<QVector3D> &outWeights, QVector<GLuint> &outIndexes);
}
#endif // TERRAIN_H
