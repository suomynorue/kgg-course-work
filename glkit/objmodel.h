#ifndef OBJMODEL_H
#define OBJMODEL_H

#include <QVector>
#include <QVector2D>
#include <QVector3D>
#include <QString>
#include <QHash>
#include <qopengl.h>  // тип GLuint

// Часть модели: участок массива индексов с одним материалом.
// Свойства материала читаются из файла *.mtl.
struct ObjPart
{
    QString material;
    QVector3D color = QVector3D(0.7f, 0.7f, 0.7f);      // Kd: диффузный цвет
    QVector3D specular = QVector3D(0.0f, 0.0f, 0.0f);   // Ks: цвет блика
    float shininess = 1.0f;                             // Ns: степень блеска
    QVector3D emission = QVector3D(0.0f, 0.0f, 0.0f);   // Ke: собственное свечение
    float opacity = 1.0f;                               // d: непрозрачность, 1 — непрозрачный
    QString texture;                                    // map_Kd: файл текстуры; пустая строка — текстуры нет
    int first = 0;      // номер первого индекса
    int count = 0;      // сколько индексов
};

// Модель из файла Wavefront *.obj. Читаются вершины, нормали, текстурные координаты, грани и материалы.
// Здесь нет OpenGL: готовые массивы передаются в Mesh.
class ObjModel
{
public:
    bool load(const QString &fileName);             // загрузить файл; false при ошибке

    const QVector<QVector3D> &positions() const;    // координаты вершин
    const QVector<QVector3D> &normals() const;      // нормали вершин
    const QVector<QVector2D> &texCoords() const;    // текстурные координаты вершин
    const QVector<GLuint> &indices() const;         // индексы треугольников
    const QVector<ObjPart> &parts() const;          // части модели
    float radius() const;                           // расстояние от начала координат до самой дальней вершины

private:
    bool addFace(const QStringList &tokens);        // разбить грань на треугольники
    void loadMaterials(const QString &fileName);    // прочитать материалы из файла *.mtl

    // Прочитанные из файла списки. Грань ссылается на них тремя разными индексами: v/vt/vn
    QVector<QVector3D> filePositions;
    QVector<QVector2D> fileTexCoords;
    QVector<QVector3D> fileNormals;

    // Массивы для OpenGL: у вершины один индекс на координаты, нормаль и текстурные координаты
    QVector<QVector3D> vertices;
    QVector<QVector3D> vertexNormals;
    QVector<QVector2D> vertexTexCoords;
    QVector<GLuint> triangles;
    QHash<QString, GLuint> vertexIndex;             // запись "v/vt/vn" -> номер готовой вершины

    QVector<ObjPart> modelParts;
    QHash<QString, ObjPart> materials;              // название материала -> его свойства
};
#endif // OBJMODEL_H
