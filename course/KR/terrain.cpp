#include "terrain.h"

#include <QtMath>

// Подробная сетка покрывает участок, за ее пределами степь ровная
const float MIN_X = -50.0f;
const float MAX_X = 70.0f;
const float MIN_Z = -45.0f;
const float MAX_Z = 45.0f;
const float STEP = 0.25f;           // размер клетки сетки
const float PLAIN = 3000.0f;        // до какого расстояния тянется степь

const float WALL = 0.25f;           // ширина стенки траншеи: одна клетка сетки
const float PARAPET_HEIGHT = 0.4f;  // бруствер: вал из вынутого грунта вдоль траншеи
const float PARAPET_DISTANCE = 1.9f;
const float PARAPET_WIDTH = 0.8f;

// Воронка от разрыва
struct Crater
{
    float x;
    float z;
    float radius;
    float depth;
};

const QVector<Crater> CRATERS = {{-27.0f, -22.0f, 3.5f, 1.3f}, {31.0f, -24.0f, 4.0f, 1.5f}, {-24.0f, 9.0f, 2.6f, 0.9f},
                                 {21.0f, 20.0f, 2.4f, 0.8f}, {55.0f, -13.0f, 3.0f, 1.1f}, {-6.0f, 31.0f, 3.2f, 1.2f}};

// Плавный переход от 0 до 1 на отрезке [a, b]
static float smooth(float a, float b, float x)
{
    float t = qBound(0.0f, (x - a) / (b - a), 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Расстояние от точки p до отрезка ab
static float segmentDistance(const QVector2D &p, const QVector2D &a, const QVector2D &b)
{
    QVector2D ab = b - a;
    float t = qBound(0.0f, QVector2D::dotProduct(p - a, ab) / ab.lengthSquared(), 1.0f);
    return (p - (a + ab * t)).length();
}

// Расстояние от точки до стен дома; внутри дома равно нулю
static float houseDistance(float x, float z)
{
    float dx = qMax(qAbs(x) - Terrain::HOUSE_HALF_X, 0.0f);
    float dz = qMax(qAbs(z) - Terrain::HOUSE_HALF_Z, 0.0f);
    return qSqrt(dx * dx + dz * dz);
}

// Пологие неровности степи: сумма нескольких волн
static float hills(float x, float z)
{
    float h = 0.45f * qSin(x * 0.045f + 1.3f) * qCos(z * 0.06f)
            + 0.20f * qSin(x * 0.13f + z * 0.09f + 0.7f)
            + 0.06f * qSin(x * 0.41f - z * 0.37f);

    float yard = smooth(3.0f, 20.0f, houseDistance(x, z));      // двор у дома ровный
    float border = qMin(qMin(x - MIN_X, MAX_X - x), qMin(z - MIN_Z, MAX_Z - z));
    return h * yard * smooth(0.0f, 15.0f, border);              // к краю сетки неровности сходят на нет
}

float Terrain::trenchDistance(float x, float z)
{
    float result = 1000.0f;
    for (int i=1; i<TRENCH.size(); i++)
        result = qMin(result, segmentDistance(QVector2D(x, z), TRENCH[i - 1], TRENCH[i]));
    return result;
}

float Terrain::height(float x, float z)
{
    if (houseDistance(x, z) == 0.0f)
        return 0.0f;

    float h = hills(x, z);

    // Траншея: дно, почти отвесные стенки и бруствер по обе стороны
    float d = trenchDistance(x, z);
    h -= TRENCH_DEPTH * (1.0f - smooth(TRENCH_HALF_WIDTH, TRENCH_HALF_WIDTH + WALL, d));
    float t = (d - PARAPET_DISTANCE) / PARAPET_WIDTH;
    h += PARAPET_HEIGHT * qExp(-t * t);

    // Воронки: чаша и невысокий вал выброшенного грунта по краю
    for (const Crater &crater : CRATERS)
    {
        float r = qSqrt((x - crater.x) * (x - crater.x) + (z - crater.z) * (z - crater.z)) / crater.radius;
        if (r < 1.0f)
            h -= crater.depth * (1.0f - r * r) * (1.0f - r * r);
        float rim = (r - 1.1f) / 0.25f;
        h += 0.2f * crater.depth * qExp(-rim * rim);
    }
    return h;
}

// Доля грунта: 1 — голая земля, 0 — трава
static float soilWeight(float x, float z)
{
    float w = 1.0f - smooth(2.6f, 3.6f, Terrain::trenchDistance(x, z));     // траншея и бруствер
    for (const Crater &crater : CRATERS)
    {
        float r = qSqrt((x - crater.x) * (x - crater.x) + (z - crater.z) * (z - crater.z)) / crater.radius;
        w = qMax(w, 1.0f - smooth(1.2f, 1.7f, r));
    }
    w = qMax(w, 0.7f * (1.0f - smooth(0.5f, 3.5f, houseDistance(x, z))));   // вытоптанная земля у стен
    return w;
}

void Terrain::build(QVector<QVector3D> &outVertices, QVector<QVector3D> &outNormals,
                    QVector<QVector3D> &outWeights, QVector<GLuint> &outIndexes)
{
    outVertices.clear();
    outNormals.clear();
    outWeights.clear();
    outIndexes.clear();

    int countX = qRound((MAX_X - MIN_X) / STEP);    // клеток вдоль X
    int countZ = qRound((MAX_Z - MIN_Z) / STEP);    // клеток вдоль Z

    for (int j=0; j<=countZ; j++)
    {
        for (int i=0; i<=countX; i++)
        {
            float x = MIN_X + i * STEP;
            float z = MIN_Z + j * STEP;
            outVertices.append(QVector3D(x, height(x, z), z));

            // Нормаль по разности высот соседних точек
            float e = STEP / 2.0f;
            QVector3D n(height(x - e, z) - height(x + e, z), 2.0f * e, height(x, z - e) - height(x, z + e));
            outNormals.append(n.normalized());

            outWeights.append(QVector3D(soilWeight(x, z), 0.0f, 0.0f));
        }
    }

    // Каждая клетка — два треугольника
    for (int j=0; j<countZ; j++)
    {
        for (int i=0; i<countX; i++)
        {
            GLuint k1 = j * (countX + 1) + i;   // угол клетки в текущем ряду
            GLuint k2 = k1 + countX + 1;        // тот же угол в следующем ряду
            outIndexes << k1 << k2 << k1 + 1;
            outIndexes << k1 + 1 << k2 << k2 + 1;
        }
    }

    // Степь вокруг сетки: четыре прямоугольника чуть ниже нуля, с небольшим заходом под сетку
    const float LAP = 0.5f;
    const float LEVEL = -0.02f;
    const float rects[4][4] = {{-PLAIN, -PLAIN, MIN_X + LAP, PLAIN},            // запад: x1, z1, x2, z2
                               {MAX_X - LAP, -PLAIN, PLAIN, PLAIN},             // восток
                               {MIN_X, -PLAIN, MAX_X, MIN_Z + LAP},             // север
                               {MIN_X, MAX_Z - LAP, MAX_X, PLAIN}};             // юг
    for (int r=0; r<4; r++)
    {
        GLuint k = outVertices.size();
        outVertices << QVector3D(rects[r][0], LEVEL, rects[r][1]) << QVector3D(rects[r][0], LEVEL, rects[r][3])
                    << QVector3D(rects[r][2], LEVEL, rects[r][3]) << QVector3D(rects[r][2], LEVEL, rects[r][1]);
        for (int i=0; i<4; i++)
        {
            outNormals.append(QVector3D(0.0f, 1.0f, 0.0f));
            outWeights.append(QVector3D(0.0f, 0.0f, 0.0f));
        }
        outIndexes << k << k + 1 << k + 2 << k << k + 2 << k + 3;
    }
}
