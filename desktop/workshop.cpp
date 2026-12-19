#include "editor.h"
#include <QMimeData>
namespace studio {
void Editor::report(QString title, QString text) {
    workshopReport->setPlainText(title + "\n\n" + text);
    docks["Project report"]->show();
    docks["Project report"]->raise();
}
void Editor::setupWorkshop() {
    workshopReport->setReadOnly(true);
    workshopReport->setFont(QFont("Consolas", 10));
    panel("Project report", workshopReport, Qt::BottomDockWidgetArea);
    watch->setReadOnly(true);
    watch->setFont(QFont("Consolas", 10));
    panel("Game values", watch, Qt::BottomDockWidgetArea);
    tabifyDockWidget(docks["Console"], docks["Project report"]);
    tabifyDockWidget(docks["Runtime"], docks["Game values"]);
    docks["Project report"]->hide();
    docks["Game values"]->hide();
    auto menu = menuBar()->addMenu("Workshop");
    auto add = [&](QString name, QString shortcut = {}, bool toggle = false) {
        auto a = menu->addAction(name);
        a->setObjectName(name);
        a->setCheckable(toggle);
        a->setShortcut(QKeySequence(shortcut));
        commands[name] = a;
        connect(a, &QAction::triggered, this, [this, name] { attempt([&] { workshop(name); }); });
        return a;
    };
    for (auto name : {"Copy objects", "Paste objects", "Align left", "Align right", "Align top",
                     "Align bottom", "Align centres X", "Align centres Y", "Distribute X", "Distribute Y",
                     "Numbered rename", "Lock selection", "Unlock all", "Select same tag",
                     "Select same sprite", "Invert selection", "Bring to front", "Send to back",
                     "Mirror selection", "Quarter turn", "Snap to grid", "Apply appearance",
                     "Duplicate grid", "Reset appearance", "Select by component"})
        add(name);
    menu->addSeparator();
    add("Frame selection", "Ctrl+Shift+F");
    add("Safe areas", {}, true);
    add("Scene rulers", {}, true);
    add("Focus viewport", "Ctrl+Shift+Space", true);
    add("Capture PNG", "Ctrl+Shift+E");
    menu->addSeparator();
    add("Validate project");
    add("Asset usage");
    add("Project statistics");
    add("Asset grid", {}, true);
    add("Save scene snapshot");
    add("Restore scene snapshot");
    menu->addSeparator();
    add("Slow motion", {}, true);
    add("Game values", {}, true);
    add("Mute preview", {}, true);
    add("Record input", {}, true);
    // Discoverable, compact actions rather than another full row of toolbar buttons.
    auto more = new QToolButton;
    more->setText("Workshop");
    more->setMenu(menu);
    more->setPopupMode(QToolButton::InstantPopup);
    tools->addSeparator();
    tools->addWidget(more);
    tree->addAction(commands["Frame selection"]);
    tree->addAction(commands["Copy objects"]);
    tree->addAction(commands["Paste objects"]);
}
void Editor::workshop(QString action) {
    auto& es = project.scene.entities;
    auto selected = canvas->selected;
    auto active = current();
    auto flag = [&] { return commands[action]->isChecked(); };
    auto choose = [&](QString question, QStringList choices) {
        bool ok = false;
        auto result = QInputDialog::getItem(this, action, question, choices, 0, false, &ok);
        return ok ? result : QString();
    };
    if (action == "Safe areas" || action == "Scene rulers") {
        (action == "Safe areas" ? canvas->guides : canvas->rulers) = flag();
        canvas->update();
        return;
    }
    if (action == "Record input") {
        recording = flag();
        statusBar()->showMessage(recording ? "Recording input..." : "Input recording off", 6000);
        return;
    }
    if (action == "Frame selection") { canvas->frameSelection(); return; }
    if (action == "Slow motion") { slow = flag(); return; }
    if (action == "Mute preview") {
        previewMuted = flag();
        if (world) {
            world->previewMute = previewMuted;
            world->pause(paused || previewMuted);
        }
        return;
    }
    if (action == "Game values") {
        docks["Game values"]->setVisible(flag());
        docks["Game values"]->raise();
        return;
    }
    if (action == "Focus viewport") {
        if (flag()) {
            focusLayout = saveState();
            for (auto dock : docks) dock->hide();
        } else if (!focusLayout.isEmpty()) restoreState(focusLayout);
        return;
    }
    if (action == "Asset grid") {
        files->setViewMode(flag() ? QListView::IconMode : QListView::ListMode);
        files->setIconSize(flag() ? QSize(64, 64) : QSize(20, 20));
        files->setGridSize(flag() ? QSize(110, 95) : QSize());
        files->setWordWrap(flag());
        return;
    }
    if (action == "Capture PNG") {
        auto dir = project.path("Builds/Captures");
        require(QDir().mkpath(dir), "Cannot create capture directory");
        auto file = dir + "/" + QDateTime::currentDateTimeUtc().toString("yyyyMMdd-hhmmss-zzz") + ".png";
        require(canvas->capture().save(file), "Cannot save screenshot");
        statusBar()->showMessage("Saved " + file, 8000);
        return;
    }
    if (action == "Project statistics" || action == "Asset usage" || action == "Validate project") {
        QStringList lines;
        qint64 bytes = 0;
        int scripts = 0, images = 0, failures = 0;
        for (auto it = project.assets.begin(); it != project.assets.end(); ++it) {
            auto file = project.asset(it.key());
            bytes += QFileInfo(file).size();
            bool lua = file.endsWith(".lua", Qt::CaseInsensitive);
            bool picture = QStringList{"png","jpg","bmp","jpeg"}.contains(QFileInfo(file).suffix().toLower());
            scripts += lua;
            images += picture;
            if (action == "Asset usage") {
                QStringList users;
                for (auto& e : std::as_const(es))
                    if (QStringList{e.sprite, e.audio, e.flow, e.lua, e.prefab}.contains(it.key()))
                        users << e.name;
                lines << it.value() + "  |  " + (users.isEmpty() ? "No direct scene reference (may be used in scripts)" : users.join(", "));
            } else if (action == "Validate project") {
                try {
                    require(QFileInfo::exists(file), "Missing file");
                    if (lua) { Script check(file); }
                    if (file.endsWith(".dotGraph", Qt::CaseInsensitive)) Graph::load(document(file)).validate();
                    if (picture) require(!QImage(file).isNull(), "Cannot decode image");
                } catch (std::exception& e) { ++failures; lines << it.value() + ": " + e.what(); }
            }
        }
        if (action == "Validate project") {
            try { project.validate(); Scene::load(project.scene.json()); }
            catch (std::exception& e) { ++failures; lines << e.what(); }
            lines.prepend(QString("%1 issues · %2 resources checked on disk").arg(failures).arg(project.assets.size()));
        }
        if (action == "Project statistics")
            lines << QString("%1 entities\n%2 resources\n%3 Lua scripts\n%4 images\n%5 bytes\nCanvas %6 × %7")
                         .arg(es.size()).arg(project.assets.size()).arg(scripts).arg(images).arg(bytes)
                         .arg(project.scene.width).arg(project.scene.height);
        report(action, lines.join('\n'));
        return;
    }
    if (world) { statusBar()->showMessage("Stop Play before editing the scene.", 4000); return; }
    if (action == "Save scene snapshot") {
        require(QDir().mkpath(project.path("Backups")), "Cannot create Backups");
        bool ok;
        auto title = QInputDialog::getText(this, action, "Snapshot name", QLineEdit::Normal, "Checkpoint", &ok);
        if (!ok) return;
        title = safeName(title.trimmed());
        auto name = "scene-" + QDateTime::currentDateTimeUtc().toString("yyyyMMdd-hhmmss-zzz") + "-" + title + ".dotScene";
        store(project.path("Backups/" + name), project.scene.json());
        statusBar()->showMessage("Snapshot: Backups/" + name, 5000);
        return;
    }
    if (action == "Restore scene snapshot") {
        auto names = QDir(project.path("Backups")).entryList({"scene-*.dotScene"}, QDir::Files, QDir::Name | QDir::Reversed);
        require(!names.isEmpty(), "Create a scene snapshot first.");
        auto name = choose("Restore scene (scripts and assets remain as they are)", names);
        if (name.isEmpty()) return;
        auto scene = Scene::load(document(project.path("Backups/" + name)));
        checkpoint();
        project.scene = scene;
        canvas->selected.clear();
        refresh();
        return;
    }
    if (action == "Copy objects") {
        QJsonArray objects;
        for (int i : selected) objects.append(es.at(i).json());
        auto mime = new QMimeData;
        mime->setData("application/x-dot-entities", QJsonDocument(Json{{"format", 1}, {"objects", objects}}).toJson());
        qApp->clipboard()->setMimeData(mime);
        return;
    }
    if (action == "Paste objects") {
        auto data = qApp->clipboard()->mimeData()->data("application/x-dot-entities");
        auto array = QJsonDocument::fromJson(data).object()["objects"].toArray();
        require(!array.isEmpty() && array.size() <= 1000, "Copy up to 1000 scene objects first.");
        QList<Entity> entries;
        for (auto entry : array) {
            auto e = Entity::load(entry.toObject());
            for (auto key : {e.sprite, e.audio, e.flow, e.lua, e.prefab})
                require(key.isEmpty() || project.assets.contains(key), "Import referenced assets before pasting.");
            e.uid = id(); e.x += canvas->step; e.y += canvas->step;
            entries << e;
        }
        checkpoint();
        canvas->selected.clear();
        for (auto e : entries) { canvas->selected << int(es.size()); es << e; }
        refresh();
        return;
    }
    if (action.startsWith("Select ") || action == "Invert selection") {
        QString type;
        if (action == "Select by component")
            type = choose("Component", {"Sprite", "Lua", "Visual Flow", "Collider", "Audio", "UI", "Camera"});
        if (action == "Select by component" && type.isEmpty()) return;
        canvas->selected.clear();
        for (int i = 0; i < es.size(); ++i) {
            const auto& e = es.at(i);
            bool match = action == "Invert selection" ? !selected.contains(i) :
                action == "Select same tag" ? active >= 0 && e.tag == es.at(active).tag :
                action == "Select same sprite" ? active >= 0 && e.sprite == es.at(active).sprite :
                type == "Sprite" ? !e.sprite.isEmpty() : type == "Lua" ? !e.lua.isEmpty() :
                type == "Visual Flow" ? !e.flow.isEmpty() : type == "Collider" ? e.shape != "None" :
                type == "Audio" ? !e.audio.isEmpty() : type == "UI" ? e.screen : e.camera;
            if (match) canvas->selected << i;
        }
        selection();
        return;
    }
    if (action == "Unlock all") {
        checkpoint();
        for (auto& e : es) e.locked = false;
        refresh(); return;
    }
    if (selected.isEmpty()) return;
    QRectF bounds;
    for (int i : selected) bounds = bounds.united(es.at(i).bounds());
    auto original = es.at(active);
    QString prefix;
    int grid = 0;
    if (action == "Numbered rename") {
        bool ok;
        prefix = QInputDialog::getText(this, action, "Prefix", QLineEdit::Normal, "Object", &ok);
        if (!ok || prefix.isEmpty()) return;
    }
    if (action == "Duplicate grid") {
        bool ok;
        grid = QInputDialog::getInt(this, action, "Rows and columns (original is the first cell)", 2, 2, 10, 1, &ok);
        if (!ok) return;
    }
    checkpoint();
    if (grid) {
        canvas->selected.clear();
        for (int y = 0; y < grid; ++y) for (int x = 0; x < grid; ++x) {
            if (!x && !y) continue;
            for (int i : selected) {
                auto e = es.at(i);
                e.uid = id(); e.x += x*(bounds.width()+canvas->step); e.y += y*(bounds.height()+canvas->step);
                canvas->selected << int(es.size()); es << e;
            }
        }
    } else if (action.startsWith("Distribute")) {
        bool horizontal = action.endsWith('X');
        std::sort(selected.begin(), selected.end(), [&](int a, int b) {
            return horizontal ? es.at(a).x < es.at(b).x : es.at(a).y < es.at(b).y;
        });
        double start = horizontal ? es.at(selected.first()).x : es.at(selected.first()).y;
        double end = horizontal ? es.at(selected.last()).x : es.at(selected.last()).y;
        for (int n = 0; n < selected.size(); ++n)
            (horizontal ? es[selected[n]].x : es[selected[n]].y) = start+(end-start)*n/qMax(1, int(selected.size()-1));
    } else {
        int top = 0, bottom = 0, n = 0;
        for (auto& e : std::as_const(es)) { top = qMax(top, e.layer); bottom = qMin(bottom, e.layer); }
        for (int i : selected) {
            auto& e = es[i];
            if (action == "Align left") e.x = bounds.left()+e.w/2;
            if (action == "Align right") e.x = bounds.right()-e.w/2;
            if (action == "Align top") e.y = bounds.top()+e.h/2;
            if (action == "Align bottom") e.y = bounds.bottom()-e.h/2;
            if (action == "Align centres X") e.x = bounds.center().x();
            if (action == "Align centres Y") e.y = bounds.center().y();
            if (action == "Numbered rename") e.name = prefix+" "+QString::number(++n).rightJustified(2, '0');
            if (action == "Lock selection") e.locked = true;
            if (action == "Bring to front") e.layer = top+1;
            if (action == "Send to back") e.layer = bottom-1;
            if (action == "Mirror selection") e.flip = !e.flip;
            if (action == "Quarter turn") e.angle = std::fmod(e.angle+90, 360);
            if (action == "Snap to grid") {
                e.x = std::round(e.x/canvas->step)*canvas->step;
                e.y = std::round(e.y/canvas->step)*canvas->step;
            }
            if (action == "Reset appearance") { e.angle = 0; e.opacity = 1; e.flip = false; }
            if (action == "Apply appearance") {
                e.sprite = original.sprite; e.color = original.color; e.opacity = original.opacity;
                e.frames = original.frames; e.fps = original.fps; e.flip = original.flip;
            }
        }
    }
    refresh();
}
} // namespace studio
