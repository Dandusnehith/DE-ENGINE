#include "editor.h"
using namespace studio;
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    init("DOT ENGINE EDITOR");
    auto file = app.arguments().value(1);
    if (file.isEmpty())
        file = QFileDialog::getOpenFileName(nullptr, "Open project", {}, "DOT Project (*.dotproj)");
    if (file.isEmpty())
        return 0;
    try {
        Editor editor(Project::open(file));
        editor.show();
        return app.exec();
    } catch (std::exception& ex) {
        problem(ex.what());
        return 1;
    }
}
