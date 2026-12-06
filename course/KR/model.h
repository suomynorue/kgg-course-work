#ifndef MODEL_H
#define MODEL_H

#include <QVector>
#include <map>
#include <memory>

#include "mesh.h"
#include "objmodel.h"
#include "shaderprogram.h"
#include "texture.h"

// Хранилище текстур: каждый файл загружается один раз, сколько бы моделей его ни использовало
class TextureStore
{
public:
    Texture *get(const QString &fileName);

private:
    std::map<QString, std::unique_ptr<Texture>> textures;
};

// Модель из файла *.obj, готовая к рисованию: сетка в видеопамяти, части и их текстуры.
// Создавать только при активном контексте OpenGL.
class Model
{
public:
    Model(const QString &fileName, TextureStore &textures);

    void draw(ShaderProgram &program, bool transparent);    // нарисовать непрозрачные или прозрачные части

private:
    Mesh mesh;
    QVector<ObjPart> parts;
    QVector<Texture *> partTextures;    // текстура каждой части
};
#endif // MODEL_H
