#include "editor.h"
#include "pixel.h"
#include <QtTest>
using namespace studio;
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QTemporaryDir temp;
    try {
        require(temp.isValid(), "Temp directory");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path());
        init("Workspace tests");
        QImage base(8, 8, QImage::Format_ARGB32);
        base.fill(Qt::blue);
        PixelCanvas pixel(base);
        pixel.changed = [] {};
        pixel.tool = 2;
        pixel.color = Qt::red;
        QTest::mouseClick(&pixel, Qt::LeftButton, {}, QPoint(2, 2));
        require(pixel.compose().pixelColor(7, 7) == Qt::red, "Flood fill");
        pixel.history(false);
        pixel.addLayer();
        pixel.tool = 0;
        QTest::mouseClick(&pixel, Qt::LeftButton, {}, QPoint(2, 2));
        require(pixel.compose().pixelColor(0, 0) == Qt::red, "Pencil");
        pixel.toggle(1);
        require(pixel.compose().pixelColor(0, 0) == Qt::blue, "Layer visibility and undo");
        auto p =
            Project::create(temp.path(), "Workshop", {960, 540}, resources() + "/Templates/Platformer");
        Editor w(p);
        w.resize(1390, 830);
        w.show();
        require(QTest::qWaitForWindowExposed(&w), "Window");
        auto canvas = w.findChild<QTabWidget*>()->widget(0);
        auto view = dynamic_cast<Canvas*>(canvas);
        require(view, "Canvas");
        auto invoke = [&](QString name) {
            for (auto a : w.findChildren<QAction*>())
                if (a->text() == name) {
                    require(a->isEnabled(), name + " disabled");
                    a->trigger();
                    app.processEvents();
                    return;
                }
            require(false, "Missing action: " + name);
        };
        require(w.dockWidgetArea(w.findChild<QDockWidget*>("Project files")) == Qt::BottomDockWidgetArea,
                "Project browser starts below scene");
        auto workspacePicker = w.findChild<QComboBox*>("WorkspacePicker");
        require(workspacePicker && workspacePicker->count() == 8, "Workspace selector");
        invoke("Tilemap");
        require(workspacePicker->currentText() == "Tilemap", "Workspace menu synchronizes selector");
        require(w.findChild<QToolBar*>("Tile brush")->isVisible(), "Tilemap brush visible");
        invoke("General");
        require(!w.findChild<QToolBar*>("Tile brush")->isVisible(), "Brush hidden outside Tilemap");
        for (auto a : w.findChildren<QAction*>()) {
            if (a->text() == "Grid")
                require(a->isChecked() == view->grid, "Grid action matches canvas");
            if (a->text() == "Snap")
                require(a->isChecked() == view->snap, "Snap action matches canvas");
        }
        // Capture real workspace views without disclosing machine-specific paths in Console.
        for (auto title : {"Console", "Runtime", "Animation"})
            w.findChild<QDockWidget*>(title)->hide();
        auto shot = [&](QString name) {
            app.processEvents();
            require(w.grab().save(home() + "/../" + name + ".png"), "Screenshot");
        };
        shot("scene");
        invoke("New sprite");
        auto editor = w.findChild<QScrollArea*>()->widget();
        auto setName = [&](QString text) {
            auto field = editor->findChild<QLineEdit*>("Name");
            require(field, "Name field");
            field->setFocus();
            field->selectAll();
            QTest::keyClicks(field, text);
            QTest::keyClick(field, Qt::Key_Return);
        };
        setName("Visitor");
        auto choose = [&](QString field, QString value) {
            auto cb = editor->findChild<QComboBox*>(field);
            require(cb && cb->findText(value) >= 0, field);
            cb->setCurrentText(value);
        };
        choose("Body", "Dynamic");
        choose("Shape", "Box");
        choose("Sprite", "Courier.png");
        invoke("Undo");
        require(view->project.scene.entities.last().sprite.isEmpty(), "Inspector undo");
        invoke("Redo");
        require(view->project.scene.entities.last().sprite == "courier", "Inspector redo");
        invoke("Save all");
        auto loaded = Project::open(p.file);
        auto& e = loaded.scene.entities.last();
        require(e.name == "Visitor" && e.body == "Dynamic" && e.shape == "Box" && e.sprite == "courier",
                "Inspector round trip");
        invoke("Duplicate");
        require(view->project.scene.entities.size() == p.scene.entities.size() + 2, "Duplicate");
        invoke("Undo");
        invoke("Delete");
        invoke("Save all");
        require(Project::open(p.file).scene.entities.size() == p.scene.entities.size(), "Delete + undo");
        invoke("Tile brush");
        QTest::mouseClick(view, Qt::LeftButton, {}, view->rect().center());
        invoke("Tile brush");
        require(view->project.scene.entities.last().tag == "Tile", "Paint tile");
        invoke("Undo");
        auto files = w.findChild<QDockWidget*>("Project files")->findChild<QListWidget*>();
        auto asset = [&](QString name) {
            auto matches = files->findItems(name, Qt::MatchExactly);
            require(matches.size() == 1, "Asset " + name);
            files->setCurrentItem(matches.first());
            QTest::keyClick(files, Qt::Key_Return);
            app.processEvents();
        };
        asset("Runner.dotGraph");
        shot("flow");
        auto tab = w.findChild<QTabWidget*>();
        auto flow = dynamic_cast<FlowView*>(tab->currentWidget());
        require(flow, "Flow view");
        asset("Runner.lua");
        shot("code");
        require(dynamic_cast<Code*>(tab->currentWidget()), "Code view");
        invoke("Play");
        require(view->game, "Play");
        invoke("Pause");
        int tick = view->game->ticks;
        invoke("Step tick");
        require(view->game->ticks == tick + 1, "Pause and step");
        invoke("Resume");
        QTest::keyPress(view, Qt::Key_D);
        QTest::qWait(670);
        QTest::keyRelease(view, Qt::Key_D);
        require(view->game && view->game->project.scene.entities[0].x > 85, "Gameplay input");
        shot("game");
        invoke("Stop");
        require(!view->game && view->project.scene.entities[0].x == 62, "Stop isolation");
        invoke("Save all");
        w.close();
    } catch (std::exception& ex) {
        fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
}
