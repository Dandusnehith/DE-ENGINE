#include "project.h"
#include <QtSql>
namespace de {
void require(bool ok, QString why) {
    if (!ok)
        throw std::runtime_error(why.toStdString());
}
QByteArray read(const QString& path) {
    QFile f(path);
    require(f.open(QFile::ReadOnly), path + ": " + f.errorString());
    require(f.size() <= 64 * 1024 * 1024, "File too large: " + path);
    return f.readAll();
}
Json document(const QString& path) {
    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(read(path), &err);
    require(doc.isObject(), path + ": " + err.errorString());
    auto obj = doc.object();
    require(obj["format"].toInt() == 1, "Unsupported format: " + path);
    return obj;
}
void write(const QString& path, const QByteArray& bytes) {
    QSaveFile f(path);
    require(f.open(QFile::WriteOnly) && f.write(bytes) == bytes.size() && f.commit(),
            path + ": " + f.errorString());
}
void store(const QString& path, const Json& obj) {
    write(path, QJsonDocument(obj).toJson());
}
QString safeName(QString name) {
    static QRegularExpression invalid(R"([<>:"/\\|?*\x00-\x1f]|[. ]$|^(con|prn|aux|nul|com\d|lpt\d)(\.|$))",
                                      QRegularExpression::CaseInsensitiveOption);
    require(!name.trimmed().isEmpty() && !name.contains(invalid) && name.size() <= 96,
            "Invalid Windows file name: " + name);
    return name;
}
void copyTree(QString from, QString to) {
    require(QDir(from).exists() && QDir().mkpath(to), "Cannot copy " + from);
    QDirIterator it(from, QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        auto src = it.next();
        auto dst = to + "/" + QDir(from).relativeFilePath(src);
        require(QDir().mkpath(QFileInfo(dst).path()) && QFile::copy(src, dst), "Copy failed: " + dst);
    }
}
#define STRINGS(F)                                                                                         \
    F(uid)                                                                                                 \
    F(name) F(tag) F(sprite) F(flow) F(lua) F(audio) F(text) F(color) F(body) F(shape) F(particleColor)
#define NUMBERS(F)                                                                                         \
    F(x)                                                                                                   \
    F(y) F(w) F(h) F(angle) F(opacity) F(gravity) F(friction) F(bounce) F(volume) F(fps) F(cameraZoom)     \
        F(parallax) F(lifetime) F(particleSpeed) F(particleGravity) F(particleAngle) F(spread)             \
            F(particleSize) F(emission)
#define INTS(F) F(layer) F(frames) F(burst) F(font)
#define FLAGS(F) F(visible) F(locked) F(sensor) F(flip) F(loop) F(autoplay) F(screen) F(camera)
Json Entity::json() const {
    Json o;
#define SAVE(k) o[#k] = k;
    STRINGS(SAVE) NUMBERS(SAVE) INTS(SAVE) FLAGS(SAVE) if (!prefab.isEmpty()) {
        o["prefab"] = prefab;
        o["inherited"] = inherited;
    }
    return o;
}
Entity Entity::load(Json o) {
    Entity e;
#define STR(k) e.k = o[#k].toString(e.k);
#define NUM(k) e.k = o[#k].toDouble(e.k);
#define INTVAL(k) e.k = o[#k].toInt(e.k);
#define FLAG(k) e.k = o[#k].toBool(e.k);
    STRINGS(STR) NUMBERS(NUM) INTS(INTVAL) FLAGS(FLAG) e.prefab = o["prefab"].toString();
    e.inherited = o["inherited"].toObject();
    require(!o["uid"].toString().isEmpty() && e.w >= 1 && e.h >= 1 && e.w <= 32768 && e.h <= 32768 &&
                qAbs(e.x) <= 1e6 && qAbs(e.y) <= 1e6 && e.frames >= 1 && e.frames <= 4096 && e.fps >= 0 &&
                e.fps <= 240 && e.burst >= 0 && e.burst <= 1000 && e.friction >= 0 && e.friction <= 10 &&
                e.bounce >= 0 && e.bounce <= 1 && qAbs(e.gravity) <= 100 && e.cameraZoom >= .1 &&
                e.cameraZoom <= 20 && qAbs(e.parallax) <= 10 && e.emission >= 0 && e.emission <= 500 &&
                e.lifetime >= .01 && e.lifetime <= 60 && e.particleSize >= .1 && e.particleSize <= 512 &&
                qAbs(e.particleSpeed) <= 5000 && qAbs(e.particleGravity) <= 5000 && e.font >= 1 &&
                e.font <= 256 && qAbs(e.angle) <= 1e7 && e.opacity >= 0 && e.opacity <= 1 &&
                e.volume >= 0 && e.volume <= 1 &&
                QStringList{"None", "Dynamic", "Static", "Kinematic"}.contains(e.body) &&
                QStringList{"None", "Box", "Circle"}.contains(e.shape),
            "Invalid components on " + e.name);
    return e;
}
Json Scene::json() const {
    QJsonArray list;
    for (auto& e : entities)
        list.append(e.json());
    return {{"format", 1},
            {"width", width},
            {"height", height},
            {"background", background},
            {"entities", list}};
}
Scene Scene::load(Json o) {
    Scene s;
    s.width = o["width"].toInt(640);
    s.height = o["height"].toInt(360);
    s.background = o["background"].toString(s.background);
    require(s.width > 0 && s.height > 0 && s.width <= 8192 && s.height <= 8192 && o["entities"].isArray(),
            "Invalid scene");
    QSet<QString> keys;
    for (auto item : o["entities"].toArray()) {
        auto e = Entity::load(item.toObject());
        require(!keys.contains(e.uid), "Duplicate entity ID");
        keys.insert(e.uid);
        s.entities.append(e);
    }
    return s;
}
QString Project::path(QString rel) const {
    rel = QDir::fromNativeSeparators(rel);
    require(!rel.isEmpty() && !rel.contains(':') && !rel.startsWith('/') && QDir::cleanPath(rel) == rel,
            "Unsafe resource: " + rel);
    QString result = root;
    for (auto part : rel.split('/')) {
        result += "/" + safeName(part);
        QFileInfo info(result);
        require(!info.isSymLink() && !info.isJunction(), "Linked resource: " + rel);
    }
    return result;
}
QString Project::asset(QString key) const {
    require(assets.contains(key), "Unknown asset: " + key);
    return path(assets[key]);
}
void Project::validate() const {
    for (auto it = assets.begin(); it != assets.end(); ++it) {
        auto rel = it.value();
        require(QStringList{"Assets", "Scripts", "VisualScripts", "Prefabs", "Animations", "UI"}.contains(
                    rel.section('/', 0, 0)) &&
                    QFileInfo(asset(it.key())).isFile(),
                "Missing or invalid asset: " + rel);
    }
    for (auto& e : scene.entities)
        for (auto& key : {e.sprite, e.lua, e.flow, e.audio, e.prefab})
            require(key.isEmpty() || assets.contains(key), e.name + ": missing " + key);
}
Project Project::open(QString file) {
    Project p;
    p.file = QFileInfo(file).absoluteFilePath();
    p.root = QFileInfo(p.file).absolutePath();
    auto m = document(p.file);
    require(m["engine"] == "0.1" || m["engine"] == "0.2" || m["engine"] == "0.3",
            "This project requires engine " + m["engine"].toString());
    p.name = safeName(m["name"].toString());
    p.resolution = {m["width"].toInt(), m["height"].toInt()};
    require(p.resolution.width() >= 320 && p.resolution.height() >= 180 && p.resolution.width() <= 8192 &&
                p.resolution.height() <= 8192,
            "Invalid window size");
    auto a = document(p.path("Settings/assets.json"))["files"].toObject();
    for (auto it = a.begin(); it != a.end(); ++it)
        p.assets[it.key()] = it.value().toString();
    p.scene = Scene::load(document(p.path("Scenes/Main.dotScene")));
    p.resolveInstances();
    p.validate();
    return p;
}
Project Project::create(QString folder, QString name, QSize size, QString source) {
    Project p;
    p.root = QDir(folder).absoluteFilePath(safeName(name));
    p.file = p.root + "/" + name + ".dotproj";
    require(QDir().mkpath(folder) && QDir(folder).mkdir(name), "Choose an unused folder: " + p.root);
    if (!source.isEmpty()) {
        for (auto dir : {"Assets", "Scripts", "Scenes", "Settings", "VisualScripts", "Prefabs", "Animations", "UI"})
            if (QDir(source + "/" + dir).exists())
                copyTree(source + "/" + dir, p.root + "/" + dir);
        for (auto file : {"README.md", "TEMPLATE-LICENSE.txt"})
            if (QFileInfo::exists(source + "/" + file))
                require(QFile::copy(source + "/" + file, p.root + "/" + file), "Cannot copy template notes");
    }
    for (QString dir : {"Assets", "Scripts", "Scenes", "Settings", "VisualScripts", "Prefabs", "Animations",
                        "UI", "Builds", "Backups", "Cache"})
        require(QDir().mkpath(p.path(dir)), "Cannot create " + dir);
    if (source.isEmpty()) {
        p.saveScene();
        p.saveIndex();
    }
    store(p.file, {{"format", 1},
                   {"engine", "0.3"},
                   {"name", name},
                   {"width", size.width()},
                   {"height", size.height()}});
    return open(p.file);
}
void Project::saveScene() const {
    store(path("Scenes/Main.dotScene"), scene.json());
}
void Project::saveIndex() const {
    Json files;
    for (auto it = assets.begin(); it != assets.end(); ++it)
        files[it.key()] = it.value();
    store(path("Settings/assets.json"), {{"format", 1}, {"files", files}});
}
QString Project::add(QString src, QString dir) {
    QString rel = dir + "/" + safeName(QFileInfo(src).fileName());
    require(QFile::copy(src, path(rel)), "Cannot import " + rel + " (name already used?)");
    auto key = id();
    assets[key] = rel;
    saveIndex();
    return key;
}
void Project::index() const {
    auto key = id();
    {
        auto db = QSqlDatabase::addDatabase("QSQLITE", key);
        QDir().mkpath(path("Cache"));
        db.setDatabaseName(path("Cache/index.sqlite"));
        require(db.open(), db.lastError().text());
        QSqlQuery q(db);
        require(db.transaction() &&
                    q.exec("CREATE TABLE IF NOT EXISTS assets(id TEXT PRIMARY KEY,path TEXT,bytes "
                           "INTEGER,modified INTEGER)") &&
                    q.exec("DELETE FROM assets"),
                q.lastError().text());
        q.prepare("INSERT INTO assets VALUES(?,?,?,?)");
        for (auto it = assets.begin(); it != assets.end(); ++it) {
            QFileInfo fi(asset(it.key()));
            q.bindValue(0, it.key());
            q.bindValue(1, it.value());
            q.bindValue(2, fi.size());
            q.bindValue(3, fi.lastModified().toMSecsSinceEpoch());
            require(q.exec(), q.lastError().text());
        }
        require(db.commit(), db.lastError().text());
        db.close();
    }
    QSqlDatabase::removeDatabase(key);
}
const QImage& Images::get(const Project& p, QString key) {
    if (!cache.contains(key)) {
        QImage img(p.asset(key));
        require(!img.isNull(), "Cannot decode " + p.assets[key]);
        cache.insert(key, img);
    }
    return cache[key];
}
const QImage& Images::tinted(const Project& p, QString key, QString color) {
    QColor tint(color);
    if (tint == Qt::white || !tint.isValid())
        return get(p, key);
    auto tag = key + ":" + color;
    if (!cache.contains(tag)) {
        auto image = get(p, key).convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < image.height(); ++y) {
            auto row = reinterpret_cast<QRgb*>(image.scanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                auto c = row[x];
                row[x] = qRgba(qRed(c) * tint.red() / 255, qGreen(c) * tint.green() / 255,
                               qBlue(c) * tint.blue() / 255, qAlpha(c));
            }
        }
        cache.insert(tag, image);
    }
    return cache[tag];
}
} // namespace de
