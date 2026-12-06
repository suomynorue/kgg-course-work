#include "objmodel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QDebug>

bool ObjModel::load(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qWarning() << "Не удалось открыть файл модели" << fileName;
        return false;
    }

    filePositions.clear();
    fileTexCoords.clear();
    fileNormals.clear();
    vertices.clear();
    vertexNormals.clear();
    vertexTexCoords.clear();
    triangles.clear();
    vertexIndex.clear();
    modelParts.clear();
    materials.clear();

    QTextStream in(&file);
    while (!in.atEnd())
    {
        QStringList tokens = in.readLine().split(' ', Qt::SkipEmptyParts);
        if (tokens.isEmpty())
            continue;

        if (tokens[0] == "v" && tokens.size() >= 4)     // координаты вершины
            filePositions.append(QVector3D(tokens[1].toFloat(), tokens[2].toFloat(), tokens[3].toFloat()));
        else if (tokens[0] == "vt" && tokens.size() >= 3)   // текстурные координаты
            fileTexCoords.append(QVector2D(tokens[1].toFloat(), tokens[2].toFloat()));
        else if (tokens[0] == "vn" && tokens.size() >= 4)   // нормаль
            fileNormals.append(QVector3D(tokens[1].toFloat(), tokens[2].toFloat(), tokens[3].toFloat()));
        else if (tokens[0] == "mtllib" && tokens.size() >= 2)   // файл материалов лежит рядом с моделью
            loadMaterials(QFileInfo(fileName).path() + "/" + tokens[1]);
        else if (tokens[0] == "usemtl" && tokens.size() >= 2)   // следующие грани относятся к новой части
        {
            ObjPart part = materials.value(tokens[1]);
            part.material = tokens[1];
            part.first = triangles.size();
            modelParts.append(part);
        }
        else if (tokens[0] == "f")
        {
            if (modelParts.isEmpty())       // файл без материалов: вся модель - одна часть
                modelParts.append(ObjPart());
            if (!addFace(tokens))
            {
                qWarning() << "Ошибка в грани файла" << fileName;
                return false;
            }
            modelParts.last().count = triangles.size() - modelParts.last().first;
        }
        // остальные токены (#, o, g, s) не используются
    }
    file.close();

    return !vertices.isEmpty() && !triangles.isEmpty();
}

const QVector<QVector3D> &ObjModel::positions() const
{
    return vertices;
}

const QVector<QVector3D> &ObjModel::normals() const
{
    return vertexNormals;
}

const QVector<QVector2D> &ObjModel::texCoords() const
{
    return vertexTexCoords;
}

const QVector<GLuint> &ObjModel::indices() const
{
    return triangles;
}

const QVector<ObjPart> &ObjModel::parts() const
{
    return modelParts;
}

float ObjModel::radius() const
{
    float result = 0.0f;
    for (const QVector3D &v : vertices)
        result = qMax(result, v.length());
    return result;
}

bool ObjModel::addFace(const QStringList &tokens)
{
    if (tokens.size() < 4)      // токен f и минимум три вершины
        return false;

    QVector<GLuint> face;
    for (int i=1; i<tokens.size(); i++)
    {
        // Одинаковые записи v/vt/vn дают одну и ту же вершину, новая запись - новую
        if (!vertexIndex.contains(tokens[i]))
        {
            // вершина грани записана как v, v/vt, v//vn или v/vt/vn; индексы в файле начинаются с 1
            int v = tokens[i].section('/', 0, 0).toInt();
            int vt = tokens[i].section('/', 1, 1).toInt();
            int vn = tokens[i].section('/', 2, 2).toInt();
            if (v < 1 || v > filePositions.size() || vt > fileTexCoords.size() || vn > fileNormals.size())
                return false;

            vertexIndex[tokens[i]] = vertices.size();
            vertices.append(filePositions[v - 1]);
            vertexTexCoords.append(vt > 0 ? fileTexCoords[vt - 1] : QVector2D());   // индекса нет - нулевой вектор
            vertexNormals.append(vn > 0 ? fileNormals[vn - 1] : QVector3D());
        }
        face.append(vertexIndex[tokens[i]]);
    }

    // грань рассматривается как веер треугольников
    for (int i=2; i<face.size(); i++)
        triangles << face[0] << face[i - 1] << face[i];
    return true;
}

void ObjModel::loadMaterials(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qWarning() << "Не удалось открыть файл материалов" << fileName;
        return;
    }

    QString name;   // материал, описание которого читается
    QTextStream in(&file);
    while (!in.atEnd())
    {
        QStringList tokens = in.readLine().split(' ', Qt::SkipEmptyParts);
        if (tokens.size() < 2)
            continue;

        if (tokens[0] == "newmtl")
            name = tokens[1];
        else if (tokens[0] == "Kd" && tokens.size() >= 4)   // диффузный цвет
            materials[name].color = QVector3D(tokens[1].toFloat(), tokens[2].toFloat(), tokens[3].toFloat());
        else if (tokens[0] == "Ks" && tokens.size() >= 4)   // цвет блика
            materials[name].specular = QVector3D(tokens[1].toFloat(), tokens[2].toFloat(), tokens[3].toFloat());
        else if (tokens[0] == "Ns")                         // степень блеска
            materials[name].shininess = tokens[1].toFloat();
        else if (tokens[0] == "Ke" && tokens.size() >= 4)   // собственное свечение
            materials[name].emission = QVector3D(tokens[1].toFloat(), tokens[2].toFloat(), tokens[3].toFloat());
        else if (tokens[0] == "d")                          // непрозрачность
            materials[name].opacity = tokens[1].toFloat();
        else if (tokens[0] == "map_Kd")                     // текстура задана путем относительно файла материалов
            materials[name].texture = QDir::cleanPath(QFileInfo(fileName).path() + "/" + tokens[1]);
    }
    file.close();
}
