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
    process.setWorkingDirectory(home());
    bool leaving = false;
    QTimer timeout;
    timeout.setSingleShot(true);
    auto launch = [&](QString dir) {
        if (QProcess::startDetached(dir + "/DOT ENGINE HUB.exe", {"--skip-update"}, dir))
            app.quit();
        else
            status.setText("Unable to launch the Hub. Keep the complete application folder together.");
    };
    auto fallback = [&](QString reason) {
        if (leaving) return;
        leaving = true;
        timeout.stop();
        log("Updater fallback: " + reason);
        offline.setEnabled(false);
        status.setText(reason + "\nOpening the installed Hub. Details are saved in the updater session log.");
        process.kill();
        QTimer::singleShot(1200, &window, [&] { launch(home()); });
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
        fallback("Update check could not start: " + process.errorString());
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
        fallback("Update unavailable or verification failed. " +
                 QString::fromUtf8(process.readAllStandardError()).left(600));
    });
    QObject::connect(&timeout, &QTimer::timeout, &window, [&] {
        fallback("Update timed out. Your installed build is unchanged.");
    });
    auto powershell = qEnvironmentVariable("SystemRoot", "C:/Windows") +
                      "/System32/WindowsPowerShell/v1.0/powershell.exe";
    process.start(powershell, {"-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass",
                  "-File", home() + "/Resources/update.ps1", "-Installed", home()});
    timeout.start(300000);
    window.show();
    int result = app.exec();
    process.kill();
    process.waitForFinished(3000);
    return result;
}