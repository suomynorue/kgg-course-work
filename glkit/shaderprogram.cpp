#include "shaderprogram.h"

#include <QFile>
#include <QDebug>

ShaderProgram::ShaderProgram(const QString &vertexFile, const QString &fragmentFile)
{
    initializeOpenGLFunctions();    // получить у драйвера адреса функций OpenGL

    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexFile);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentFile);
    if (vs == 0 || fs == 0)
    {
        glDeleteShader(vs);     // удаление шейдера с номером 0 ничего не делает
        glDeleteShader(fs);
        return;
    }

    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);         // собрать два шейдера в одну программу

    glDeleteShader(vs);     // скомпилированный код уже внутри программы,
    glDeleteShader(fs);     // отдельные шейдеры больше не нужны

    GLint ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char log[1024];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        qWarning() << "Ошибка линковки шейдерной программы:" << log;
        glDeleteProgram(program);
        program = 0;
    }
}

ShaderProgram::~ShaderProgram()
{
    glDeleteProgram(program);
}

bool ShaderProgram::isValid() const
{
    return program != 0;
}

void ShaderProgram::use()
{
    glUseProgram(program);
}

void ShaderProgram::setUniform(const char *name, const QMatrix4x4 &matrix)
{
    GLint location = glGetUniformLocation(program, name);  // где в программе лежит переменная; -1, если ее нет
    // constData() отдает 16 чисел по столбцам — именно так матрицы хранит OpenGL, поэтому транспонировать не нужно (GL_FALSE)
    glUniformMatrix4fv(location, 1, GL_FALSE, matrix.constData());
}

void ShaderProgram::setUniform(const char *name, const QVector3D &vector)
{
    GLint location = glGetUniformLocation(program, name);
    glUniform3f(location, vector.x(), vector.y(), vector.z());
}

void ShaderProgram::setUniform(const char *name, int value)
{
    GLint location = glGetUniformLocation(program, name);
    glUniform1i(location, value);
}

void ShaderProgram::setUniform(const char *name, float value)
{
    GLint location = glGetUniformLocation(program, name);
    glUniform1f(location, value);
}

GLuint ShaderProgram::compileShader(GLenum type, const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qWarning() << "Не удалось открыть файл шейдера" << fileName;
        return 0;
    }
    QByteArray source = file.readAll();     // текст шейдера
    file.close();

    const char *text = source.constData();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);  // 1 строка; nullptr — строка заканчивается нулем
    glCompileShader(shader);                    // компилирует драйвер

    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        qWarning() << "Ошибка компиляции шейдера" << fileName << ":" << log;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}
