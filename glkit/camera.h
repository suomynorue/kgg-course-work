#ifndef CAMERA_H
#define CAMERA_H

#include <QMatrix4x4>
#include <QVector3D>

// Камера, которая движется по окружности вокруг точки target и всегда направлена на нее.
// Положение задается азимутом, углом возвышения и расстоянием.
class Camera
{
public:
    void setPerspective(float fov, float zNear, float zFar);    // параметры проекции; fov в градусах
    void setAspect(float aspect);                               // отношение ширины окна к высоте

    void setTarget(const QVector3D &point);                     // точка, на которую направлена камера
    void setOrbit(float azimuth, float elevation, float distance);  // положение камеры; углы в градусах
    void setDistanceLimits(float minimum, float maximum);       // допустимое расстояние до target

    void orbit(float degrees);      // объезд вокруг target
    void zoom(float delta);         // изменение расстояния до target

    float azimuth() const;
    float elevation() const;
    float distance() const;
    QVector3D position() const;     // координаты камеры в сцене
    QVector3D right() const;        // единичный вектор вправо относительно камеры

    QMatrix4x4 viewMatrix() const;          // матрица представления
    QMatrix4x4 projectionMatrix() const;    // матрица проецирования

private:
    QVector3D target = QVector3D(0.0f, 0.0f, 0.0f);
    QVector3D up = QVector3D(0.0f, 1.0f, 0.0f);     // направление "верх"

    float azimuthAngle = 0.0f;      // угол вокруг оси Y, отсчитывается от оси Z
    float elevationAngle = 0.0f;    // угол над плоскостью XZ
    float orbitDistance = 5.0f;
    float minDistance = 0.0f;
    float maxDistance = 1000.0f;

    float fieldOfView = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;
    float aspectRatio = 1.0f;
};
#endif // CAMERA_H
