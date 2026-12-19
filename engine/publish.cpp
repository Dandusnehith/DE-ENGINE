#include "publish.h"
#include "world.h"
namespace de {
QString publish(const Project& p, QString host, QString destination, QString executable) {
    safeName(executable);
    p.validate();
    QTemporaryDir validationSaves;
    require(validationSaves.isValid(), "Cannot create validation sandbox");
    World validation(p, false);
    validation.data.directory = validationSaves.path();
    validation.step({});
    Images cache;
    for (auto& e : p.scene.entities)
        if (!e.sprite.isEmpty())
            cache.get(p, e.sprite);
    QDir out(destination);
    auto parent = QFileInfo(destination).dir();
    require(!out.exists() && QDir().mkpath(parent.path()), "Select an unused build directory.");
    QTemporaryDir staging(parent.absoluteFilePath(".de-publish-XXXXXX"));
    require(staging.isValid(), "Cannot stage build");
    auto root = staging.path();
    QJsonArray files;
    auto copy = [&](QString src, QString rel) {
        auto dest = root + "/" + rel;
        require(QDir().mkpath(QFileInfo(dest).path()) && QFile::copy(src, dest), "Cannot package " + src);
        files.append(Json{{"file", rel}, {"bytes", QFileInfo(dest).size()}});
    };
    copy(host + "/Player/Player.exe", executable + ".exe");
    for (QString dll :
         {"Qt6Core.dll", "Qt6Gui.dll", "Qt6Sql.dll", "SDL3.dll", "libgcc_s_seh-1.dll", "libstdc++-6.dll",
          "libwinpthread-1.dll", "platforms/qwindows.dll", "imageformats/qjpeg.dll"})
        copy(host + "/" + dll, dll);
    copy(p.file, "Data/Game.dotproj");
    copy(p.path("Settings/assets.json"), "Data/Settings/assets.json");
    copy(p.path("Scenes/Main.dotScene"), "Data/Scenes/Main.dotScene");
    for (auto it = p.assets.begin(); it != p.assets.end(); ++it)
        copy(p.asset(it.key()), "Data/" + it.value());
    if (QDir(host + "/Licenses").exists())
        copyTree(host + "/Licenses", root + "/Licenses");
    Project::open(root + "/Data/Game.dotproj");
    write(root + "/qt.conf", "[Paths]\nPlugins=.\n");
    store(root + "/Build report.json", {{"format", 1},
                                        {"title", p.name},
                                        {"target", "Windows x64 Release"},
                                        {"executable", executable + ".exe"},
                                        {"created", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
                                        {"files", files}});
    require(parent.rename(root, destination), "Cannot finalize " + destination);
    staging.setAutoRemove(false);
    return destination + "/" + executable + ".exe";
}
} // namespace de
