#ifndef SHADOWMAP_H
#define SHADOWMAP_H

#include <QOpenGLFunctions_3_3_Core>

// Карта теней: буфер кадра, в который вместо цвета записывается глубина сцены при взгляде от источника света.
// Создавать только при активном контексте OpenGL.
class ShadowMap : protected QOpenGLFunctions_3_3_Core
{
public:
    explicit ShadowMap(int size);   // квадратная карта size x size точек
    ~ShadowMap();

    ShadowMap(const ShadowMap &) = delete;              // копировать нельзя: две копии удалили бы
    ShadowMap &operator=(const ShadowMap &) = delete;   // один и тот же буфер дважды

    void begin();           // начать запись: все, что рисуется дальше, попадает в карту
    void end();             // закончить запись и вернуть прежний буфер кадра
    void bind(int unit);    // сделать карту активной в текстурном блоке unit

private:
    GLuint fbo = 0;         // номер буфера кадра
    GLuint texture = 0;     // текстура глубины
    int size;

    GLint screenFbo = 0;    // буфер кадра и область вывода, которые были до начала записи
    GLint screenViewport[4];
};
#endif // SHADOWMAP_H
