#include "texture.h"

#include <QImage>
#include <QDebug>

// Параметр анизотропной фильтрации не входит в ядро OpenGL 3.3, но поддерживается всеми видеокартами
const GLenum TEXTURE_MAX_ANISOTROPY = 0x84FE;

Texture::Texture(const QString &fileName)
{
    initializeOpenGLFunctions();    // получить у драйвера адреса функций OpenGL

    QImage image(fileName);
    if (image.isNull())
    {
        qWarning() << "Не удалось прочитать изображение" << fileName;
        return;
    }

    // 4 байта на пиксель в порядке R, G, B, A; строки переворачиваются,
    // потому что в изображении первая строка верхняя, а в OpenGL нижняя
    image = image.convertToFormat(QImage::Format_RGBA8888).flipped(Qt::Vertical);

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);  // первичное связывание: дальнейшие настройки относятся к этой текстуре
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width(), image.height(), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, image.constBits());     // скопировать пиксели в видеопамять
    glGenerateMipmap(GL_TEXTURE_2D);        // построить уменьшенные копии

    setFilters(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
    setWrap(GL_REPEAT);
}

Texture::~Texture()
{
    glDeleteTextures(1, &texture);  // удаление текстуры с номером 0 ничего не делает
}

bool Texture::isValid() const
{
    return texture != 0;
}

void Texture::bind(int unit)
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
}

void Texture::setFilters(GLint minFilter, GLint magFilter)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
}

void Texture::setWrap(GLint mode)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, mode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, mode);
}

void Texture::setAnisotropy(float level)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameterf(GL_TEXTURE_2D, TEXTURE_MAX_ANISOTROPY, level);
}
