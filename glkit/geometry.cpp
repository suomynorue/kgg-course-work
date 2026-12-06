#include "geometry.h"

#include <QtMath>

QVector<QVector3D> Geometry::regularPolygon(int n, float radius)
{
    QVector<QVector3D> points;
    for (int i=0; i<n; i++)
    {
        float angle = qDegreesToRadians(90.0f + 360.0f * i / n);   // 90 градусов — первая вершина сверху
        points.append(QVector3D(radius * qCos(angle), radius * qSin(angle), 0.0f));
    }
    return points;
}

// вершины 0-3 — передняя грань (z = +half),
// вершины 4-7 — задняя (z = -half)

QVector<QVector3D> Geometry::cubeVertices(float half)
{
    return {{-half, -half,  half}, { half, -half,  half}, { half,  half,  half}, {-half,  half,  half},
            {-half, -half, -half}, { half, -half, -half}, { half,  half, -half}, {-half,  half, -half}};
}

QVector<GLuint> Geometry::cubeTriangles()
{
    // каждая грань — два треугольника; вершины перечислены против часовой стрелки, если смотреть на грань снаружи
    return {0, 1, 2,  0, 2, 3,     // перед
            5, 4, 7,  5, 7, 6,     // зад
            4, 0, 3,  4, 3, 7,     // лево
            1, 5, 6,  1, 6, 2,     // право
            3, 2, 6,  3, 6, 7,     // верх
            4, 5, 1,  4, 1, 0};    // низ
}

QVector<GLuint> Geometry::cubeEdges()
{
    return {0, 1,  1, 2,  2, 3,  3, 0,     // передняя грань
            4, 5,  5, 6,  6, 7,  7, 4,     // задняя грань
            0, 4,  1, 5,  2, 6,  3, 7};    // ребра между ними
}

void Geometry::genSphere(QVector<QVector3D> &outVertices, QVector<QVector3D> &outNormals, QVector<GLuint> &outIndexes,
                         float radius, int sectorCount, int stackCount)
{
    outVertices.clear();
    outNormals.clear();
    outIndexes.clear();

    float sectorStep = 2.0f * M_PI / sectorCount;
    float stackStep = M_PI / stackCount;

    for (int i=0; i<=stackCount; i++)
    {
        float stackAngle = M_PI / 2.0f - i * stackStep;     // от pi/2 до -pi/2
        float xy = radius * qCos(stackAngle);
        float z = radius * qSin(stackAngle);

        // Первая и последняя вершины параллели совпадают
        for (int j=0; j<=sectorCount; j++)
        {
            float sectorAngle = j * sectorStep;     // от 0 до 2pi
            QVector3D vertex(xy * qCos(sectorAngle), xy * qSin(sectorAngle), z);
            outVertices.append(vertex);
            outNormals.append(vertex / radius);     // у сферы нормаль направлена от центра
        }
    }

    for (int i=0; i<stackCount; i++)
    {
        int k1 = i * (sectorCount + 1);     // начало текущей параллели
        int k2 = k1 + sectorCount + 1;      // начало следующей параллели

        for (int j=0; j<sectorCount; j++, k1++, k2++)
        {
            // Для первой и последней параллели по 1 треугольнику, для остальных по 2
            if (i != 0)
                outIndexes << k1 << k2 << k1 + 1;
            if (i != stackCount - 1)
                outIndexes << k1 + 1 << k2 << k2 + 1;
        }
    }
}
