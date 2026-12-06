#include "mesh.h"

// В буфер копируется массив векторов как есть, поэтому вектор должен состоять только из своих float подряд
static_assert(sizeof(QVector3D) == 3 * sizeof(float), "QVector3D должен состоять ровно из трех float");
static_assert(sizeof(QVector2D) == 2 * sizeof(float), "QVector2D должен состоять ровно из двух float");

Mesh::Mesh()
{
    initializeOpenGLFunctions();    // получить у драйвера адреса функций OpenGL
    glGenVertexArrays(1, &vao);     // номерок для схемы чтения вершин
}

Mesh::~Mesh()
{
    glDeleteBuffers(1, &positionVbo);   // удаление буфера с номером 0 ничего не делает,
    glDeleteBuffers(1, &colorVbo);      // поэтому проверять, создан ли буфер, не нужно
    glDeleteBuffers(1, &normalVbo);
    glDeleteBuffers(1, &texCoordVbo);
    glDeleteBuffers(1, &ebo);
    glDeleteVertexArrays(1, &vao);
}

void Mesh::setPositions(const QVector<QVector3D> &positions)
{
    vertexCount = positions.size();
    setAttribute(0, positionVbo, positions.constData(), positions.size(), 3);
}

void Mesh::setColors(const QVector<QVector3D> &colors)
{
    setAttribute(1, colorVbo, colors.constData(), colors.size(), 3);
}

void Mesh::setNormals(const QVector<QVector3D> &normals)
{
    setAttribute(2, normalVbo, normals.constData(), normals.size(), 3);
}

void Mesh::setTexCoords(const QVector<QVector2D> &texCoords)
{
    setAttribute(3, texCoordVbo, texCoords.constData(), texCoords.size(), 2);
}

void Mesh::setIndices(const QVector<GLuint> &indices)
{
    indexCount = indices.size();

    if (ebo == 0)
        glGenBuffers(1, &ebo);

    glBindVertexArray(vao);                         // привязка индексного буфера запоминается в текущем VAO,
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);     // поэтому сначала VAO, потом буфер
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.constData(), GL_STATIC_DRAW);
    glBindVertexArray(0);   // отвязать VAO, чтобы следующие вызовы случайно его не изменили
}

void Mesh::draw(GLenum mode)
{
    if (ebo != 0)
        drawRange(mode, 0, indexCount);
    else
        drawRange(mode, 0, vertexCount);
}

void Mesh::drawRange(GLenum mode, int first, int count)
{
    glBindVertexArray(vao);     // восстановить схему: какие буферы читать и как
    if (ebo != 0)
    {
        // последний параметр — смещение в БАЙТАХ от начала индексного буфера, передается как указатель
        const void *offset = reinterpret_cast<const void *>(first * sizeof(GLuint));
        glDrawElements(mode, count, GL_UNSIGNED_INT, offset);
    }
    else
        glDrawArrays(mode, first, count);
    glBindVertexArray(0);
}

void Mesh::setAttribute(GLuint slot, GLuint &vbo, const void *data, int count, int size)
{
    if (vbo == 0)
        glGenBuffers(1, &vbo);

    glBindVertexArray(vao);                 // настройки слотов будут записаны в этот VAO
    glBindBuffer(GL_ARRAY_BUFFER, vbo);     // положить буфер в лоток GL_ARRAY_BUFFER
    glBufferData(GL_ARRAY_BUFFER, count * size * sizeof(float), data, GL_STATIC_DRAW);  // скопировать в видеопамять

    // слот slot читает из буфера, который СЕЙЧАС в лотке GL_ARRAY_BUFFER:
    // по size чисел float на вершину, без нормализации, без пропусков между вершинами, начиная с нулевого байта
    glVertexAttribPointer(slot, size, GL_FLOAT, GL_FALSE, size * sizeof(float), nullptr);
    glEnableVertexAttribArray(slot);        // включить слот

    glBindVertexArray(0);
}
