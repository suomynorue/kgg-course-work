#include "model.h"

// Часть без текстуры получает белую: в шейдере цвет материала умножается на цвет текстуры
const char *WHITE_TEXTURE = ":/textures/white.png";

Texture *TextureStore::get(const QString &fileName)
{
    auto it = textures.find(fileName);
    if (it == textures.end())
        it = textures.emplace(fileName, std::make_unique<Texture>(fileName)).first;
    return it->second.get();
}

Model::Model(const QString &fileName, TextureStore &textures)
{
    ObjModel model;
    model.load(fileName);   // при ошибке массивы пусты и модель не выводится

    mesh.setPositions(model.positions());
    mesh.setNormals(model.normals());
    mesh.setTexCoords(model.texCoords());
    mesh.setIndices(model.indices());

    parts = model.parts();
    for (const ObjPart &part : parts)
        partTextures.append(textures.get(part.texture.isEmpty() ? WHITE_TEXTURE : part.texture));
}

void Model::draw(ShaderProgram &program, bool transparent)
{
    // Каждая часть модели - участок массива индексов со своим материалом
    for (int i=0; i<parts.size(); i++)
    {
        const ObjPart &part = parts[i];
        if ((part.opacity < 1.0f) != transparent)
            continue;

        partTextures[i]->bind(0);
        program.setUniform("material.color", part.color);
        program.setUniform("material.specular", part.specular);
        program.setUniform("material.shininess", part.shininess);
        program.setUniform("material.emission", part.emission);
        program.setUniform("material.opacity", part.opacity);
        mesh.drawRange(GL_TRIANGLES, part.first, part.count);
    }
}
