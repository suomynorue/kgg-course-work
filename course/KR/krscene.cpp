#include "krscene.h"

#include <QtMath>

#include "geometry.h"
#include "terrain.h"

// Проекция
const float ZNEAR = 0.3f;
const float ZFAR = 4000.0f;
const float FOV[5] = {0.0f, 70.0f, 55.0f, 45.0f, 50.0f};   // угол обзора камер 1-4, градусы

// Обзорная камера
const QVector3D OVERVIEW_TARGET(12.0f, 1.0f, 0.0f);
const float OVERVIEW_AZIMUTH = 25.0f;
const float OVERVIEW_ELEVATION = 22.0f;
const float OVERVIEW_DISTANCE = 60.0f;
const float MOUSE_SPEED = 0.3f;     // градусов на пиксель
const float ZOOM_STEP = 4.0f;

// Камера слежения держится позади дрона и чуть выше него
const float CHASE_BACK = 4.5f;
const float CHASE_UP = 1.5f;

// Камера в траншее стоит на уровне глаз человека
const QVector2D TRENCH_CAMERA(30.0f, -4.0f);
const float EYE_LEVEL = 1.75f;

const float CAMERA_TILT_STEP = 5.0f;    // наклон бортовой камеры за щелчок колеса, градусы

// Солнце за облаками. Азимут отсчитывается от оси X к оси Z
const float SUN_AZIMUTH = 35.0f;
const float SUN_ELEVATION = 38.0f;

// Карта теней охватывает участок: квадрат со стороной 2 * SHADOW_HALF вокруг точки SHADOW_CENTER
const int SHADOW_MAP_SIZE = 4096;
const QVector3D SHADOW_CENTER(10.0f, 0.0f, 0.0f);
const float SHADOW_HALF = 62.0f;
const float SHADOW_DISTANCE = 100.0f;   // на таком расстоянии от центра стоит камера источника

// Свет солнца, небо и дымка заданы парой значений: днем и вечером.
// Промежуточные значения получаются смешиванием
const QVector3D SUN_AMBIENT[2] = {QVector3D(0.50f, 0.52f, 0.56f), QVector3D(0.19f, 0.21f, 0.29f)};
const QVector3D SUN_DIFFUSE[2] = {QVector3D(0.50f, 0.50f, 0.47f), QVector3D(0.09f, 0.09f, 0.14f)};
const QVector3D SUN_SPECULAR[2] = {QVector3D(0.30f, 0.30f, 0.30f), QVector3D(0.05f, 0.05f, 0.06f)};
const float DUSK_TIME = 4.0f;       // за сколько секунд день сменяется вечером

const float SKY_TURN = -0.105f;     // поворот панорамы: ее самое светлое место совпадает с солнцем
const QVector3D SKY_TINT[2] = {QVector3D(0.80f, 0.85f, 0.92f), QVector3D(0.23f, 0.26f, 0.35f)};
const QVector3D FOG_COLOR[2] = {QVector3D(0.47f, 0.50f, 0.54f), QVector3D(0.115f, 0.13f, 0.18f)};
const float FOG_DENSITY = 0.003f;

// Фонарь над дверью: желтоватый точечный источник
const PointLight LAMP = {QVector3D(-0.5f, 2.6f, 3.95f), 1.0f, 0.09f, 0.03f,
                         QVector3D(0.03f, 0.02f, 0.01f), QVector3D(1.0f, 0.72f, 0.35f), QVector3D(1.0f, 0.8f, 0.5f)};

// Прожектор дрона светит туда же, куда смотрит бортовая камера
const float SEARCHLIGHT_CUTOFF = 13.0f;
const float SEARCHLIGHT_OUTER = 19.0f;
const QVector3D SEARCHLIGHT_COLOR(1.5f, 1.5f, 1.4f);

// Карта теней прожектора: перспективная проекция чуть шире его конуса
const int SPOT_MAP_SIZE = 2048;
const float SPOT_FOV = 2.0f * SEARCHLIGHT_OUTER + 6.0f;
const float SPOT_NEAR = 0.3f;
const float SPOT_FAR = 80.0f;

const float TRUNK_RADIUS = 0.35f;   // ствол дерева как препятствие для дрона
const float TRUNK_HEIGHT = 6.0f;

// Обшивка траншеи
const float PANEL_LENGTH = 3.0f;
const float CORNER_GAP = 0.8f;

// Текстурные блоки
enum TextureUnit {UNIT_MATERIAL, UNIT_GRASS, UNIT_DRY_GRASS, UNIT_SOIL, UNIT_ROAD, UNIT_SHADOW, UNIT_SPOT_SHADOW};

// Значение между дневным pair[0] и вечерним pair[1]
static QVector3D mix(const QVector3D pair[2], float t)
{
    return pair[0] + (pair[1] - pair[0]) * t;
}


void KrScene::initialize()
{
    initializeOpenGLFunctions();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    lighting = std::make_unique<ShaderProgram>(":/shaders/scene.vert", ":/shaders/scene.frag");
    skyProgram = std::make_unique<ShaderProgram>(":/shaders/sky.vert", ":/shaders/sky.frag");
    depthProgram = std::make_unique<ShaderProgram>(":/shaders/depth.vert", ":/shaders/depth.frag");
    shadowMap = std::make_unique<ShadowMap>(SHADOW_MAP_SIZE);
    spotShadowMap = std::make_unique<ShadowMap>(SPOT_MAP_SIZE);

    createTerrain();
    createSky();
    createObjects();

    camera.setTarget(OVERVIEW_TARGET);
    camera.setDistanceLimits(10.0f, 150.0f);
    camera.setOrbit(OVERVIEW_AZIMUTH, OVERVIEW_ELEVATION, OVERVIEW_DISTANCE);

    // Направление на солнце переводится из углов в вектор
    float a = qDegreesToRadians(SUN_AZIMUTH);
    float e = qDegreesToRadians(SUN_ELEVATION);
    toSun = QVector3D(qCos(e) * qCos(a), qSin(e), qCos(e) * qSin(a));

    // Камера источника света смотрит на участок со стороны солнца. Лучи солнца параллельны,
    // поэтому проекция ортографическая
    QMatrix4x4 lightView, lightProjection;
    lightView.lookAt(SHADOW_CENTER + toSun * SHADOW_DISTANCE, SHADOW_CENTER, QVector3D(0.0f, 1.0f, 0.0f));
    lightProjection.ortho(-SHADOW_HALF, SHADOW_HALF, -SHADOW_HALF, SHADOW_HALF, 1.0f, 2.0f * SHADOW_DISTANCE);
    lightSpace = lightProjection * lightView;

    // Каждой текстурной переменной шейдера назначается свой текстурный блок
    lighting->use();
    lighting->setUniform("material.texture", UNIT_MATERIAL);
    lighting->setUniform("ground.grass", UNIT_GRASS);
    lighting->setUniform("ground.dryGrass", UNIT_DRY_GRASS);
    lighting->setUniform("ground.soil", UNIT_SOIL);
    lighting->setUniform("ground.road", UNIT_ROAD);
    lighting->setUniform("ground.roadZ", ROAD_Z);
    lighting->setUniform("ground.roadHalf", ROAD_HALF_WIDTH);
    lighting->setUniform("shadowMap", UNIT_SHADOW);
    lighting->setUniform("spotShadowMap", UNIT_SPOT_SHADOW);
    lighting->setUniform("lightSpace", lightSpace);
}

void KrScene::resize(int width, int height)
{
    aspect = float(width) / float(qMax(height, 1));
}

void KrScene::render()
{
    // Проход солнца: сцена рисуется со стороны солнца, в карту теней записывается глубина
    depthProgram->use();
    depthProgram->setUniform("time", time);
    depthProgram->setUniform("lightSpace", lightSpace);
    shadowMap->begin();
    renderTerrain(*depthProgram);
    renderObjects(*depthProgram, false);
    renderDrone(*depthProgram, false);
    shadowMap->end();

    // Проход прожектора: то же самое из объектива дрона. Свет расходится конусом,
    // поэтому проекция перспективная. Сам дрон в эту карту не рисуется: он позади прожектора
    if (searchlight)
    {
        QMatrix4x4 spotView, spotProjection;
        spotView.lookAt(drone.lensPosition(), drone.lensPosition() + drone.lensDirection(), QVector3D(0.0f, 1.0f, 0.0f));
        spotProjection.perspective(SPOT_FOV, 1.0f, SPOT_NEAR, SPOT_FAR);
        spotSpace = spotProjection * spotView;

        depthProgram->setUniform("lightSpace", spotSpace);
        spotShadowMap->begin();
        renderTerrain(*depthProgram);
        renderObjects(*depthProgram, false);
        spotShadowMap->end();
    }

    // Основной проход: изображение с выбранной камеры
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    updateCamera();
    renderSky();

    lighting->use();
    lighting->setUniform("projection", projection);
    lighting->setUniform("view", view);
    lighting->setUniform("campos", eye);
    lighting->setUniform("fogColor", mix(FOG_COLOR, evening));
    lighting->setUniform("fogDensity", FOG_DENSITY);
    lighting->setUniform("time", time);
    lighting->setUniform("spotSpace", spotSpace);
    shadowMap->bind(UNIT_SHADOW);
    spotShadowMap->bind(UNIT_SPOT_SHADOW);
    setLights();

    renderTerrain(*lighting);
    renderObjects(*lighting, false);
    renderDrone(*lighting, false);

    // Прозрачные части рисуются последними: их цвет смешивается с тем, что уже нарисовано за ними
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);      // прозрачное не заслоняет то, что будет нарисовано после него
    renderObjects(*lighting, true);
    renderDrone(*lighting, true);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

bool KrScene::keyPress(int key)
{
    if (keys.contains(key))     // при удержании клавиши Qt повторяет нажатие
        return false;
    keys.insert(key);

    if (key >= Qt::Key_1 && key <= Qt::Key_4)
        cameraMode = key - Qt::Key_0;
    else if (key == Qt::Key_T)
        eveningOn = !eveningOn;
    else if (key == Qt::Key_L)
        searchlight = !searchlight;
    return true;
}

bool KrScene::keyRelease(int key)
{
    keys.remove(key);
    return false;
}

bool KrScene::mouseMove(int dx, int dy)
{
    if (cameraMode != OVERVIEW)
        return false;

    // Движение мыши вправо поворачивает сцену вправо, вверх - опускает камеру
    float elevation = qBound(4.0f, camera.elevation() + dy * MOUSE_SPEED, 85.0f);
    camera.setOrbit(camera.azimuth() - dx * MOUSE_SPEED, elevation, camera.distance());
    return true;
}

bool KrScene::mouseWheel(int steps)
{
    if (cameraMode == OVERVIEW)
        camera.zoom(-steps * ZOOM_STEP);
    else
        drone.tiltCamera(steps * CAMERA_TILT_STEP);
    return true;
}

bool KrScene::animate(float seconds)
{
    seconds = qMin(seconds, 0.1f);      // после задержки кадра дрон не должен прыгать

    Controls controls;
    controls.forward = axis(Qt::Key_W, Qt::Key_S);
    controls.right = axis(Qt::Key_D, Qt::Key_A);
    controls.up = axis(Qt::Key_Space, Qt::Key_Shift);
    controls.turn = axis(Qt::Key_E, Qt::Key_Q);
    drone.update(controls, seconds);

    time += seconds;

    // Время суток меняется плавно
    float step = seconds / DUSK_TIME;
    evening += qBound(-step, (eveningOn ? 1.0f : 0.0f) - evening, step);
    return true;
}

QString KrScene::title() const
{
    const char *names[5] = {"", "бортовая", "слежение", "обзорная", "из траншеи"};
    QVector3D p = drone.position();
    return QString("Частный участок на юго-востоке | Камера %1: %2 | Высота %3 м | Скорость %4 м/с")
        .arg(cameraMode)
        .arg(names[cameraMode])
        .arg(p.y() - Terrain::height(p.x(), p.z()), 0, 'f', 1)
        .arg(drone.speed(), 0, 'f', 1);
}

void KrScene::createTerrain()
{
    QVector<QVector3D> vertices, normals, weights;
    QVector<GLuint> indices;
    Terrain::build(vertices, normals, weights, indices);

    terrain = std::make_unique<Mesh>();
    terrain->setPositions(vertices);
    terrain->setNormals(normals);
    terrain->setColors(weights);    // слот цвета занят долей грунта
    terrain->setIndices(indices);

    // Землю видно под острым углом, без анизотропной фильтрации она расплывается
    for (const char *name : {":/textures/grass.jpg", ":/textures/dry_grass.jpg", ":/textures/soil.jpg", ":/textures/road.jpg"})
        textures.get(name)->setAnisotropy(8.0f);
}

void KrScene::createSky()
{
    QVector<QVector3D> vertices, normals;
    QVector<GLuint> indices;
    Geometry::genSphere(vertices, normals, indices, 10.0f, 32, 16);

    sky = std::make_unique<Mesh>();
    sky->setPositions(vertices);
    sky->setIndices(indices);

    // На шве панорамы уменьшенные копии текстуры дали бы заметную линию, поэтому они отключены
    textures.get(":/textures/sky.jpg")->setFilters(GL_LINEAR, GL_LINEAR);
}

void KrScene::createObjects()
{
    for (const Placement &p : PLACEMENTS)
        addObject(p, 0.0f);

    for (const Placement &p : TREES)
    {
        addObject(p, 1.0f);
        if (QString(p.model).startsWith("tree"))    // кусты полету не мешают
            drone.addObstacle({p.x, p.z, TRUNK_RADIUS * p.scale, Terrain::height(p.x, p.z) + TRUNK_HEIGHT * p.scale});
    }

    // Блиндаж стоит на уровне земли над последними метрами траншеи, а высота рельефа там - это ее дно
    QMatrix4x4 matrix;
    matrix.translate(BLINDAGE.x(), Terrain::height(BLINDAGE.x(), BLINDAGE.y()) + Terrain::TRENCH_DEPTH, BLINDAGE.y());
    objects.append({model("blindage"), matrix, 0.0f});

    createRevetment();
}

void KrScene::createRevetment()
{
    // Вдоль каждого прямого участка траншеи обе стенки закрываются щитами из досок
    for (int i=1; i<Terrain::TRENCH.size(); i++)
    {
        QVector2D a = Terrain::TRENCH[i - 1];
        QVector2D b = Terrain::TRENCH[i];
        if (i == Terrain::TRENCH.size() - 1)
            b.setX(BLINDAGE.x() - BLINDAGE_HALF);   // под накатом блиндажа щиты не нужны

        QVector2D dir = (b - a).normalized();
        float angle = qRadiansToDegrees(qAtan2(-dir.y(), dir.x()));     // поворот, при котором щит идет вдоль участка
        float turn = qDegreesToRadians(angle);
        QVector2D face(qSin(turn), qCos(turn));                         // куда после поворота смотрит лицевая сторона щита

        // У поворотов щиты не ставятся, иначе они перекрыли бы соседний участок
        int count = int(((b - a).length() - 2.0f * CORNER_GAP) / PANEL_LENGTH);
        float start = ((b - a).length() - count * PANEL_LENGTH) / 2.0f;
        for (int k=0; k<count; k++)
        {
            QVector2D centre = a + dir * (start + (k + 0.5f) * PANEL_LENGTH);
            for (int side=-1; side<=1; side+=2)
            {
                // Щит стоит у стенки со стороны side и повернут лицом к оси траншеи
                QVector2D p = centre + face * side * (Terrain::TRENCH_HALF_WIDTH + 0.08f);
                QMatrix4x4 panel;
                panel.translate(p.x(), Terrain::height(centre.x(), centre.y()), p.y());
                panel.rotate(side < 0 ? angle : angle + 180.0f, 0.0f, 1.0f, 0.0f);
                objects.append({model("revetment"), panel, 0.0f});
            }
        }
    }
}

void KrScene::addObject(const Placement &p, float sway)
{
    // Матрицы применяются к вершине в порядке, обратном записи
    QMatrix4x4 matrix;
    matrix.translate(p.x, Terrain::height(p.x, p.z), p.z);  // 4) положение в сцене, высота берется из рельефа
    matrix.rotate(p.angle, 0.0f, 1.0f, 0.0f);               // 3) поворот вокруг вертикали
    matrix.rotate(p.tilt, 1.0f, 0.0f, 0.0f);                // 2) наклон
    matrix.scale(p.scale);                                  // 1) масштаб
    objects.append({model(p.model), matrix, sway});
}

void KrScene::updateCamera()
{
    const QVector3D up(0.0f, 1.0f, 0.0f);
    QVector3D target;

    if (cameraMode == ONBOARD)
    {
        eye = drone.lensPosition();
        target = eye + drone.lensDirection();
    }
    else if (cameraMode == CHASE)
    {
        eye = drone.position() - drone.forward() * CHASE_BACK + up * CHASE_UP;
        eye.setY(qMax(eye.y(), Terrain::height(eye.x(), eye.z()) + 0.4f));  // камера не уходит под землю
        target = drone.position() + drone.forward();
    }
    else if (cameraMode == OVERVIEW)
    {
        eye = camera.position();
        target = OVERVIEW_TARGET;
    }
    else
    {
        float floor = Terrain::height(TRENCH_CAMERA.x(), TRENCH_CAMERA.y());
        eye = QVector3D(TRENCH_CAMERA.x(), floor + EYE_LEVEL, TRENCH_CAMERA.y());
        target = drone.position();      // камера следит за дроном
    }

    view.setToIdentity();
    view.lookAt(eye, target, up);
    projection.setToIdentity();
    projection.perspective(FOV[cameraMode], aspect, ZNEAR, ZFAR);
}

void KrScene::setLights()
{
    // Свет идет от солнца к сцене
    setDirLight({-toSun, mix(SUN_AMBIENT, evening), mix(SUN_DIFFUSE, evening), mix(SUN_SPECULAR, evening)});

    // Фонарь горит всегда и слегка мерцает; днем его свет почти незаметен
    PointLight lamp = LAMP;
    float flicker = 0.9f + 0.1f * qSin(time * 13.0f) * qSin(time * 7.3f);
    lamp.diffuse *= flicker;
    lamp.specular *= flicker;
    setPointLight(0, lamp);
    lighting->setUniform("lights.numPLights", 1);

    SpotLight spot;
    spot.position = drone.lensPosition();
    spot.direction = drone.lensDirection();
    spot.cutOff = qCos(qDegreesToRadians(SEARCHLIGHT_CUTOFF));
    spot.outerCutOff = qCos(qDegreesToRadians(SEARCHLIGHT_OUTER));
    spot.constant = 1.0f;
    spot.linear = 0.03f;
    spot.quadratic = 0.004f;
    spot.ambient = QVector3D(0.0f, 0.0f, 0.0f);
    spot.diffuse = SEARCHLIGHT_COLOR;
    spot.specular = SEARCHLIGHT_COLOR;
    setSpotLight(0, spot);
    lighting->setUniform("lights.numSLights", searchlight ? 1 : 0);
}

void KrScene::renderSky()
{
    glDepthMask(GL_FALSE);      // купол рисуется первым и не записывается в буфер глубины

    skyProgram->use();
    skyProgram->setUniform("projection", projection);
    skyProgram->setUniform("view", view);
    skyProgram->setUniform("turn", SKY_TURN);
    skyProgram->setUniform("tint", mix(SKY_TINT, evening));
    skyProgram->setUniform("fogColor", mix(FOG_COLOR, evening));
    textures.get(":/textures/sky.jpg")->bind(0);
    sky->draw(GL_TRIANGLES);

    glDepthMask(GL_TRUE);
}

void KrScene::renderTerrain(ShaderProgram &program)
{
    textures.get(":/textures/grass.jpg")->bind(UNIT_GRASS);
    textures.get(":/textures/dry_grass.jpg")->bind(UNIT_DRY_GRASS);
    textures.get(":/textures/soil.jpg")->bind(UNIT_SOIL);
    textures.get(":/textures/road.jpg")->bind(UNIT_ROAD);

    // В шейдере карты теней переменных материала нет, запись в них там ничего не делает
    program.setUniform("terrain", 1);
    program.setUniform("sway", 0.0f);
    program.setUniform("model", QMatrix4x4());              // рельеф задан сразу в координатах сцены
    program.setUniform("material.specular", QVector3D(0.0f, 0.0f, 0.0f));       // земля не блестит
    program.setUniform("material.shininess", 1.0f);
    program.setUniform("material.emission", QVector3D(0.0f, 0.0f, 0.0f));
    program.setUniform("material.opacity", 1.0f);
    terrain->draw(GL_TRIANGLES);
    program.setUniform("terrain", 0);
}

void KrScene::renderObjects(ShaderProgram &program, bool transparent)
{
    for (const Object &object : objects)
    {
        program.setUniform("model", object.matrix);
        program.setUniform("sway", object.sway);
        object.model->draw(program, transparent);
    }
}

void KrScene::renderDrone(ShaderProgram &program, bool transparent)
{
    // Составной объект: у корпуса, камеры и каждого винта своя матрица моделирования
    program.setUniform("sway", 0.0f);
    program.setUniform("model", drone.bodyMatrix());
    model("drone_body")->draw(program, transparent);
    program.setUniform("model", drone.cameraMatrix());
    model("drone_camera")->draw(program, transparent);

    for (int i=0; i<4; i++)
    {
        program.setUniform("model", drone.propellerMatrix(i));
        model("drone_prop")->draw(program, transparent);
        model("drone_disc")->draw(program, transparent);    // полупрозрачный круг на месте быстро вращающихся лопастей
    }
}

Model *KrScene::model(const QString &name)
{
    auto it = models.find(name);
    if (it == models.end())
        it = models.emplace(name, std::make_unique<Model>(":/models/" + name + ".obj", textures)).first;
    return it->second.get();
}

float KrScene::axis(int plusKey, int minusKey) const
{
    return float(keys.contains(plusKey)) - float(keys.contains(minusKey));
}

void KrScene::setDirLight(const DirLight &light)
{
    lighting->setUniform("lights.dirLight.direction", light.direction);
    lighting->setUniform("lights.dirLight.ambient", light.ambient);
    lighting->setUniform("lights.dirLight.diffuse", light.diffuse);
    lighting->setUniform("lights.dirLight.specular", light.specular);
}

void KrScene::setPointLight(int i, const PointLight &light)
{
    // Имя поля записывается полностью: с индексом элемента и точкой
    QByteArray name = "lights.pointLights[" + QByteArray::number(i) + "].";
    lighting->setUniform(name + "position", light.position);
    lighting->setUniform(name + "constant", light.constant);
    lighting->setUniform(name + "linear", light.linear);
    lighting->setUniform(name + "quadratic", light.quadratic);
    lighting->setUniform(name + "ambient", light.ambient);
    lighting->setUniform(name + "diffuse", light.diffuse);
    lighting->setUniform(name + "specular", light.specular);
}

void KrScene::setSpotLight(int i, const SpotLight &light)
{
    QByteArray name = "lights.spotLights[" + QByteArray::number(i) + "].";
    lighting->setUniform(name + "position", light.position);
    lighting->setUniform(name + "direction", light.direction);
    lighting->setUniform(name + "cutOff", light.cutOff);
    lighting->setUniform(name + "outerCutOff", light.outerCutOff);
    lighting->setUniform(name + "constant", light.constant);
    lighting->setUniform(name + "linear", light.linear);
    lighting->setUniform(name + "quadratic", light.quadratic);
    lighting->setUniform(name + "ambient", light.ambient);
    lighting->setUniform(name + "diffuse", light.diffuse);
    lighting->setUniform(name + "specular", light.specular);
}
