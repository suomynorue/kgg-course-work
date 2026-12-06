#include "camera.h"

#include <QtMath>

void Camera::setPerspective(float fov, float zNear, float zFar)
{
    fieldOfView = fov;
    nearPlane = zNear;
    farPlane = zFar;
}

void Camera::setAspect(float aspect)
{
    aspectRatio = aspect;
}

void Camera::setTarget(const QVector3D &point)
{
    target = point;
}

void Camera::setOrbit(float azimuth, float elevation, float distance)
{
    azimuthAngle = azimuth;
    elevationAngle = elevation;
    orbitDistance = qBound(minDistance, distance, maxDistance);
}

void Camera::setDistanceLimits(float minimum, float maximum)
{
    minDistance = minimum;
    maxDistance = maximum;
    orbitDistance = qBound(minDistance, orbitDistance, maxDistance);
}

void Camera::orbit(float degrees)
{
    azimuthAngle += degrees;
    if (azimuthAngle >= 360.0f)     // угол удерживается в диапазоне [0, 360)
        azimuthAngle -= 360.0f;
    else if (azimuthAngle < 0.0f)
        azimuthAngle += 360.0f;
}

void Camera::zoom(float delta)
{
    orbitDistance = qBound(minDistance, orbitDistance + delta, maxDistance);
}

float Camera::azimuth() const
{
    return azimuthAngle;
}

float Camera::elevation() const
{
    return elevationAngle;
}

float Camera::distance() const
{
    return orbitDistance;
}

QVector3D Camera::position() const
{
    // переход от сферических координат к декартовым
    float a = qDegreesToRadians(azimuthAngle);
    float e = qDegreesToRadians(elevationAngle);
    QVector3D direction(qCos(e) * qSin(a), qSin(e), qCos(e) * qCos(a));
    return target + direction * orbitDistance;
}

QVector3D Camera::right() const
{
    QVector3D forward = target - position();
    return QVector3D::crossProduct(forward, up).normalized();
}

QMatrix4x4 Camera::viewMatrix() const
{
    QMatrix4x4 view;
    view.lookAt(position(), target, up);
    return view;
}

QMatrix4x4 Camera::projectionMatrix() const
{
    QMatrix4x4 projection;
    projection.perspective(fieldOfView, aspectRatio, nearPlane, farPlane);
    return projection;
}
