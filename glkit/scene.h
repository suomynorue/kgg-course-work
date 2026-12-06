#ifndef SCENE_H
#define SCENE_H

#include <QString>

// Интерфейс сцены. Каждая работа наследует его и описывает только то, ЧТО рисовать.
// Все методы вызывает GLView, когда контекст OpenGL уже активен.
class Scene
{
public:
    virtual ~Scene() = default;

    virtual void initialize() = 0;                  // один раз при запуске: создать буферы и шейдеры
    virtual void resize(int width, int height) = 0; // при изменении размера окна
    virtual void render() = 0;                      // каждый кадр: нарисовать

    virtual bool keyPress(int key)                  // нажатие клавиши; вернуть true, если нужно перерисовать
    {
        (void)key;
        return false;
    }

    virtual bool keyRelease(int key)                // отпускание клавиши; вернуть true, если нужно перерисовать
    {
        (void)key;
        return false;
    }

    virtual bool mouseMove(int dx, int dy)          // движение мыши с нажатой левой кнопкой; смещение в пикселях
    {
        (void)dx;
        (void)dy;
        return false;
    }

    virtual bool mouseWheel(int steps)              // прокрутка колеса; steps > 0 — от себя
    {
        (void)steps;
        return false;
    }

    virtual bool animate(float seconds)             // вызов по таймеру; вернуть true, если нужно перерисовать
    {
        (void)seconds;
        return false;
    }

    virtual QString title() const                   // заголовок окна; пустая строка — не менять
    {
        return QString();
    }
};
#endif // SCENE_H
