#ifndef GLVIEW_H
#define GLVIEW_H

#include <QOpenGLWidget>
#include <QElapsedTimer>
#include <memory>

#include "scene.h"

// Виджет OpenGL: создает контекст и передает сцене все свои события.
// Сам ничего не рисует, вся логика конкретной работы находится в Scene.
class GLView : public QOpenGLWidget
{
    Q_OBJECT

public:
    explicit GLView(Scene *scene, QWidget *parent = nullptr);   // виджет становится владельцем сцены
    ~GLView() override;

    static void setDefaultFormat();     // запросить OpenGL 3.3 core; вызывать в main до создания QApplication

protected:
    void initializeGL() override;                   // Qt вызывает один раз, когда контекст создан
    void resizeGL(int width, int height) override;  // Qt вызывает при изменении размера
    void paintGL() override;                        // Qt вызывает, когда нужно перерисовать окно
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private slots:
    void onTimer();         // передать сцене время, прошедшее с прошлого вызова

private:
    int keyCode(QKeyEvent *event) const;    // код клавиши, не зависящий от раскладки
    void updateTitle();     // взять заголовок окна у сцены

    std::unique_ptr<Scene> scene;   // unique_ptr сам удалит сцену; удаление сцены удаляет и ее ресурсы OpenGL
    QElapsedTimer clock;
    QPoint lastMouse;       // положение мыши при прошлом событии
};
#endif // GLVIEW_H
