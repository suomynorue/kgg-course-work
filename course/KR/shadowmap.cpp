#include "shadowmap.h"

ShadowMap::ShadowMap(int size)
    : size(size)
{
    initializeOpenGLFunctions();

    // Текстура, в каждой точке которой хранится одно число - глубина
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    // За краями карты глубина считается наибольшей: там тени нет
    const float border[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    // Буфер кадра, у которого вместо экрана эта текстура, а цвета нет вовсе
    GLint current;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &current);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, current);
}

ShadowMap::~ShadowMap()
{
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &texture);
}

void ShadowMap::begin()
{
    // Окно Qt рисует не прямо на экран, а в свой буфер кадра; его номер и область вывода нужно запомнить
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &screenFbo);
    glGetIntegerv(GL_VIEWPORT, screenViewport);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, size, size);
    glClear(GL_DEPTH_BUFFER_BIT);

    // Глубина записывается с небольшим сдвигом от источника, иначе поверхность затеняла бы саму себя
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);
}

void ShadowMap::end()
{
    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, screenFbo);
    glViewport(screenViewport[0], screenViewport[1], screenViewport[2], screenViewport[3]);
}

void ShadowMap::bind(int unit)
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
}
