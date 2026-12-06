#ifndef TEXTURE_H
#define TEXTURE_H

#include <QOpenGLFunctions_3_3_Core>
#include <QString>

// Текстура: изображение в видеопамяти и параметры его наложения.
// Создавать только при активном контексте OpenGL (например, в Scene::initialize).
class Texture : protected QOpenGLFunctions_3_3_Core
{
public:
    explicit Texture(const QString &fileName);  // прочитать изображение и создать текстурный объект
    ~Texture();

    Texture(const Texture &) = delete;              // копировать нельзя: две копии удалили бы
    Texture &operator=(const Texture &) = delete;   // одну и ту же текстуру дважды

    bool isValid() const;   // false, если изображение не прочитано

    void bind(int unit);    // сделать текстуру активной в текстурном блоке unit (вторичное связывание)

    void setFilters(GLint minFilter, GLint magFilter);  // уменьшающий и увеличивающий фильтры
    void setWrap(GLint mode);                           // наложение за пределами отрезка [0, 1]
    void setAnisotropy(float level);                    // анизотропная фильтрация; 1 — выключена

private:
    GLuint texture = 0;     // номер текстуры у драйвера
};
#endif // TEXTURE_H
