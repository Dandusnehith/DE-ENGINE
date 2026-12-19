#include "editor.h"
#include "publish.h"
namespace studio {
void Editor::logLine(QString s) {
    log(s);
    console->appendPlainText(QTime::currentTime().toString("HH:mm:ss") + "    " + s);
}
bool Editor::save() {
    return attempt([this] {
        for (auto g : graphs)
            g->graph.validate();
        project.validate();
        Scene::load(project.scene.json());
        for (auto it = graphs.begin(); it != graphs.end(); ++it)
            if (dirty.contains(it.key()))
                store(project.asset(it.key()), it.value()->graph.json());
        for (auto it = codes.begin(); it != codes.end(); ++it)
            if (dirty.contains(it.key()))
                write(project.asset(it.key()), it.value()->toPlainText().toUtf8());
        if (dirty.contains("scene"))
            project.saveScene();
        project.index();
        dirty.clear();
        setWindowModified(false);
        logLine("Saved " + project.name);
    });
}
void Editor::closeEvent(QCloseEvent* ev) {
    if (!dirty.isEmpty()) {
        auto choice =
            QMessageBox::question(this, "Unsaved changes", "Save all changes to " + project.name + "?",
                                  QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (choice == QMessageBox::Cancel || (choice == QMessageBox::Save && !save())) {
            ev->ignore();
            return;
        }
    }
    clock.stop();
    QSettings prefs;
    prefs.setValue("geometry", saveGeometry());
    prefs.setValue("workspace", workspace);
    prefs.setValue("layout/" + workspace, saveState());
    ev->accept();
}
void Editor::play() {
    if (world)
        stop();
    QTemporaryDir temp;
    require(temp.isValid(), "Cannot create preview cache");
    QMap<QString, QString> overrides;
    for (auto& key : dirty) {
        if (!codes.contains(key) && !graphs.contains(key))
            continue;
        auto path = temp.filePath(safeName(QFileInfo(project.assets[key]).fileName()));
        overrides[key] = path;
        if (codes.contains(key))
            write(path, codes[key]->toPlainText().toUtf8());
        else
            store(path, graphs[key]->graph.json());
    }
    world = std::make_unique<World>(project, true, overrides);
    audio.stop();
    paused = animation = false;
    accumulator = 0;
    canvas->game = world.get();
    canvas->keys.clear();
    canvas->click.reset();
    tabs->setCurrentIndex(0);
    tabs->setTabText(0, "Game");
    tileTools->hide();
    inspector->setDisabled(true);
    tree->setDisabled(true);
    commands["Pause"]->setEnabled(true);
    commands["Stop"]->setEnabled(true);
    commands["Play"]->setText("Restart");
    for (auto g : graphs)
        g->trace.clear();
    canvas->setFocus();
    elapsed.start();
    clock.start();
    logLine("Game started   /   60 Hz fixed step");
}
void Editor::pause() {
    if (!world)
        return;
    paused = !paused;
    world->pause(paused);
    commands["Pause"]->setText(paused ? "Resume" : "Pause");
    if (paused)
        clock.stop();
    else {
        elapsed.start();
        clock.start();
        tabs->setCurrentIndex(0);
        canvas->setFocus();
    }
}
void Editor::stop() {
    clock.stop();
    canvas->game = nullptr;
    world.reset();
    paused = animation = false;
    canvas->keys.clear();
    canvas->preview = 0;
    tabs->setTabText(0, "Main   /   Scene");
    tabs->setCurrentIndex(0);
    inspector->setEnabled(true);
    tree->setEnabled(true);
    commands["Pause"]->setEnabled(false);
    commands["Stop"]->setEnabled(false);
    commands["Pause"]->setText("Pause");
    commands["Play"]->setText("Play");
    canvas->update();
    refresh();
    logLine("Stopped");
}
void Editor::step() {
    if (!world)
        return;
    world->step(canvas->keys, std::exchange(canvas->click, {}));
    for (auto& line : world->messages)
        logLine(line);
    world->messages.clear();
    if (world->ticks % 10 == 0 || world->breakpoint || paused) {
        auto& scene = world->project.scene;
        stats->setText(QString("  Tick %1    /    %2 ms      Box2D %3 ms      Draw items %4      Images %5 "
                               "     Contacts %6")
                           .arg(world->ticks)
                           .arg(world->tickMs, 0, 'f', 3)
                           .arg(world->physicsMs, 0, 'f', 3)
                           .arg(canvas->draws)
                           .arg(canvas->images.cache.size())
                           .arg(world->contacts.size()));
        QStringList state;
        for (int i = 0; i < world->actors.size(); ++i) {
            auto& actor = world->actors[i];
            auto& e = scene.entities[i];
            auto& s = actor.state;
            QStringList vars;
            for (auto it = s.vars.begin(); it != s.vars.end(); ++it)
                vars << it.key() + "=" + QString::number(it.value());
            state << QString("%1   (%2, %3)   v(%4, %5)   %6  %7")
                         .arg(e.name)
                         .arg(e.x, 0, 'f', 1)
                         .arg(e.y, 0, 'f', 1)
                         .arg(s.vx, 0, 'f', 1)
                         .arg(s.vy, 0, 'f', 1)
                         .arg(s.dead       ? "destroyed"
                              : s.grounded ? "grounded"
                                           : "")
                         .arg(vars.join("  "));
            if (!actor.trace.isEmpty()) {
                QStringList path;
                for (int index : actor.trace.last(qMin(qsizetype(10), actor.trace.size())))
                    path << actor.graph.nodes[index].op;
                state << "    " + path.join("  →  ");
                if (graphs.contains(e.flow)) {
                    graphs[e.flow]->trace = actor.trace;
                    graphs[e.flow]->update();
                }
            }
        }
        inspect->setPlainText(state.join('\n'));
    }
    canvas->update();
    if (world->breakpoint && !paused) {
        pause();
        docks["Runtime"]->show();
        docks["Runtime"]->raise();
        logLine("Flow breakpoint   /   tick " + QString::number(world->ticks));
    }
}
void Editor::tick() {
    auto dt = qMin(.12, elapsed.nsecsElapsed() / 1e9);
    elapsed.restart();
    if (!world) {
        if (animation && current() >= 0) {
            canvas->preview += dt;
            auto& e = project.scene.entities[current()];
            QSignalBlocker b(scrub);
            scrub->setValue(int(fmod(canvas->preview * e.fps, e.frames)));
            canvas->update();
        }
        return;
    }
    try {
        accumulator += dt;
        while (!paused && accumulator >= Frame::dt) {
            step();
            accumulator -= Frame::dt;
        }
    } catch (std::exception& ex) {
        stop();
        logLine(QString("Error   /   ") + ex.what());
        docks["Console"]->show();
        docks["Console"]->raise();
    }
}
void Editor::setupTimeline() {
    auto host = new QWidget;
    auto v = new QVBoxLayout(host);
    auto row = new QHBoxLayout;
    v->addLayout(row);
    auto run = button("Preview", 0xe768), reset = button("Reset", 0xe71a);
    row->addWidget(run);
    row->addWidget(reset);
    row->addWidget(scrub);
    timeline->setViewMode(QListView::IconMode);
    timeline->setIconSize({42, 42});
    timeline->setMovement(QListView::Static);
    timeline->setWrapping(false);
    timeline->setMinimumHeight(78);
    v->addWidget(timeline);
    panel("Animation", host, Qt::BottomDockWidgetArea);
    tabifyDockWidget(docks["Console"], docks["Animation"]);
    connect(run, &QPushButton::clicked, this, [this] {
        if (world || current() < 0)
            return;
        animation = !animation;
        if (animation) {
            tabs->setCurrentIndex(0);
            elapsed.start();
            clock.start();
        } else
            clock.stop();
    });
    connect(reset, &QPushButton::clicked, this, [this] {
        if (!world) {
            clock.stop();
            animation = false;
            canvas->preview = 0;
            scrub->setValue(0);
            canvas->update();
        }
    });
    connect(timeline, &QListWidget::itemClicked, this,
            [this](auto item) { scrub->setValue(timeline->row(item)); });
    connect(scrub, &QSlider::valueChanged, this, [this](int value) {
        if (current() < 0 || world)
            return;
        animation = false;
        clock.stop();
        auto& e = project.scene.entities[current()];
        canvas->preview = (value + .01) / qMax(.01, e.fps);
        canvas->update();
    });
}
void Editor::updateTimeline() {
    QSignalBlocker block(scrub);
    timeline->clear();
    if (current() < 0)
        return;
    auto& e = project.scene.entities[current()];
    scrub->setRange(0, e.frames - 1);
    if (e.sprite.isEmpty())
        return;
    try {
        auto& img = canvas->images.get(project, e.sprite);
        int width = img.width() / e.frames;
        if (width < 1)
            return;
        for (int i = 0; i < e.frames; ++i) {
            auto frame = QPixmap::fromImage(img.copy(i * width, 0, width, img.height()))
                             .scaled(42, 42, Qt::KeepAspectRatio, Qt::FastTransformation);
            new QListWidgetItem(QIcon(frame), QString::number(i + 1), timeline);
        }
    } catch (std::exception& ex) {
        logLine(ex.what());
    }
}
void Editor::build() {
    if (world)
        stop();
    if (!save())
        return;
    QDialog dialog(this);
    dialog.setWindowTitle("DE Publish   /   Windows x64");
    dialog.setMinimumWidth(520);
    QFormLayout form(&dialog);
    form.setContentsMargins(24, 24, 24, 24);
    form.setSpacing(14);
    form.addRow(label("Windows x64   /   Release", "font-size:20px;font-weight:600"));
    QLineEdit name(project.name),
        path(project.root + "/Builds/Release " + QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss"));
    form.addRow("Executable", &name);
    form.addRow("Game window",
                label(QString("%1 × %2").arg(project.resolution.width()).arg(project.resolution.height())));
    auto line = new QHBoxLayout;
    line->addWidget(&path);
    auto pick = button("", 0xe838);
    line->addWidget(pick);
    form.addRow("New folder", line);
    connect(pick, &QPushButton::clicked, &dialog, [&] {
        auto folder = QFileDialog::getExistingDirectory(&dialog, "Parent folder", project.root);
        if (!folder.isEmpty())
            path.setText(folder + "/" + name.text());
    });
    QCheckBox launch("Launch game after packaging");
    launch.setChecked(true);
    form.addRow(&launch);
    auto go = button("Build release", 0xe898, true);
    form.addRow(go);
    connect(go, &QPushButton::clicked, &dialog, &QDialog::accept);
    if (!dialog.exec())
        return;
    require(QDir::isAbsolutePath(path.text()), "Choose an absolute directory.");
    logLine("Packaging " + name.text());
    auto exe = publish(project, home(), QDir::fromNativeSeparators(path.text()), name.text());
    logLine("Build complete   /   " + exe);
    docks["Console"]->show();
    docks["Console"]->raise();
    if (launch.isChecked())
        require(QProcess::startDetached(exe, {}, QFileInfo(exe).path()), "Cannot launch " + exe);
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(exe).path()));
}
} // namespace studio
