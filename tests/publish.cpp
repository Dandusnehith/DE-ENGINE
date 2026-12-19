#include "publish.h"
#include <QGuiApplication>
using namespace de;
int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    try {
        QTemporaryDir temp;
        require(temp.isValid(), "temp");
        auto host = app.applicationDirPath();
        bool example = app.arguments().contains("--examples");
        auto p =
            Project::create(example ? app.arguments().last() : temp.path(),
                            example && app.arguments().contains("lua") ? "Sunfall Lua" : "Sunfall Relay",
                            {960, 540}, host + "/Resources/Templates/Platformer");
        if (app.arguments().contains("lua")) {
            for (auto& e : p.scene.entities)
                if (!e.flow.isEmpty()) {
                    e.lua = e.flow == "motion" ? "moveLua" : "pickupLua";
                    e.flow.clear();
                }
            p.saveScene();
        }
        auto dest = example ? p.root + "/Builds/Release" : temp.filePath("Independent Release");
        auto exe = publish(p, host, dest, p.name);
        if (!example)
            require(QDir().rename(p.root, p.root + " moved"), "detach source");
        QProcess process;
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("PATH", "C:\\Windows\\System32;C:\\Windows");
        env.remove("QT_PLUGIN_PATH");
        process.setProcessEnvironment(env);
        process.setWorkingDirectory(dest);
        process.start(exe, {"--relay-test"});
        require(process.waitForStarted(5000) && process.waitForFinished(25000), "Game did not finish");
        if (QFile::exists(dest + "/failure.txt"))
            qWarning() << read(dest + "/failure.txt");
        require(process.exitCode() == 0 && process.exitStatus() == QProcess::NormalExit,
                QString("Player exit %1: ").arg(process.exitCode()) + process.readAllStandardError());
        auto report = document(dest + "/replay.json");
        fprintf(stdout, "%s\n", QJsonDocument(report).toJson(QJsonDocument::Compact).constData());
        require(report["score"] == 1 && report["frames"] == 110 && report["contact"].toBool() &&
                    report["messages"].toArray().isEmpty(),
                "Standalone game verification");
    } catch (std::exception& ex) {
        fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
}
