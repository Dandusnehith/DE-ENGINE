#include "studio.h"
using namespace studio;
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    init("DOT ENGINE UPDATER");
    QDialog window;
    window.setWindowTitle("DE ENGINE — Update check");
    window.resize(560, 200);
    QVBoxLayout layout(&window);
    QLabel status("Checking the published GitHub release…\nYour existing installation will not be removed.");
    status.setWordWrap(true);
    layout.addWidget(&status);
    QPushButton offline("Open installed Hub without updating");
    layout.addWidget(&offline);
    QProcess process;
    bool leaving = false;
    QTimer timeout;
    timeout.setSingleShot(true);
    auto launch = [&](QString dir) {
        if (QProcess::startDetached(dir + "/DOT ENGINE HUB.exe", {"--skip-update"}, dir))
            app.quit();
        else
            status.setText("Unable to launch the Hub. Keep the complete application folder together.");
    };
    QObject::connect(&offline, &QPushButton::clicked, &window, [&] {
        leaving = true;
        timeout.stop();
        process.kill();
        process.waitForFinished(3000);
        launch(home());
    });
    QObject::connect(&process, &QProcess::errorOccurred, &window, [&] {
        if (leaving) return;
        status.setText("Update check could not start. You can open the installed Hub below.");
    });
    QObject::connect(&process, &QProcess::finished, &window, [&](int code, QProcess::ExitStatus exit) {
        timeout.stop();
        if (leaving) return;
        if (exit == QProcess::NormalExit && code == 0) {
            auto path = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
            if (QFileInfo::exists(path + "/DOT ENGINE HUB.exe")) {
                launch(path);
                return;
            }
        }
        status.setText("Update unavailable or verification failed. Your installed build is unchanged.\n" +
                       QString::fromUtf8(process.readAllStandardError()).left(600));
    });
    QObject::connect(&timeout, &QTimer::timeout, &window, [&] {
        process.kill();
        status.setText("Update timed out. Open the installed Hub below.");
    });
    process.start("powershell.exe", {"-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass",
                  "-File", home() + "/Resources/update.ps1", "-Installed", home()});
    timeout.start(300000);
    window.show();
    int result = app.exec();
    process.kill();
    process.waitForFinished(3000);
    return result;
}