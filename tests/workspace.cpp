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
        auto original = view->project.scene;
        view->project.scene.entities[0].locked = false;
        view->project.scene.entities[1].locked = false;
        view->selected = {0, 1};
        view->selectedChanged();
        auto batch = w.findChild<QScrollArea*>()->widget();
        require(batch->findChild<QLabel*>("BatchSelection"), "Batch inspector");
        auto firstX = view->project.scene.entities[0].x;
        auto secondX = view->project.scene.entities[1].x;
        batch->findChild<QDoubleSpinBox*>("BatchOffsetX")->setValue(20);
        batch->findChild<QPushButton*>("BatchMove")->click();
        require(view->project.scene.entities[0].x == firstX + 20 &&
                view->project.scene.entities[1].x == secondX + 20, "Batch relative move");
        invoke("Undo");
        require(view->project.scene.entities[0].x == firstX &&
                view->project.scene.entities[1].x == secondX, "Batch undo is atomic");
        view->project.scene.entities[1].locked = true;
        view->selectedChanged();
        batch = w.findChild<QScrollArea*>()->widget();
        batch->findChild<QDoubleSpinBox*>("BatchOpacity")->setValue(.4);
        auto lockedOpacity = view->project.scene.entities[1].opacity;
        batch->findChild<QPushButton*>("BatchAppearance")->click();
        require(view->project.scene.entities[0].opacity == .4 &&
                view->project.scene.entities[1].opacity == lockedOpacity, "Batch respects locks");
        invoke("Undo");
        view->project.scene = original;
        view->selected = {0};
        view->changed();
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
        auto browser = w.findChild<QDockWidget*>("Project files");
        auto search = browser->findChild<QLineEdit*>();
        auto type = browser->findChild<QComboBox*>("AssetTypeFilter");
        require(search && type && type->count() == 7 && !type->accessibleName().isEmpty(),
                "Accessible asset type filter");
        // Use synthetic non-image entries to cover every category without loading media.
        view->project.assets["filter-audio"] = "Assets/Filter.WAV";
        view->project.assets["filter-prefab"] = "Prefabs/Filter.dotPrefab";
        view->project.assets["filter-other"] = "Assets/Filter.json";
        invoke("Reload images");
        auto visibleAssets = [&] {
            QStringList names;
            for (int i = 0; i < files->count(); ++i)
                if (!files->item(i)->isHidden())
                    names << files->item(i)->text();
            return names;
        };
        auto allAssets = visibleAssets();
        auto courier = files->findItems("Courier.png", Qt::MatchExactly).value(0);
        require(courier, "Image for filter selection");
        files->setCurrentItem(courier);
        auto brush = w.findChild<QToolBar*>("Tile brush")->findChild<QComboBox*>();
        require(brush && brush->findData("courier") >= 0, "Image brush");
        brush->setCurrentIndex(brush->findData("courier"));
        auto iconKey = courier->icon().cacheKey();
        type->setCurrentText("Images");
        search->setText("cOuRiEr");
        require(visibleAssets() == QStringList{"Courier.png"}, "Image and text intersection");
        require(files->currentItem() == courier && courier->isSelected(), "Visible selection retained");
        require(courier->icon().cacheKey() == iconKey, "Search reuses thumbnail");
        search->setText("no matching asset");
        require(visibleAssets().isEmpty(), "No matching assets");
        search->clear();
        require(files->currentItem() == courier && courier->isSelected() && !courier->isHidden(),
                "Selection restored after text reset");
        search->setText("RUNNER");
        type->setCurrentText("Scripts");
        require(visibleAssets() == QStringList{"Runner.lua"}, "Script and text intersection");
        type->setCurrentText("Visual Flow");
        require(visibleAssets() == QStringList{"Runner.dotGraph"}, "Flow and text intersection");
        type->setCurrentText("All");
        require(visibleAssets() == QStringList{"Runner.dotGraph", "Runner.lua"},
                "All resets type but retains text search");
        search->setText("filter");
        for (auto category : {"Audio", "Prefabs", "Other"}) {
            type->setCurrentText(category);
            auto expected = QString(category) == "Audio" ? "Filter.WAV"
                            : QString(category) == "Prefabs" ? "Filter.dotPrefab" : "Filter.json";
            require(visibleAssets() == QStringList{expected}, "Asset category " + QString(category));
        }
        type->setCurrentText("All");
        search->clear();
        require(visibleAssets() == allAssets, "Both asset filters reset");
        require(files->currentItem() == courier && courier->isSelected(), "Type reset retains selection");
        require(view->brush == "courier" && brush->currentData().toString() == "courier",
                "Filtering preserves brush");
        for (auto key : {"filter-audio", "filter-prefab", "filter-other"})
            view->project.assets.remove(key);
        invoke("Reload images");
        require(files->currentItem() && files->currentItem()->data(Qt::UserRole).toString() == "courier",
                "Asset refresh retains selection by key");
        require(view->brush == "courier", "Asset refresh retains brush");

        auto hierarchy = w.findChild<QDockWidget*>("Hierarchy");
        auto hierarchySearch = hierarchy->findChild<QLineEdit*>();
        auto tree = hierarchy->findChild<QTreeWidget*>();
        require(hierarchySearch && tree && !hierarchySearch->accessibleDescription().isEmpty(),
                "Hierarchy search hint");
        auto oldTag = view->project.scene.entities[0].tag;
        view->project.scene.entities[0].tag = "FilterTagOnly";
        view->changed();
        hierarchySearch->setText("fIlTeRtAgOnLy");
        require(!tree->topLevelItem(0)->isHidden(), "Hierarchy input searches tag case-insensitively");
        view->changed();
        require(!tree->topLevelItem(0)->isHidden(), "Hierarchy refresh searches tag");
        hierarchySearch->setText(view->project.scene.entities[0].name.toUpper());
        require(!tree->topLevelItem(0)->isHidden(), "Hierarchy input searches name");
        view->changed();
        require(!tree->topLevelItem(0)->isHidden(), "Hierarchy refresh searches name");
        hierarchySearch->setText("no matching entity");
        view->changed();
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            require(tree->topLevelItem(i)->isHidden(), "Hierarchy unmatched refresh");
        view->project.scene.entities[0].tag = oldTag;
        hierarchySearch->clear();
        view->changed();
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            require(!tree->topLevelItem(i)->isHidden(), "Hierarchy filter reset");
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
        for (auto a : w.findChildren<QAction*>())
            if (a->text() == "Restart")
                require(a->isChecked(), "Playback button indicates running state");
        invoke("Pause");
        bool palettePassed = false;
        QTimer::singleShot(0, &w, [&] {
            auto dialog = w.findChild<QDialog*>("CommandPalette");
            if (!dialog)
                return;
            auto query = dialog->findChild<QLineEdit*>("CommandSearch");
            auto results = dialog->findChild<QListWidget*>("CommandResults");
            if (!query || !results) {
                dialog->reject();
                return;
            }
            query->setText("no-such-command-xyz");
            bool empty = results->count() == 0;
            QTest::keyClick(query, Qt::Key_Return);
            bool stayedOpen = dialog->isVisible();
            query->setText("resume F6");
            palettePassed = empty && stayedOpen && results->count() == 1 &&
                            results->item(0)->data(Qt::UserRole).toString() == "Pause";
            if (palettePassed)
                QTest::keyClick(query, Qt::Key_Return);
            else
                dialog->reject();
        });
        invoke("Commands…");
        require(palettePassed, "Palette empty state, multi-word shortcut search and stable command ID");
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
        for (auto a : w.findChildren<QAction*>()) {
            if (a->text() == "Play")
                require(!a->isChecked(), "Playback indicator resets after stop");
            if (a->text() == "Step tick")
                require(!a->isEnabled(), "Step disabled outside playback");
        }
        auto consoleDock = w.findChild<QDockWidget*>("Console");
        consoleDock->show();
        consoleDock->raise();
        auto consoleText = consoleDock->findChild<QPlainTextEdit*>();
        auto consoleSearch = w.findChild<QLineEdit*>("ConsoleSearch");
        require(consoleText && consoleSearch, "Console search controls");
        consoleText->setPlainText("first message\nneedle message\nlast message");
        consoleText->moveCursor(QTextCursor::End);
        consoleSearch->setText("needle");
        QTest::keyClick(consoleSearch, Qt::Key_Return);
        require(consoleText->textCursor().selectedText() == "needle", "Console search wraps");
        auto clearConsole = w.findChild<QPushButton*>("ClearConsole");
        require(clearConsole, "Console clear control");
        clearConsole->click();
        require(consoleText->toPlainText().isEmpty(), "Console clear");
        invoke("Save all");
        w.close();
    } catch (std::exception& ex) {
        fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
}
