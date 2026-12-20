#include "editor.h"
#include "pixel.h"
namespace studio {
void Editor::refresh() {
    QSignalBlocker guard(tree);
    tree->clear();
    for (auto& e : project.scene.entities) {
        auto it = new QTreeWidgetItem(tree, {e.name});
        it->setToolTip(0, e.tag + "   /   " + e.uid);
        it->setIcon(0, glyph(e.locked              ? 0xe72e
                             : e.screen            ? 0xe8d2
                             : e.sensor            ? 0xe735
                             : e.body == "Dynamic" ? 0xe7c2
                                                   : 0xe91b,
                             e.sensor              ? "#ffba6b"
                             : e.screen            ? "#bea3ff"
                             : e.body == "Dynamic" ? "#6ee2c0"
                                                   : "#9ab1c4"));
        it->setCheckState(1, e.visible ? Qt::Checked : Qt::Unchecked);
        it->setData(0, Qt::UserRole, e.tag);
    }
    filterHierarchy();
    selection();
    stats->setText(QString("  Main   /   %1 × %2     •     %3 entities")
                       .arg(project.scene.width)
                       .arg(project.scene.height)
                       .arg(project.scene.entities.size()));
}
void Editor::selection() {
    QSignalBlocker guard(tree);
    tree->clearSelection();
    for (int i : canvas->selected)
        if (auto item = tree->topLevelItem(i))
            item->setSelected(true);
    properties();
    updateTimeline();
    canvas->update();
}
void Editor::properties() {
    int idx = current();
    auto host = new QWidget;
    auto body = new QVBoxLayout(host);
    body->setContentsMargins(9, 12, 9, 16);
    body->setSpacing(14);
    auto old = inspector->takeWidget();
    if (old)
        old->deleteLater();
    inspector->setWidget(host);
    if (canvas->selected.size() > 1) {
        batchProperties(host, body);
        return;
    }
    if (idx < 0) {
        body->addWidget(label("Main   /   Scene", "font-size:16px;font-weight:600"));
        auto bg = button("Background color…");
        body->addWidget(bg);
        connect(bg, &QPushButton::clicked, host, [this] {
            auto c = QColorDialog::getColor(QColor(project.scene.background), this);
            if (c.isValid()) {
                checkpoint();
                project.scene.background = c.name();
                canvas->update();
            }
        });
        for (QString name : {"New sprite", "HUD text", "UI button", "Import…"}) {
            auto b = button(name);
            body->addWidget(b);
            connect(b, &QPushButton::clicked, commands[name], &QAction::trigger);
        }
        body->addStretch();
        return;
    }
    auto e = project.scene.entities.at(idx);
    auto set = [this, idx, uid = e.uid, host](auto member, auto value) {
        if (world || inspector->widget() != host || idx >= project.scene.entities.size())
            return;
        auto& prior = project.scene.entities.at(idx);
        if (prior.uid != uid || prior.*member == value)
            return;
        checkpoint();
        auto& entry = project.scene.entities[idx];
        entry.*member = value;
        canvas->update();
        updateTimeline();
        QSignalBlocker block(tree);
        auto it = tree->topLevelItem(idx);
        if (it) {
            it->setText(0, entry.name);
            it->setData(0, Qt::UserRole, entry.tag);
            it->setToolTip(0, entry.tag + "   /   " + entry.uid);
            it->setCheckState(1, entry.visible ? Qt::Checked : Qt::Unchecked);
        }
        filterHierarchy();
    };
    QFormLayout* form = nullptr;
    auto group = [&](QString title) {
        auto box = new QGroupBox(title);
        form = new QFormLayout(box);
        form->setContentsMargins(5, 10, 5, 5);
        form->setSpacing(7);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        body->addWidget(box);
    };
    auto text = [&](QString label, QString Entity::* field) {
        auto line = new QLineEdit(e.*field);
        line->setObjectName(label);
        form->addRow(label, line);
        connect(line, &QLineEdit::editingFinished, host, [=] { set(field, line->text()); });
    };
    auto numeric = [&](QString name, auto field, double lo = -100000, double hi = 100000) {
        auto spin = new QDoubleSpinBox;
        spin->setObjectName(name);
        spin->setRange(lo, hi);
        spin->setKeyboardTracking(false);
        using T = std::decay_t<decltype(e.*field)>;
        spin->setDecimals(std::is_integral_v<T> ? 0 : 2);
        spin->setValue(e.*field);
        if (hi == 1)
            spin->setSingleStep(.05);
        form->addRow(name, spin);
        connect(spin, &QDoubleSpinBox::valueChanged, host, [=](double value) { set(field, T(value)); });
    };
    auto flag = [&](QString name, bool Entity::* field) {
        auto box = new QCheckBox(name);
        box->setChecked(e.*field);
        form->addRow(box);
        connect(box, &QCheckBox::toggled, host, [=](bool yes) { set(field, yes); });
    };
    auto combo = [&](QString name, QString Entity::* field, QStringList choices, QStringList ext = {}) {
        auto cb = new QComboBox;
        cb->setObjectName(name);
        cb->setMinimumContentsLength(7);
        cb->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        for (auto& s : choices)
            cb->addItem(s, s);
        if (!ext.isEmpty()) {
            cb->addItem("None", QString());
            for (auto it = project.assets.begin(); it != project.assets.end(); ++it)
                if (ext.contains(QFileInfo(it.value()).suffix().toLower()))
                    cb->addItem(QFileInfo(it.value()).fileName(), it.key());
        }
        cb->setCurrentIndex(cb->findData(e.*field));
        form->addRow(name, cb);
        connect(cb, &QComboBox::currentIndexChanged, host,
                [=] { set(field, cb->currentData().toString()); });
        return cb;
    };
    group("Entity");
    text("Name", &Entity::name);
    text("Tag", &Entity::tag);
    if (!e.prefab.isEmpty())
        form->addRow("Linked", label(QFileInfo(project.assets[e.prefab]).fileName()));
    flag("Visible", &Entity::visible);
    flag("Lock in viewport", &Entity::locked);
    group("Transform");
    numeric("X", &Entity::x);
    numeric("Y", &Entity::y);
    numeric("Width", &Entity::w, 1, 32768);
    numeric("Height", &Entity::h, 1, 32768);
    numeric("Rotation", &Entity::angle);
    group("Sprite renderer");
    combo("Sprite", &Entity::sprite, {}, {"png", "jpg", "jpeg", "bmp"});
    auto color = button(e.color);
    form->addRow("Color", color);
    connect(color, &QPushButton::clicked, host, [=, this] {
        auto c = QColorDialog::getColor(QColor(color->text()), this);
        if (c.isValid()) {
            set(&Entity::color, c.name());
            color->setText(c.name());
        }
    });
    numeric("Layer", &Entity::layer, -1000, 1000);
    numeric("Opacity", &Entity::opacity, 0, 1);
    flag("Flip horizontal", &Entity::flip);
    numeric("Parallax", &Entity::parallax, -10, 10);
    group("Camera 2D");
    flag("Follow this entity", &Entity::camera);
    numeric("Zoom", &Entity::cameraZoom, .1, 20);
    group("Sprite animation");
    numeric("Columns", &Entity::frames, 1, 4096);
    numeric("FPS", &Entity::fps, 0, 240);
    auto animate = button("Open timeline");
    form->addRow(animate);
    connect(animate, &QPushButton::clicked, host, [this] {
        tabs->setCurrentIndex(0);
        docks["Animation"]->show();
        docks["Animation"]->raise();
    });
    group("Rigidbody 2D");
    combo("Body", &Entity::body, {"None", "Static", "Dynamic", "Kinematic"});
    numeric("Gravity", &Entity::gravity, -100, 100);
    group("Collider 2D");
    combo("Shape", &Entity::shape, {"None", "Box", "Circle"});
    flag("Sensor", &Entity::sensor);
    numeric("Friction", &Entity::friction, 0, 10);
    numeric("Bounce", &Entity::bounce, 0, 1);
    group("Behavior");
    for (bool flow : {true, false}) {
        auto cb = combo(flow ? "Flow" : "Lua", flow ? &Entity::flow : &Entity::lua, {},
                        {flow ? "dotgraph" : "lua"});
        auto edit = button(flow ? "Edit or create graph" : "Edit or create script");
        form->addRow(edit);
        connect(edit, &QPushButton::clicked, host, [=, this] {
            attempt([&] {
                auto key = cb->currentData().toString();
                if (key.isEmpty())
                    newAsset(flow);
                else
                    openAsset(key);
            });
        });
    }
    group("Audio source");
    auto sound = combo("Clip", &Entity::audio, {}, {"wav"});
    numeric("Volume", &Entity::volume, 0, 1);
    flag("Loop", &Entity::loop);
    flag("Play on start", &Entity::autoplay);
    auto hear = button("Preview sound");
    auto end = button("Stop preview");
    form->addRow(hear, end);
    connect(hear, &QPushButton::clicked, host, [=, this] {
        attempt([&] {
            auto key = sound->currentData().toString();
            if (!key.isEmpty())
                audio.start(project.asset(key), project.scene.entities[idx].volume, false);
        });
    });
    connect(end, &QPushButton::clicked, host, [this] { audio.stop(); });
    group("Particles");
    numeric("Burst size", &Entity::burst, 0, 1000);
    numeric("Rate / s", &Entity::emission, 0, 500);
    numeric("Life / s", &Entity::lifetime, .01, 60);
    numeric("Speed", &Entity::particleSpeed, 0, 5000);
    numeric("Direction", &Entity::particleAngle, -360, 360);
    numeric("Spread", &Entity::spread, 0, 360);
    numeric("Fall", &Entity::particleGravity, -5000, 5000);
    numeric("Size", &Entity::particleSize, .1, 512);
    auto particles = button(e.particleColor);
    form->addRow("Tint", particles);
    connect(particles, &QPushButton::clicked, host, [=, this] {
        auto c = QColorDialog::getColor(QColor(particles->text()), this);
        if (c.isValid()) {
            set(&Entity::particleColor, c.name());
            particles->setText(c.name());
        }
    });
    group("UI");
    flag("Screen layer", &Entity::screen);
    text("Text", &Entity::text);
    numeric("Font px", &Entity::font, 1, 256);
    body->addStretch();
}
void Editor::mark(QString key) {
    dirty.insert(key);
    setWindowModified(true);
}
void Editor::checkpoint() {
    undo.append(Revision{project.scene, canvas->selected});
    if (undo.size() > 100)
        undo.removeFirst();
    redo.clear();
    mark();
}
void Editor::history(bool forward) {
    if (world)
        return;
    if (graph()) {
        graph()->history(forward);
        return;
    }
    if (code()) {
        if (forward)
            code()->redo();
        else
            code()->undo();
        return;
    }
    auto& from = forward ? redo : undo;
    if (from.isEmpty())
        return;
    (forward ? undo : redo).append(Revision{project.scene, canvas->selected});
    auto restored = from.takeLast();
    project.scene = restored.scene;
    canvas->selected = restored.selection;
    mark();
    refresh();
}
void Editor::addEntity(Entity e) {
    if (world)
        return;
    tabs->setCurrentIndex(0);
    checkpoint();
    auto& es = project.scene.entities;
    e.uid = id();
    canvas->selected = {int(es.size())};
    es.append(e);
    refresh();
    tree->scrollToBottom();
}
void Editor::remove(bool duplicate) {
    if (world)
        return;
    if (graph()) {
        if (duplicate)
            graph()->duplicate();
        else
            graph()->erase();
        return;
    }
    if (code() || current() < 0)
        return;
    auto list = canvas->selected;
    std::sort(list.rbegin(), list.rend());
    auto& es = project.scene.entities;
    checkpoint();
    canvas->selected.clear();
    for (int i : list)
        if (duplicate) {
            Entity copy = es.at(i);
            copy.uid = id();
            copy.name += " copy";
            copy.x += 16;
            copy.y += 16;
            canvas->selected << int(es.size());
            es.append(copy);
        } else
            es.removeAt(i);
    refresh();
}
void Editor::filterHierarchy() {
    QSignalBlocker guard(tree);
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        auto item = tree->topLevelItem(i);
        item->setHidden(!item->text(0).contains(filter->text(), Qt::CaseInsensitive) &&
                        !item->data(0, Qt::UserRole).toString().contains(filter->text(), Qt::CaseInsensitive));
    }
}
void Editor::filterAssets() {
    QSignalBlocker guard(files);
    for (int i = 0; i < files->count(); ++i) {
        auto item = files->item(i);
        auto path = project.assets.value(item->data(Qt::UserRole).toString());
        item->setHidden(!path.contains(fileFilter->text(), Qt::CaseInsensitive) ||
                        (fileType->currentText() != "All" &&
                         item->data(Qt::UserRole + 1).toString() != fileType->currentText()));
    }
}
void Editor::assets() {
    auto currentBrush = canvas->brush;
    auto currentAsset = files->currentItem() ? files->currentItem()->data(Qt::UserRole).toString() : QString();
    QSignalBlocker filesGuard(files);
    QSignalBlocker paletteGuard(palette);
    files->clear();
    palette->clear();
    palette->addItem("Solid color", QString());
    for (auto it = project.assets.begin(); it != project.assets.end(); ++it) {
        QFileInfo file(it.value());
        auto ext = file.suffix().toLower();
        auto icon = glyph(ext == "lua"        ? 0xe943
                          : ext == "dotgraph" ? 0xe8f2
                          : ext == "wav"      ? 0xe8d6
                                              : 0xe7c3);
        if (QStringList{"png", "jpg", "jpeg", "bmp"}.contains(ext)) {
            QPixmap pix(project.asset(it.key()));
            if (!pix.isNull())
                icon = QIcon(pix.scaled(48, 48, Qt::KeepAspectRatio, Qt::FastTransformation));
            palette->addItem(icon, file.fileName(), it.key());
        }
        QString type = QStringList{"png", "jpg", "jpeg", "bmp"}.contains(ext) ? "Images"
                       : ext == "lua"                                     ? "Scripts"
                       : ext == "dotgraph"                                ? "Visual Flow"
                       : ext == "wav"                                     ? "Audio"
                       : ext == "dotprefab"                               ? "Prefabs"
                                                                          : "Other";
        auto item = new QListWidgetItem(icon, file.fileName(), files);
        item->setToolTip(it.value() + "\n" + it.key());
        item->setData(Qt::UserRole, it.key());
        item->setData(Qt::UserRole + 1, type);
        if (it.key() == currentAsset)
            files->setCurrentItem(item);
    }
    palette->setCurrentIndex(qMax(0, palette->findData(currentBrush)));
    canvas->brush = palette->currentData().toString();
    files->sortItems();
    filterAssets();
}
void Editor::importFile(QString path) {
    if (world)
        return;
    if (path.isEmpty())
        path = QFileDialog::getOpenFileName(
            this, "Import asset", {},
            "Resources (*.png *.bmp *.jpg *.jpeg *.wav *.lua *.dotGraph *.json *.glsl *.ttf *.otf)");
    if (path.isEmpty())
        return;
    auto ext = QFileInfo(path).suffix().toLower();
    auto key = project.add(path, ext == "lua" ? "Scripts" : ext == "dotgraph" ? "VisualScripts" : "Assets");
    project.index();
    assets();
    properties();
    logLine("Imported " + project.assets[key]);
    for (int i = 0; i < files->count(); ++i)
        if (files->item(i)->data(Qt::UserRole) == key)
            files->setCurrentRow(i);
}
void Editor::openAsset(QString key) {
    attempt([&] {
        auto path = project.asset(key);
        QFileInfo file(path);
        auto ext = file.suffix().toLower();
        if (ext == "dotgraph" || ext == "lua") {
            QWidget* view = nullptr;
            if (ext == "dotgraph") {
                if (!graphs.contains(key)) {
                    auto flow = new FlowView(Graph::load(document(path)));
                    graphs[key] = flow;
                    flow->modified = [this, key] { mark(key); };
                    QTimer::singleShot(0, flow, &FlowView::fit);
                }
                view = graphs[key];
            } else {
                if (!codes.contains(key)) {
                    auto editor = new Code(QString::fromUtf8(read(path)));
                    codes[key] = editor;
                    connect(editor, &Code::textChanged, this, [this, key] { mark(key); });
                }
                view = codes[key];
            }
            view->setProperty("key", key);
            if (tabs->indexOf(view) < 0)
                tabs->addTab(view, file.fileName());
            tabs->setCurrentWidget(view);
            view->setFocus();
        } else if (ext == "wav")
            audio.start(path, .65, false);
        else if (ext == "dotprefab")
            addEntity(project.instantiate(key));
        else if (QStringList{"png", "bmp", "jpg", "jpeg"}.contains(ext)) {
            auto& img = canvas->images.get(project, key);
            Entity e;
            e.name = file.completeBaseName();
            e.sprite = key;
            e.w = img.width();
            e.h = img.height();
            addEntity(e);
        } else
            QDesktopServices::openUrl(QUrl::fromLocalFile(file.path()));
    });
}
void Editor::newAsset(bool flow) {
    if (world)
        return;
    auto name = QInputDialog::getText(this, flow ? "DE Visual Flow" : "DE Code Studio", "File name");
    if (name.isEmpty())
        return;
    auto key = id();
    QString rel = (flow ? "VisualScripts/" : "Scripts/") + safeName(name) + (flow ? ".dotGraph" : ".lua");
    auto path = project.path(rel);
    require(!QFileInfo::exists(path), "File exists");
    if (flow) {
        Graph g;
        g.nodes.append(Node{"Update", "", {0, 0}});
        store(path, g.json());
    } else
        write(path,
              "function OnCreate(self)\n    self.speed = 160\nend\n\nfunction OnUpdate(self, dt)\n    "
              "local direction = Vector2.zero()\n    if Input.is_pressed(\"RIGHT\") then direction.x = 1 "
              "end\n    if Input.is_pressed(\"LEFT\") then direction.x = -1 end\n    "
              "self.transform.position = self.transform.position + direction * self.speed * dt\nend\n");
    project.assets[key] = rel;
    project.saveIndex();
    if (current() >= 0) {
        checkpoint();
        auto& e = project.scene.entities[current()];
        (flow ? e.flow : e.lua) = key;
    }
    assets();
    properties();
    openAsset(key);
}
void Editor::renameAsset() {
    if (world || !files->currentItem())
        return;
    auto key = files->currentItem()->data(Qt::UserRole).toString();
    QFileInfo fi(project.assets[key]);
    auto name =
        QInputDialog::getText(this, "Rename", "New base name", QLineEdit::Normal, fi.completeBaseName());
    if (name.isEmpty())
        return;
    auto rel = fi.path() + "/" + safeName(name) + "." + fi.suffix();
    auto old = project.assets[key];
    require(QFile::rename(project.asset(key), project.path(rel)), "Cannot rename " + fi.fileName());
    project.assets[key] = rel;
    try {
        project.saveIndex();
    } catch (...) {
        QFile::rename(project.asset(key), project.path(old));
        project.assets[key] = old;
        throw;
    }
    for (int i = 1; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("key") == key)
            tabs->setTabText(i, QFileInfo(rel).fileName());
    assets();
    properties();
    project.index();
}
void Editor::prefab() {
    if (world || current() < 0)
        return;
    auto e = project.scene.entities.at(current());
    auto name = QInputDialog::getText(this, "Save prefab", "Name", QLineEdit::Normal, e.name);
    if (name.isEmpty())
        return;
    auto key = project.savePrefab(e, name);
    checkpoint();
    auto instance = project.instantiate(key);
    instance.uid = e.uid;
    project.scene.entities[current()] = instance;
    assets();
    refresh();
}
void Editor::pixels(bool existing) {
    if (world)
        return;
    QImage image;
    if (existing) {
        require(files->currentItem(), "Select a sprite in Project files first.");
        image = canvas->images.get(project, files->currentItem()->data(Qt::UserRole).toString());
    } else {
        bool ok = false;
        int size = QInputDialog::getInt(this, "New sprite", "Square size in pixels", 32, 1, 1024, 1, &ok);
        if (!ok)
            return;
        image = QImage(size, size, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
    }
    if (!editPixels(this, image))
        return;
    QTemporaryDir tmp;
    require(tmp.isValid(), "Cannot stage PNG");
    for (;;) {
        auto name = QInputDialog::getText(this, "New PNG", "File name without extension");
        if (name.isEmpty())
            return;
        if (!attempt([&] {
                auto file = tmp.filePath(safeName(name) + ".png");
                require(image.save(file, "PNG"), "PNG export failed");
                importFile(file);
            }))
            continue;
        break;
    }
}
} // namespace studio
