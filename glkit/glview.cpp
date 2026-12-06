#include "glview.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QSurfaceFormat>
#include <QTimer>

GLView::GLView(Scene *scene, QWidget *parent)
    : QOpenGLWidget(parent)
    , scene(scene)
{
    setFocusPolicy(Qt::StrongFocus);    // без этого виджет не получает нажатия клавиш

    QTimer *timer = new QTimer(this);   // таймер удаляется вместе с виджетом
    connect(timer, &QTimer::timeout, this, &GLView::onTimer);
    timer->start(16);                   // около 60 вызовов в секунду
    clock.start();
}

GLView::~GLView()
{
    // Ресурсы OpenGL (буферы, шейдеры) можно удалять только при активном контексте.
    // Вне initializeGL/resizeGL/paintGL контекст не активен, поэтому активируем его вручную.
    makeCurrent();
    scene.reset();  // удалить сцену сейчас, пока контекст активен
    doneCurrent();
}

void GLView::setDefaultFormat()
{
    QSurfaceFormat format;
    format.setVersion(3, 3);                            // версия OpenGL
    format.setProfile(QSurfaceFormat::CoreProfile);     // только современные функции, без устаревших
    format.setSamples(4);                               // сглаживание: 4 выборки на пиксель
    format.setDepthBufferSize(24);                      // буфер глубины: 24 бита на пиксель
    QSurfaceFormat::setDefaultFormat(format);
}

void GLView::initializeGL()
{
    scene->initialize();
    updateTitle();
}

void GLView::resizeGL(int width, int height)
{
    // glViewport здесь не нужен: QOpenGLWidget сам вызывает его перед paintGL
    // с учетом масштаба экрана (на мониторах с масштабом 150% пикселей больше, чем width x height)
    scene->resize(width, height);
}

void GLView::paintGL()
{
    scene->render();
}

void GLView::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
    {
        close();
        return;
    }

    if (scene->keyPress(keyCode(event)))
    {
        updateTitle();
        update();   // попросить Qt вызвать paintGL; сам paintGL напрямую не вызывают
    }
    else
        QOpenGLWidget::keyPressEvent(event);
}

void GLView::keyReleaseEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat())      // при удержании клавиши Qt присылает ложные отпускания
        return;

    if (scene->keyRelease(keyCode(event)))
    {
        updateTitle();
        update();
    }
}

void GLView::mousePressEvent(QMouseEvent *event)
{
    lastMouse = event->pos();
}

void GLView::mouseMoveEvent(QMouseEvent *event)
{
    QPoint delta = event->pos() - lastMouse;
    lastMouse = event->pos();

    if ((event->buttons() & Qt::LeftButton) && scene->mouseMove(delta.x(), delta.y()))
    {
        updateTitle();
        update();
    }
}

void GLView::wheelEvent(QWheelEvent *event)
{
    int steps = event->angleDelta().y() / 120;  // один щелчок колеса — 120 единиц
    if (scene->mouseWheel(steps))
    {
        updateTitle();
        update();
    }
}

void GLView::onTimer()
{
    float seconds = clock.restart() / 1000.0f;
    if (scene->animate(seconds))
    {
        updateTitle();
        update();
    }
}

int GLView::keyCode(QKeyEvent *event) const
{
    // Буквы определяются по физической клавише: при русской раскладке key() возвращает кириллицу
    int code = event->nativeVirtualKey();
    if (code >= Qt::Key_A && code <= Qt::Key_Z)
        return code;
    return event->key();
}

void GLView::updateTitle()
{
    QString title = scene->title();
    if (!title.isEmpty())
        setWindowTitle(title);
}
