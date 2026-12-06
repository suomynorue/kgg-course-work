#ifndef KRSCENE_H
#define KRSCENE_H

#include <QOpenGLFunctions_3_3_Core>
#include <QMatrix4x4>
#include <QSet>
#include <map>
#include <memory>

#include "scene.h"
#include "shaderprogram.h"
#include "mesh.h"
#include "camera.h"
#include "model.h"
#include "drone.h"
#include "shadowmap.h"
#include "layout.h"

// Структуры совпадают со структурами фрагментного шейдера scene.frag
struct DirLight
{
    QVector3D direction;
    QVector3D ambient;
    QVector3D diffuse;
    QVector3D specular;
};

struct PointLight
{
    QVector3D position;
    float constant;
    float linear;
    float quadratic;
    QVector3D ambient;
    QVector3D diffuse;
    QVector3D specular;
};

struct SpotLight
{
    QVector3D position;
    QVector3D direction;
    float cutOff;           // косинус внутреннего угла конуса
    float outerCutOff;      // косинус внешнего угла конуса
    float constant;
    float linear;
    float quadratic;
    QVector3D ambient;
    QVector3D diffuse;
    QVector3D specular;
};

// Неподвижный объект сцены: модель, ее матрица моделирования и размах качания на ветру
struct Object
{
    Model *model;
    QMatrix4x4 matrix;
    float sway;
};

// Курсовая работа. Трехмерная сцена «Частный участок на юго-востоке».
// Дрон: W/S - вперед и назад, A/D - влево и вправо, Q/E - поворот, пробел/Shift - вверх и вниз.
// Камеры: 1 - бортовая, 2 - слежение, 3 - обзорная (мышь и колесо), 4 - из траншеи.
// T - день или вечер, L - прожектор дрона, колесо мыши - наклон бортовой камеры.
class KrScene : public Scene, protected QOpenGLFunctions_3_3_Core
{
public:
    void initialize() override;
    void resize(int width, int height) override;
    void render() override;
    bool keyPress(int key) override;
    bool keyRelease(int key) override;
    bool mouseMove(int dx, int dy) override;
    bool mouseWheel(int steps) override;
    bool animate(float seconds) override;
    QString title() const override;

private:
    enum CameraMode {ONBOARD = 1, CHASE, OVERVIEW, TRENCH};

    void createTerrain();
    void createSky();
    void createObjects();
    void createRevetment();
    void addObject(const Placement &p, float sway);

    void updateCamera();    // матрицы и положение выбранной камеры
    void setLights();       // источники света для текущего времени суток

    // Рельеф, объекты и дрон рисуются дважды: сначала в карту теней, потом на экран.
    // Поэтому шейдерная программа передается параметром
    void renderSky();
    void renderTerrain(ShaderProgram &program);
    void renderObjects(ShaderProgram &program, bool transparent);
    void renderDrone(ShaderProgram &program, bool transparent);

    Model *model(const QString &name);      // модель по названию файла; каждая загружается один раз
    float axis(int plusKey, int minusKey) const;    // команда оператора по паре клавиш: -1, 0 или 1

    void setDirLight(const DirLight &light);
    void setPointLight(int i, const PointLight &light);
    void setSpotLight(int i, const SpotLight &light);

    std::unique_ptr<ShaderProgram> lighting;    // создаются в initialize, когда контекст OpenGL уже есть
    std::unique_ptr<ShaderProgram> skyProgram;
    std::unique_ptr<ShaderProgram> depthProgram;
    std::unique_ptr<ShadowMap> shadowMap;       // карта теней солнца
    std::unique_ptr<ShadowMap> spotShadowMap;   // карта теней прожектора дрона
    std::unique_ptr<Mesh> terrain;
    std::unique_ptr<Mesh> sky;
    TextureStore textures;
    std::map<QString, std::unique_ptr<Model>> models;
    QVector<Object> objects;

    Drone drone;
    QSet<int> keys;         // клавиши, нажатые в данный момент

    Camera camera;          // обзорная камера
    int cameraMode = CHASE;
    float aspect = 1.0f;    // отношение ширины окна к высоте
    QMatrix4x4 view;        // матрицы и положение текущей камеры
    QMatrix4x4 projection;
    QVector3D eye;

    QVector3D toSun;            // единичный вектор от сцены к солнцу
    QMatrix4x4 lightSpace;      // вид и проекция со стороны солнца
    QMatrix4x4 spotSpace;       // вид и проекция из прожектора дрона

    float time = 0.0f;          // время с запуска, секунды
    bool eveningOn = false;     // выбранное время суток
    float evening = 0.0f;       // 0 - день, 1 - вечер; меняется плавно
    bool searchlight = false;   // прожектор дрона
};
#endif // KRSCENE_H
