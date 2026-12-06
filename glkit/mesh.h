#ifndef MESH_H
#define MESH_H

#include <QOpenGLFunctions_3_3_Core>
#include <QVector>
#include <QVector2D>
#include <QVector3D>

// Сетка: вершины фигуры в видеопамяти и схема их чтения.
// Владеет VAO, буферами атрибутов (VBO) и необязательным индексным буфером (EBO).
// Создавать только при активном контексте OpenGL (например, в Scene::initialize).
//
// Слоты атрибутов:  0 — позиция (layout(location = 0) в шейдере)
//                   1 — цвет    (layout(location = 1) в шейдере)
//                   2 — нормаль (layout(location = 2) в шейдере)
//                   3 — текстурные координаты (layout(location = 3) в шейдере)
class Mesh : protected QOpenGLFunctions_3_3_Core
{
public:
    Mesh();
    ~Mesh();

    Mesh(const Mesh &) = delete;            // копировать нельзя: две копии удалили бы
    Mesh &operator=(const Mesh &) = delete; // одни и те же буферы дважды

    void setPositions(const QVector<QVector3D> &positions); // загрузить координаты вершин в слот 0
    void setColors(const QVector<QVector3D> &colors);       // загрузить цвета вершин в слот 1
    void setNormals(const QVector<QVector3D> &normals);     // загрузить нормали вершин в слот 2
    void setTexCoords(const QVector<QVector2D> &texCoords); // загрузить текстурные координаты в слот 3
    void setIndices(const QVector<GLuint> &indices);        // загрузить индексы; после этого рисование идет по индексам

    void draw(GLenum mode);                             // нарисовать все вершины (или все индексы)
    void drawRange(GLenum mode, int first, int count);  // нарисовать count штук, начиная с номера first

private:
    // загрузить буфер и подключить к слоту; size — сколько float приходится на вершину
    void setAttribute(GLuint slot, GLuint &vbo, const void *data, int count, int size);

    GLuint vao = 0;
    GLuint positionVbo = 0;
    GLuint colorVbo = 0;
    GLuint normalVbo = 0;
    GLuint texCoordVbo = 0;
    GLuint ebo = 0;     // 0 — индексов нет, рисуем вершины по порядку

    int vertexCount = 0;
    int indexCount = 0;
};
#endif // MESH_H
