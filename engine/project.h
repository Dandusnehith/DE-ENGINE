#pragma once
#include <QImage>
#include <QtCore>
namespace de {
using Json = QJsonObject;
inline QString id() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}
void require(bool ok, QString why);
QByteArray read(const QString& path);
Json document(const QString& path);
void write(const QString& path, const QByteArray& bytes);
void store(const QString& path, const Json& obj);
void copyTree(QString from, QString to);
QString safeName(QString name);
struct Entity {
    QString prefab;
    Json inherited;
    QString uid = id(), name = "Sprite", tag, sprite, flow, lua, audio, text, color = "#ffffff",
            body = "None", shape = "None";
    double x = 320, y = 180, w = 32, h = 32, angle = 0, opacity = 1, gravity = 1, friction = .2, bounce = 0,
           volume = .7, fps = 8;
    double cameraZoom = 1, parallax = 1;
    double lifetime = .6, particleSpeed = 75, particleGravity = 150, particleAngle = -90, spread = 360,
           particleSize = 3, emission = 0;
    QString particleColor = "#ffe988";
    bool camera = false;
    int layer = 0, frames = 1, burst = 0, font = 16;
    bool visible = true, locked = false, sensor = false, flip = false, loop = false, autoplay = false,
         screen = false;
    QRectF bounds() const { return {x - w / 2, y - h / 2, w, h}; }
    Json json() const;
    static Entity load(Json);
};
struct Scene {
    QList<Entity> entities;
    QString background = "#192036";
    int width = 640, height = 360;
    Json json() const;
    static Scene load(Json);
};
struct Project {
    QString file, root, name;
    QSize resolution;
    Scene scene;
    QMap<QString, QString> assets;
    QString path(QString relative) const;
    QString asset(QString key) const;
    QString add(QString source, QString folder = "Assets");
    void saveIndex() const;
    void saveScene() const;
    void validate() const;
    Json prefabDefaults(QString key) const;
    Entity instantiate(QString key) const;
    void resolveInstances();
    void applyInstance(int index);
    QString savePrefab(const Entity&, QString name);
    static Project open(QString file);
    static Project create(QString folder, QString name, QSize size, QString source = {});
    void index() const;
};
struct Images {
    QHash<QString, QImage> cache;
    const QImage& get(const Project&, QString key);
    const QImage& tinted(const Project&, QString key, QString color);
};
} // namespace de
