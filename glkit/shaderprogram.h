#ifndef SHADERPROGRAM_H
#define SHADERPROGRAM_H

#include <QOpenGLFunctions_3_3_Core>
#include <QMatrix4x4>
#include <QVector3D>
#include <QString>

// Шейдерная программа из вершинного и фрагментного шейдера.
// Создавать только при активном контексте OpenGL (например, в Scene::initialize).
class ShaderProgram : protected QOpenGLFunctions_3_3_Core
{
public:
    ShaderProgram(const QString &vertexFile, const QString &fragmentFile);  // прочитать, скомпилировать, слинковать
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram &) = delete;              // копировать нельзя: две копии удалили бы
    ShaderProgram &operator=(const ShaderProgram &) = delete;   // одну и ту же программу дважды

    bool isValid() const;   // false, если была ошибка компиляции или линковки
    void use();             // сделать программу текущей; все следующие отрисовки идут через нее

    void setUniform(const char *name, const QMatrix4x4 &matrix);   // записать uniform mat4
    void setUniform(const char *name, const QVector3D &vector);    // записать uniform vec3
    void setUniform(const char *name, int value);                  // записать uniform int или bool (0 — false)
    void setUniform(const char *name, float value);                // записать uniform float

private:
    GLuint compileShader(GLenum type, const QString &fileName); // номер шейдера или 0 при ошибке

    GLuint program = 0;     // номер программы у драйвера
};
#endif // SHADERPROGRAM_H
