#include "world.h"
#include <QGuiApplication>
using namespace de;
int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    try {
        require(argc >= 2, "template directory argument");
        QString dir = QFileInfo(argv[1]).absoluteFilePath();
        require(QDir(dir).exists(), "Template directory: " + dir);
        QString proj;
        const QDir entries(dir);
        for (const auto& entry : entries.entryInfoList({"*.dotproj"}, QDir::Files)) {
            proj = entry.filePath();
            break;
        }
        require(!proj.isEmpty(), "No .dotproj in " + dir);
        auto project = Project::open(proj);
        require(project.name.size() > 0, "Project name");
        World world(project, false);
        for (int i = 0; i < 5; ++i)
            world.step({});
        require(world.messages.isEmpty(), world.messages.join("; "));
        world.step({"SPACE"});
        for (int i = 0; i < 120; ++i)
            world.step(i < 60 ? QSet<QString>{"RIGHT"} : QSet<QString>{"DOWN"});
        require(world.messages.isEmpty(), world.messages.join("; "));
        Images images;
        QImage frame(project.scene.width, project.scene.height, QImage::Format_ARGB32);
        frame.fill(Qt::transparent);
        QPainter p(&frame);
        int draws = paint(p, project, images, &world);
        p.end();
        require(draws > 0, "No scene draws");
        printf("%s: loaded, simulated 5 ticks, painted %d draws\n", qPrintable(project.name), draws);
    } catch (std::exception& ex) {
        fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
}
