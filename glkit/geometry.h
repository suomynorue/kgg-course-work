#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <QVector>
#include <QVector3D>
#include <qopengl.h>  // тип GLuint

// Построение координат типовых фигур. Здесь нет OpenGL — только математика.
namespace Geometry
{
QVector<QVector3D> regularPolygon(int n, float radius);  // вершины правильного n-угольника с центром в начале координат; вершина 0 сверху, обход против часовой

QVector<QVector3D> cubeVertices(float half);    // 8 вершин куба с центром в начале координат, координаты ±half
QVector<GLuint> cubeTriangles();                // 36 индексов: 6 граней по 2 треугольника, по 6 индексов на грань
                                                // порядок граней: перед (z+), зад (z-), лево (x-), право (x+), верх (y+), низ (y-)
QVector<GLuint> cubeEdges();                    // 24 индекса: 12 ребер для GL_LINES

// Вершины, нормали и индексы сферы с центром в начале координат и осью вдоль Z
void genSphere(QVector<QVector3D> &outVertices, QVector<QVector3D> &outNormals, QVector<GLuint> &outIndexes,
               float radius, int sectorCount, int stackCount);
}
#endif // GEOMETRY_H
