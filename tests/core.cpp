#include "project.h"
using namespace de;
int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    try {
        QTemporaryDir temp;
        require(temp.isValid(), "Temp");
        auto p = Project::create(temp.path(), "Flow test", {1280, 720});
        Entity e;
        e.name = "Pilot";
        e.x = 14.5;
        e.sensor = true;
        e.body = "Dynamic";
        auto f = temp.filePath("blue.png");
        QImage image(8, 8, QImage::Format_RGB32);
        image.fill(Qt::blue);
        require(image.save(f), "png");
        e.sprite = p.add(f);
        p.scene.entities.append(e);
        p.saveScene();
        p.index();
        auto target = p.path("Assets/renamed.png");
        require(QFile::rename(p.asset(e.sprite), target), "rename");
        p.assets[e.sprite] = "Assets/renamed.png";
        p.saveIndex();
        auto loaded = Project::open(p.file);
        require(loaded.scene.json() == p.scene.json(), "Scene round trip");
        Images cache;
        require(cache.get(loaded, e.sprite).pixelColor(1, 1) == Qt::blue, "renamed asset");
        for (QString unsafe : {"../outside", "Assets/../file", "C:/engine", "Assets\\..\\secret",
                               "Assets/aux", "Assets/file:stream"}) {
            try {
                p.path(unsafe);
            } catch (...) {
                continue;
            }
            require(false, "Allowed " + unsafe);
        }
        try {
            Project::create(temp.path(), p.name, p.resolution);
            return 2;
        } catch (...) {
        }
        require(Project::open(p.file).scene.entities.size() == 1, "Creation replaced an existing project");
        auto base = p.savePrefab(e, "Airship");
        auto child = p.instantiate(base);
        child.color = "#ffd080";
        auto variant = p.savePrefab(child, "Golden");
        p.scene.entities = {p.instantiate(base), p.instantiate(variant)};
        p.scene.entities[1].x = 70;
        p.saveScene();
        p.scene.entities[0].w = 48;
        p.scene.entities[0].color = "#0000ff";
        p.applyInstance(0);
        auto refreshed = Project::open(p.file);
        auto instance = refreshed.scene.entities[1];
        require(instance.color == "#ffd080" && instance.x == 70 && instance.w == 48,
                "Prefab inheritance and instance overrides");
        auto cycle = document(p.asset(base));
        cycle["base"] = variant;
        store(p.asset(base), cycle);
        try {
            Project::open(p.file);
            return 3;
        } catch (...) {
        }
        return 0;
    } catch (std::exception& ex) {
        qCritical() << ex.what();
        return 1;
    }
}
