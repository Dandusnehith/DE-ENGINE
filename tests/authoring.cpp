#include "editor.h"
#include "publish.h"
#include <QtTest>
using namespace studio;
namespace {
// Drive the normal dialogs, inspector, graph pins and code editor. An optional
// installed project path must be a disposable QA project, never user work.
void check(bool ok, QString message) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", qPrintable(message));
        std::exit(1);
    }
}
void action(Editor& editor, QString text) {
    for (auto a : editor.findChildren<QAction*>())
        if (a->text() == text) {
            check(a->isEnabled(), "Disabled: " + text);
            a->trigger();
            qApp->processEvents();
            return;
        }
    check(false, "Missing action " + text);
}
void dialog(std::function<void(QDialog*)> edit) {
    QTimer::singleShot(0, [edit] {
        auto d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        check(d, "Expected a modal dialog");
        edit(d);
    });
}
void fill(QString name) {
    dialog([=](QDialog* d) {
        auto prompt = qobject_cast<QInputDialog*>(d);
        check(prompt, "Name prompt");
        prompt->setTextValue(name);
        prompt->accept();
    });
}
void configure(Editor& editor, QString field, QVariant value) {
    auto form = editor.findChild<QDockWidget*>("Inspector")->findChild<QScrollArea*>()->widget();
    if (auto cb = form->findChild<QComboBox*>(field)) {
        check(cb->findText(value.toString()) >= 0, "Combo " + field);
        cb->setCurrentText(value.toString());
    } else if (auto spin = form->findChild<QDoubleSpinBox*>(field))
        spin->setValue(value.toDouble());
    else if (auto line = form->findChild<QLineEdit*>(field)) {
        line->setFocus();
        line->selectAll();
        QTest::keyClicks(line, value.toString());
        QTest::keyClick(line, Qt::Key_Return);
    } else {
        for (auto box : form->findChildren<QCheckBox*>())
            if (box->text() == field) {
                box->setChecked(value.toBool());
                return;
            }
        check(false, "Missing field " + field);
    }
}
void node(FlowView* view, QString op, int x, int y, QString parameter = {}, double a = 0, double b = 0) {
    dialog([=](QDialog* d) {
        auto list = d->findChild<QListWidget*>();
        check(list, "Node browser");
        auto query = d->findChild<QLineEdit*>();
        query->setText(op);
        auto items = list->findItems("/    " + op, Qt::MatchEndsWith);
        check(items.size() == 1, "Node " + op);
        list->setCurrentItem(items.first());
        QTest::keyClick(list, Qt::Key_Return);
    });
    view->add({double(x), double(y)});
    check(view->graph.nodes.last().op == op, "Created " + op);
    if (!parameter.isEmpty() || a || b) {
        dialog([=](QDialog* d) {
            if (!parameter.isEmpty()) {
                auto input = d->findChild<QLineEdit*>(QString(), Qt::FindDirectChildrenOnly);
                check(input, "Node parameter");
                input->setText(parameter);
            }
            auto fields = d->findChildren<QDoubleSpinBox*>();
            if (a) {
                check(fields.size() >= 1, "Input A");
                fields[0]->setValue(a);
            }
            if (b) {
                check(fields.size() >= 2, "Input B");
                fields[1]->setValue(b);
            }
            d->accept();
        });
        QTest::mouseDClick(view, Qt::LeftButton, {}, view->viewportPoint({x + 48., y + 15.}));
    }
}
void connectPins(FlowView* view, int source, int target, int port = 0) {
    auto out = view->viewportPoint(view->graph.nodes[source].pos + QPointF(174, 48));
    auto in = view->viewportPoint(view->graph.nodes[target].pos + QPointF(0, port == 0   ? 48
                                                                             : port == 1 ? 75
                                                                                         : 100));
    QTest::mouseClick(view, Qt::LeftButton, {}, out);
    QTest::mouseClick(view, Qt::LeftButton, {}, in);
    auto& n = view->graph.nodes[target];
    check(port == 0 ? view->graph.nodes[source].next == target : (port == 1 ? n.a : n.b) == source,
          "Wiring " + QString::number(source) + " to " + QString::number(target));
}
void script(Editor& editor, bool lua, bool player) {
    fill(player ? "NewMotion" : "NewPickup");
    action(editor, lua ? "New Lua script…" : "New Visual Flow…");
    auto tab = editor.findChild<QTabWidget*>();
    if (lua) {
        auto code = dynamic_cast<Code*>(tab->currentWidget());
        check(code, "Lua tab");
        code->selectAll();
        code->insertPlainText(player ? R"(function OnUpdate(self, dt)
    local speed = 0
    if Input.is_pressed("RIGHT") then speed = 170 end
    if Input.is_pressed("LEFT") then speed = -170 end
    self.velocity.x = speed
    if self.grounded and Input.is_pressed("SPACE") then self.velocity.y = -365 end
end
)"
                                     : R"(function OnTriggerEnter(self)
    if self.otherTag == "Player" then
        self.score = self.score + 1
        self.burst, self.playSound, self.destroy = true, true, true
    end
end
)");
    } else {
        auto view = dynamic_cast<FlowView*>(tab->currentWidget());
        check(view, "Flow tab");
        if (player) {
            node(view, "Axis", 0, 150, "LEFT,RIGHT");
            node(view, "Multiply", 216, 150, {}, 0, 170);
            node(view, "Set velocity X", 430, 0);
            node(view, "Pressed", 0, 285, "SPACE");
            node(view, "Grounded", 0, 420);
            node(view, "And", 218, 300);
            node(view, "Branch", 648, 0);
            node(view, "Set velocity Y", 864, 0, {}, -365);
            view->fit();
            connectPins(view, 0, 3);
            connectPins(view, 1, 2, 1);
            connectPins(view, 2, 3, 1);
            connectPins(view, 3, 7);
            connectPins(view, 4, 6, 1);
            connectPins(view, 5, 6, 2);
            connectPins(view, 6, 7, 1);
            connectPins(view, 7, 8);
        } else {
            node(view, "TriggerEnter", 0, 144);
            node(view, "Other tag", 0, 288, "Player");
            node(view, "Branch", 216, 144);
            node(view, "Add score", 432, 144, {}, 1);
            node(view, "Burst", 648, 144);
            node(view, "Play sound", 864, 144);
            node(view, "Destroy", 1080, 144);
            view->fit();
            connectPins(view, 1, 3);
            connectPins(view, 2, 3, 1);
            for (int i = 3; i < 7; ++i)
                connectPins(view, i, i + 1);
        }
    }
    tab->setCurrentIndex(0);
}
void run(Project p, bool lua, QString host, QString temp) {
    Editor editor(p);
    editor.show();
    check(QTest::qWaitForWindowExposed(&editor), "Editor startup");
    auto tree = editor.findChild<QTreeWidget*>();
    auto view = dynamic_cast<Canvas*>(editor.findChild<QTabWidget*>()->widget(0));
    auto invoke = [&](QString text) { action(editor, text); };
    for (QString name : {"Courier", "Flux 01", "Flux 02", "Flux 03", "Flux 04", "Flux counter"}) {
        auto items = tree->findItems(name, Qt::MatchExactly);
        check(items.size() == 1, "Template selection " + name);
        tree->setCurrentItem(items.first());
        invoke("Delete");
    }
    invoke("New sprite");
    auto art = temp + "/Imported courier.png";
    check(QFile::copy(p.asset("courier"), art), "Sprite copy");
    dialog([&](QDialog* d) {
        auto file = qobject_cast<QFileDialog*>(d);
        check(file, "Image import");
        file->selectFile(art);
        d->accept();
    });
    invoke("Import…");
    auto set = [&](QString field, QVariant value) { configure(editor, field, value); };
    set("Name", "Test courier");
    set("Tag", "Player");
    set("Sprite", "Imported courier.png");
    set("X", 62);
    set("Y", 257);
    set("Width", 28);
    set("Height", 30);
    set("Body", "Dynamic");
    set("Shape", "Box");
    set("Friction", 0);
    script(editor, lua, true);
    invoke("New sprite");
    set("Name", "Test pickup");
    set("X", 134);
    set("Y", 286);
    set("Width", 20);
    set("Height", 20);
    set("Sprite", "Flux.png");
    set("Columns", 4);
    set("Shape", "Circle");
    set("Sensor", true);
    set("Clip", "Flux.wav");
    set("Burst size", 26);
    script(editor, lua, false);
    invoke("HUD text");
    set("Text", "Score {score}");
    invoke("Play");
    invoke("Pause");
    check(view->game, "Game view");
    int player = view->game->actors.size() - 3;
    auto& world = *view->game;
    auto& e = world.project.scene.entities[player];
    auto steps = [&](int count) {
        while (count--)
            invoke("Step tick");
    };
    steps(45);
    check(world.actors[player].state.grounded, "Ground contact");
    QTest::keyPress(view, Qt::Key_D);
    steps(22);
    QTest::keyRelease(view, Qt::Key_D);
    check(e.x > 120 && world.score == 1 && !world.particles.isEmpty() &&
              world.actors[player + 1].state.dead,
          "Movement and pickup");
    QTest::keyPress(view, Qt::Key_Space);
    steps(1);
    QTest::keyRelease(view, Qt::Key_Space);
    steps(24);
    check(e.y < 220, "Jump");
    check(world.data.format(world.project.scene.entities.last().text, world.score) == "Score 1",
          "Score text");
    invoke("Stop");
    invoke("Save all");
    editor.close();
    auto reopened = Project::open(p.file);
    check(reopened.scene.entities[player].x == 62, "Persisted original position");
    Editor again(reopened);
    again.show();
    check(QTest::qWaitForWindowExposed(&again), "Reopen editor");
    again.close();
    auto folder = p.root + "/Builds/QA Release";
    auto exe = publish(reopened, host, folder, "Authored game");
    QProcess game;
    game.setWorkingDirectory(folder);
    game.start(exe, {"--relay-test"});
    check(game.waitForStarted() && game.waitForFinished(20000) && game.exitCode() == 0,
          "Standalone replay");
    check(document(folder + "/replay.json")["score"] == 1, "Standalone score");
}
} // namespace
int main(int argc, char** argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    QTemporaryDir temp;
    try {
        check(temp.isValid(), "Temp");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path());
        init("Authoring tests");
        bool lua = app.arguments().contains("lua");
        auto host = app.arguments().value(3, home());
        auto p = argc == 4 ? Project::open(app.arguments()[2])
                           : Project::create(temp.path(), "QA Platformer", {960, 540},
                                             resources() + "/Templates/Platformer");
        check(p.name == "QA Platformer" &&
                  QFileInfo(p.root).canonicalFilePath().startsWith(QDir::tempPath(), Qt::CaseInsensitive),
              "QA project only");
        run(p, lua, host, temp.path());
    } catch (std::exception& ex) {
        fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
}
