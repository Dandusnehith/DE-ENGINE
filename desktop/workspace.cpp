#include "editor.h"
namespace studio {
Editor::Editor(Project p) : project(std::move(p)), canvas(new Canvas(project)) {
    setWindowTitle(project.name + "[*]   —   DOT ENGINE EDITOR");
    setMinimumSize(940, 600);
    resize(1440, 885);
    project.index();
    buildUi();
    setupCommands();
    setupWorkshop();
    canvas->checkpoint = [this] { checkpoint(); };
    canvas->changed = [this] { refresh(); };
    canvas->selectedChanged = [this] { selection(); };
    canvas->status = [this](QString s) { position->setText(s); };
    if (!project.scene.entities.isEmpty())
        canvas->selected = {0};
    assets();
    refresh();
    logLine("Opened " + project.file);
    setDockOptions(AllowTabbedDocks | AllowNestedDocks | GroupedDragging);
    resizeDocks({docks["Hierarchy"], docks["Inspector"]}, {240, 294}, Qt::Horizontal);
    resizeDocks({docks["Console"]}, {145}, Qt::Vertical);
    layoutDefault = saveState();
    QSettings settings;
    restoreGeometry(settings.value("geometry").toByteArray());
    workspace = settings.value("workspace", "General").toString();
    if (workspacePicker->findText(workspace) < 0)
        workspace = "General";
    workspacePicker->setCurrentText(workspace);
    restoreState(settings.value("layout/" + workspace, layoutDefault).toByteArray());
    clock.setTimerType(Qt::PreciseTimer);
    clock.setInterval(16);
    connect(&clock, &QTimer::timeout, this, &Editor::tick);
}
void Editor::panel(QString name, QWidget* body, Qt::DockWidgetArea area) {
    auto dock = new QDockWidget(name, this);
    dock->setObjectName(name);
    dock->setWidget(body);
    docks[name] = dock;
    addDockWidget(area, dock);
}
void Editor::buildUi() {
    setCentralWidget(tabs);
    tabs->setDocumentMode(true);
    tabs->setElideMode(Qt::ElideRight);
    tabs->setUsesScrollButtons(true);
    tabs->addTab(canvas, glyph(0xe81e), "Main   /   Scene");
    tabs->setTabsClosable(true);
    tabs->tabBar()->setTabButton(0, QTabBar::RightSide, nullptr);
    connect(tabs, &QTabWidget::tabCloseRequested, this, [this](int i) {
        if (i <= 0 || !save())
            return;
        auto w = tabs->widget(i);
        auto key = w->property("key").toString();
        graphs.remove(key);
        codes.remove(key);
        tabs->removeTab(i);
        w->deleteLater();
    });
    auto browse = [&](QString title, QLineEdit* search, QWidget* view) {
        auto widget = new QWidget;
        widget->setMinimumWidth(174);
        auto box = new QVBoxLayout(widget);
        box->setContentsMargins(7, 8, 7, 4);
        search->setClearButtonEnabled(true);
        search->setAccessibleName("Search " + title.toLower());
        search->setPlaceholderText("Filter " + title.toLower());
        box->addWidget(search);
        box->addWidget(view);
        panel(title, widget, Qt::LeftDockWidgetArea);
    };
    tree->setHeaderHidden(true);
    tree->setRootIsDecorated(false);
    tree->setUniformRowHeights(true);
    tree->setAlternatingRowColors(true);
    tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tree->setColumnCount(2);
    tree->header()->setStretchLastSection(false);
    tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    tree->setColumnWidth(1, 25);
    browse("Hierarchy", filter, tree);
    filter->setPlaceholderText("Filter by name or tag");
    filter->setToolTip("Search entity names and tags (case-insensitive)");
    filter->setAccessibleDescription(filter->toolTip());
    browse("Project files", fileFilter, files);
    fileType->setObjectName("AssetTypeFilter");
    fileType->setAccessibleName("Asset type filter");
    fileType->setToolTip("Filter asset type together with the text search");
    fileType->addItems({"All", "Images", "Scripts", "Visual Flow", "Audio", "Prefabs", "Other"});
    auto browserLayout = static_cast<QVBoxLayout*>(docks["Project files"]->widget()->layout());
    browserLayout->insertWidget(1, fileType);
    addDockWidget(Qt::BottomDockWidgetArea, docks["Project files"]);
    connect(filter, &QLineEdit::textChanged, this, [this] { filterHierarchy(); });
    connect(fileFilter, &QLineEdit::textChanged, this, [this] { filterAssets(); });
    connect(fileType, &QComboBox::currentIndexChanged, this, [this] { filterAssets(); });
    connect(tree, &QTreeWidget::itemSelectionChanged, this, [this] {
        canvas->selected.clear();
        for (auto it : tree->selectedItems())
            canvas->selected << tree->indexOfTopLevelItem(it);
        properties();
        updateTimeline();
        canvas->update();
    });
    connect(tree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* item, int col) {
        if (col != 1 || world)
            return;
        int idx = tree->indexOfTopLevelItem(item);
        if (idx < 0 || idx >= project.scene.entities.size())
            return;
        checkpoint();
        project.scene.entities[idx].visible = item->checkState(1) == Qt::Checked;
        properties();
        canvas->update();
    });
    connect(files, &QListWidget::itemActivated, this,
            [this](auto item) { openAsset(item->data(Qt::UserRole).toString()); });
    inspector->setWidgetResizable(true);
    inspector->setMinimumWidth(252);
    panel("Inspector", inspector, Qt::RightDockWidgetArea);
    for (auto view : {console, inspect}) {
        view->setReadOnly(true);
        view->setFont(QFont("Cascadia Mono", 9));
        view->setMaximumBlockCount(1000);
        view->setMinimumHeight(65);
    }
    auto consoleHost = new QWidget;
    auto consoleLayout = new QVBoxLayout(consoleHost);
    consoleLayout->setContentsMargins(7, 6, 7, 4);
    auto consoleTools = new QHBoxLayout;
    auto consoleSearch = new QLineEdit;
    consoleSearch->setObjectName("ConsoleSearch");
    consoleSearch->setPlaceholderText("Find in console");
    consoleSearch->setAccessibleName("Find in console");
    consoleSearch->setClearButtonEnabled(true);
    auto previous = button("Previous");
    auto next = button("Next");
    auto clear = button("Clear");
    clear->setObjectName("ClearConsole");
    clear->setToolTip("Clear displayed messages; the session log on disk is unchanged");
    consoleTools->addWidget(consoleSearch, 1);
    consoleTools->addWidget(previous);
    consoleTools->addWidget(next);
    consoleTools->addWidget(clear);
    consoleLayout->addLayout(consoleTools);
    consoleLayout->addWidget(console);
    auto findMessage = [this, consoleSearch](bool backwards) {
        if (consoleSearch->text().isEmpty())
            return;
        auto flags = backwards ? QTextDocument::FindBackward : QTextDocument::FindFlags{};
        auto cursor = console->textCursor();
        if (!console->find(consoleSearch->text(), flags)) {
            console->moveCursor(backwards ? QTextCursor::End : QTextCursor::Start);
            if (!console->find(consoleSearch->text(), flags)) {
                console->setTextCursor(cursor);
                statusBar()->showMessage("No matching console message", 3000);
            }
        }
    };
    connect(consoleSearch, &QLineEdit::returnPressed, this, [findMessage] { findMessage(false); });
    connect(next, &QPushButton::clicked, this, [findMessage] { findMessage(false); });
    connect(previous, &QPushButton::clicked, this, [findMessage] { findMessage(true); });
    connect(clear, &QPushButton::clicked, console, &QPlainTextEdit::clear);
    panel("Console", consoleHost, Qt::BottomDockWidgetArea);
    tabifyDockWidget(docks["Project files"], docks["Console"]);
    panel("Runtime", inspect, Qt::BottomDockWidgetArea);
    tabifyDockWidget(docks["Console"], docks["Runtime"]);
    setupTimeline();
    docks["Project files"]->raise();
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
    statusBar()->addWidget(stats, 1);
    statusBar()->addPermanentWidget(position);
    stats->setText(QString("  Main   /   %1 × %2     •     %3 entities")
                       .arg(project.scene.width)
                       .arg(project.scene.height)
                       .arg(project.scene.entities.size()));
}
void Editor::setupCommands() {
    auto bar = [&](QString title) {
        auto b = addToolBar(title);
        b->setObjectName(title);
        b->setMovable(false);
        b->setIconSize({18, 18});
        b->setToolButtonStyle(Qt::ToolButtonIconOnly);
        return b;
    };
    tools = bar("Studio");
    addToolBarBreak();
    flowTools = bar("Visual Flow");
    flowTools->hide();
    tileTools = bar("Tile brush");
    tileTools->hide();
    auto logo = new QLabel;
    logo->setPixmap(windowIcon().pixmap(28, 28));
    logo->setContentsMargins(2, 0, 6, 0);
    tools->addWidget(logo);
    QMap<QString, QMenu*> menus;
    for (QString name : {"File", "Edit", "View", "Entity", "Assets", "Project", "Tools", "Window", "Help"})
        menus[name] = menuBar()->addMenu(name);
    auto action = [&](QString menu, QString title, QString shortcut, ushort icon, std::function<void()> fn,
                      QToolBar* toolbar = nullptr) {
        auto a = menus[menu]->addAction(
            icon ? glyph(icon, title == "Play" ? "#6be1be" : "#afbbc7") : QIcon(), title);
        commands[title] = a;
        if (!shortcut.isEmpty())
            a->setShortcut(QKeySequence(shortcut));
        a->setToolTip(shortcut.isEmpty() ? title : title + " (" + shortcut + ")");
        connect(a, &QAction::triggered, this, [fn] { attempt(fn); });
        if (toolbar)
            toolbar->addAction(a);
        return a;
    };
    action("File", "Save all", "Ctrl+S", 0xe74e, [this] { save(); }, tools);
    action("File", "Open project…", "Ctrl+O", 0xe838, [this] {
        auto path =
            QFileDialog::getOpenFileName(this, "Open project", project.root, "DOT Project (*.dotproj)");
        if (!path.isEmpty() && path != project.file)
            QProcess::startDetached(QCoreApplication::applicationFilePath(), {path});
    });
    action("File", "Project Hub", "", 0xe80f,
           [] { QProcess::startDetached(home() + "/DOT ENGINE HUB.exe", QStringList{}); });
    action("File", "Close", "Ctrl+Q", 0, [this] { close(); });
    action("Edit", "Undo", "Ctrl+Z", 0xe7a7, [this] { history(false); });
    action("Edit", "Redo", "Ctrl+Y", 0xe7a6, [this] { history(true); });
    action("Edit", "Duplicate", "Ctrl+D", 0xe8c8, [this] { remove(true); });
    action("Edit", "Delete", "Delete", 0xe74d, [this] { remove(false); });
    action("Edit", "Find", "Ctrl+F", 0xe721, [this] {
        if (code())
            code()->findText(false);
        else
            filter->setFocus();
    });
    action("Edit", "Replace", "Ctrl+H", 0, [this] {
        if (code())
            code()->findText(true);
    });
    tools->addSeparator();
    auto group = new QActionGroup(this);
    for (int i = 0; i < 3; ++i) {
        auto a = action(
            "View", QStringList{"Move", "Rotate", "Scale"}[i], QStringList{"Alt+1", "Alt+2", "Alt+3"}[i],
            QList<ushort>{0xe7c2, 0xe7ad, 0xe740}[i], [this, i] { canvas->tool = i; }, tools);
        a->setCheckable(true);
        group->addAction(a);
        a->setChecked(i == 0);
    }
    action(
        "View", "Fit", "Ctrl+0", 0xe9a6,
        [this] {
            if (graph())
                graph()->fit();
            else
                canvas->fit();
        },
        tools);
    action(
        "View", "Grid", "Ctrl+G", 0xe80a,
        [this] {
            canvas->grid = !canvas->grid;
            canvas->update();
        },
        tools)
        ->setCheckable(true);
    action(
        "View", "Snap", "Ctrl+Shift+G", 0xe773, [this] { canvas->snap = !canvas->snap; }, tools)
        ->setCheckable(true);
    action("View", "Physics overlay", "F8", 0xe9d9, [this] {
        canvas->debug = !canvas->debug;
        canvas->update();
    })->setCheckable(true);
    action("View", "Switch theme", "", 0xe793, toggleTheme);
    action("Entity", "New sprite", "Ctrl+N", 0xe710, [this] { addEntity(Entity()); }, tools);
    action("Entity", "HUD text", "", 0xe8d2, [this] {
        Entity e;
        e.text = "Score   {score}";
        e.name = "Score";
        e.screen = true;
        e.w = 180;
        e.y = 35;
        addEntity(e);
    });
    action("Entity", "UI button", "", 0xe8fb, [this] {
        Entity e;
        e.text = "Play";
        e.name = "Button";
        e.screen = true;
        e.w = 160;
        e.h = 42;
        e.tag = "Button";
        addEntity(e);
    });
    action("Entity", "Camera 2D", "", 0xe722, [this] {
        Entity e;
        e.name = "Camera";
        e.camera = true;
        addEntity(e);
    });
    auto effects = menus["Entity"]->addMenu("Particle emitter");
    struct Preset {
        QString name, color;
        double rate, life, speed, angle, spread, fall, size;
    };
    for (auto fx : QList<Preset>{{"Fire", "#ff893d", 80, .65, 90, -90, 34, -30, 7},
                                 {"Smoke", "#adb4bd", 24, 2.1, 44, -90, 30, -8, 12},
                                 {"Rain", "#8cdbff", 110, 1.7, 255, 104, 14, 160, 2},
                                 {"Snow", "#e8f7ff", 25, 4, 53, 90, 95, 12, 4},
                                 {"Sparks", "#ffd071", 72, .85, 160, -80, 135, 225, 3},
                                 {"Dust", "#e2b48d", 35, 1.1, 58, -90, 150, -10, 4},
                                 {"Magic", "#b899fe", 75, 1, 65, -90, 360, -55, 3},
                                 {"Water", "#5cd3fa", 85, 1.6, 225, -90, 46, 290, 4},
                                 {"Collectible", "#ffe87a", 22, .65, 45, -90, 360, -30, 3},
                                 {"Pollen", "#d7ff88", 10, 4, 28, -40, 130, -4, 3}})
        effects->addAction(fx.name, [this, fx] {
            Entity e;
            e.name = fx.name;
            e.particleColor = fx.color;
            e.emission = fx.rate;
            e.lifetime = fx.life;
            e.particleSpeed = fx.speed;
            e.particleAngle = fx.angle;
            e.spread = fx.spread;
            e.particleGravity = fx.fall;
            e.particleSize = fx.size;
            e.burst = 20;
            addEntity(e);
        });
    action("Entity", "Save as prefab…", "", 0, [this] { prefab(); });
    action("Entity", "Apply to prefab…", "", 0, [this] {
        if (world || current() < 0)
            return;
        auto key = project.scene.entities[current()].prefab;
        require(!key.isEmpty(), "Select a prefab instance.");
        if (QMessageBox::question(
                this, "Apply to prefab",
                "Update " + project.assets[key] +
                    " now? This changes all linked instances except their local overrides.") !=
            QMessageBox::Yes)
            return;
        project.applyInstance(current());
        undo.clear();
        redo.clear();
        mark();
        refresh();
    });
    action("Entity", "Revert prefab", "", 0, [this] {
        if (world || current() < 0)
            return;
        auto e = project.scene.entities[current()];
        require(!e.prefab.isEmpty(), "Select a prefab instance.");
        auto fresh = project.instantiate(e.prefab);
        fresh.uid = e.uid;
        checkpoint();
        project.scene.entities[current()] = fresh;
        refresh();
    });
    action("Assets", "Import…", "Ctrl+I", 0xe8b5, [this] { importFile(); });
    action("Assets", "New pixel art…", "", 0xe790, [this] { pixels(false); });
    action("Assets", "Edit pixels as copy…", "", 0xe790, [this] { pixels(true); });
    action("Assets", "New Visual Flow…", "Ctrl+Shift+N", 0xe8f2, [this] { newAsset(true); });
    action("Assets", "New Lua script…", "", 0xe943, [this] { newAsset(false); });
    action("Assets", "Rename asset…", "F2", 0, [this] { renameAsset(); });
    action("Assets", "Reload images", "", 0xe72c, [this] {
        canvas->images.cache.clear();
        assets();
        canvas->update();
    });
    tools->addSeparator();
    action(
        "Project", "Play", "F5", 0xe768,
        [this] {
            try {
                play();
            } catch (std::exception& ex) {
                commands["Play"]->setChecked(bool(world));
                logLine(ex.what());
                docks["Console"]->show();
                docks["Console"]->raise();
                throw;
            }
        },
        tools);
    action("Project", "Pause", "F6", 0xe769, [this] { pause(); }, tools);
    action("Project", "Stop", "Shift+F5", 0xe71a, [this] { stop(); }, tools);
    action("Project", "Step tick", "F10", 0xe893, [this] {
        if (world) {
            if (!paused)
                pause();
            step();
        }
    }, tools);
    tools->addSeparator();
    action("Project", "Publish", "Ctrl+B", 0xe898, [this] { build(); }, tools);
    auto spacer = new QWidget;
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tools->addWidget(spacer);
    action("Tools", "Commands…", "Ctrl+Shift+P", 0xe721, [this] { commandPalette(); }, tools);
    workspacePicker->setObjectName("WorkspacePicker");
    workspacePicker->setAccessibleName("Workspace layout");
    workspacePicker->setToolTip("Switch workspace layout");
    workspacePicker->addItems({"General", "Scene Design", "Visual Programming", "Code", "Animation",
                               "Tilemap", "Debugging", "Audio"});
    tools->addWidget(workspacePicker);
    connect(workspacePicker, &QComboBox::textActivated, this, &Editor::changeWorkspace);
    action("Tools", "Tile brush", "Ctrl+T", 0xe80a, [this] {
        if (world)
            stop();
        tabs->setCurrentIndex(0);
        tileTools->setVisible(!tileTools->isVisible());
    });
    action(
        "Tools", "New node", "Insert", 0xe710,
        [this] {
            if (graph())
                graph()->add();
        },
        flowTools);
    action(
        "Tools", "Breakpoint", "F9", 0xe7c1,
        [this] {
            if (graph())
                graph()->toggle();
        },
        flowTools);
    flowTools->addWidget(label(
        "    White wires: action order   /   Colored wires: values   /   Double-click: edit", "color:#90a1b3"));
    action("Tools", "Starter behaviors…", "", 0xe710, [this] {
        if (graph()) graph()->recipes();
    }, flowTools);
    action("Help", "Visual Flow first steps", "", 0xe8f1, [] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(resources() + "/visual-flow.html"));
    }, flowTools);
    action("Tools", "Check graph", "", 0xe73e, [this] {
        if (graph()) {
            graph()->graph.validate();
            statusBar()->showMessage("Graph connections are valid. Check scene body/collider settings, then press F5 to test.", 6000);
        }
    }, flowTools);
    tileTools->addWidget(label("  Tile  "));
    tileTools->addWidget(palette);
    connect(palette, &QComboBox::currentIndexChanged, this,
            [this] { canvas->brush = palette->currentData().toString(); });
    auto size = new QSpinBox;
    size->setRange(4, 512);
    size->setValue(16);
    size->setSuffix(" px");
    tileTools->addWidget(size);
    connect(size, &QSpinBox::valueChanged, this, [this](int n) {
        canvas->step = n;
        canvas->update();
    });
    auto layer = new QSpinBox;
    layer->setRange(-100, 100);
    tileTools->addWidget(label("  Layer  "));
    tileTools->addWidget(layer);
    connect(layer, &QSpinBox::valueChanged, this, [this](int n) { canvas->layer = n; });
    auto solid = new QCheckBox("Solid");
    tileTools->addWidget(solid);
    connect(solid, &QCheckBox::toggled, this, [this](bool b) { canvas->solid = b; });
    tileTools->addWidget(label("  Left paint   /   Right erase   /   Ctrl+T finish", "color:#90a1b3"));
    connect(tileTools, &QToolBar::visibilityChanged, this, [this](bool show) {
        canvas->painting = show;
        canvas->update();
    });
    connect(tabs, &QTabWidget::currentChanged, this, [this](int i) {
        flowTools->setVisible(graph());
        if (i != 0)
            tileTools->hide();
        if (i == 0)
            canvas->setFocus();
    });
    for (auto d : docks)
        menus["Window"]->addAction(d->toggleViewAction());
    auto layouts = menus["Window"]->addMenu("Workspace");
    for (QString name : {"General", "Scene Design", "Visual Programming", "Code", "Animation", "Tilemap",
                         "Debugging", "Audio"})
        layouts->addAction(name, [this, name] { changeWorkspace(name); });
    action("Window", "Reset layout", "", 0, [this] {
        restoreState(layoutDefault);
        tileTools->hide();
        flowTools->setVisible(graph());
    });
    action("Help", "User manual", "F1", 0xe8f1, manual);
    action("Help", "About DOT ENGINE", "", 0, [this] {
        QMessageBox::about(this, "DOT ENGINE",
                           "DOT ENGINE 0.4.0   /   Windows x64\nDandusnehith   ·   DS_DEX_DEV Studios\nQt "
                           "6.12.1   ·   SDL 3.2.28   ·   Box2D 2.4.1   ·   Lua 5.4.8");
    });
    for (auto view : {static_cast<QWidget*>(tree), static_cast<QWidget*>(files)}) {
        view->setContextMenuPolicy(Qt::ActionsContextMenu);
        for (auto name :
             view == tree
                 ? QStringList{"New sprite", "HUD text", "Duplicate", "Delete", "Save as prefab…"}
                 : QStringList{"Import…", "New pixel art…", "Edit pixels as copy…", "New Visual Flow…",
                               "New Lua script…", "Rename asset…", "Reload images"})
            view->addAction(commands[name]);
    }
    commands["Pause"]->setEnabled(false);
    commands["Stop"]->setEnabled(false);
    commands["Step tick"]->setEnabled(false);
    commands["Play"]->setCheckable(true);
    commands["Pause"]->setCheckable(true);
    commands["Grid"]->setChecked(canvas->grid);
    commands["Snap"]->setChecked(canvas->snap);
}
void Editor::changeWorkspace(QString name) {
    QSettings settings;
    settings.setValue("layout/" + workspace, saveState());
    workspace = name;
    workspacePicker->setCurrentText(name);
    auto state = settings.value("layout/" + name).toByteArray();
    restoreState(state.isEmpty() ? layoutDefault : state);
    tileTools->hide();
    if (name == "Visual Programming" || name == "Code" || name == "Audio") {
        QString ext = name == "Code" ? ".lua" : name == "Audio" ? ".wav" : ".dotGraph";
        for (auto it = project.assets.begin(); it != project.assets.end(); ++it)
            if (it.value().endsWith(ext, Qt::CaseInsensitive)) {
                openAsset(it.key());
                break;
            }
    } else
        tabs->setCurrentIndex(0);
    if (state.isEmpty()) {
        if (name == "Scene Design")
            for (QString title : {"Console", "Runtime", "Animation"})
                docks[title]->hide();
        if (name == "Animation" || name == "Debugging") {
            auto d = docks[name == "Animation" ? "Animation" : "Runtime"];
            d->show();
            d->raise();
        }
        if (name == "Tilemap")
            tileTools->show();
        if (name == "Visual Programming" || name == "Code")
            docks["Inspector"]->hide();
    }
    flowTools->setVisible(graph());
}
void Editor::commandPalette() {
    QDialog dialog(this);
    dialog.setWindowTitle("Commands");
    dialog.setObjectName("CommandPalette");
    dialog.resize(420, 480);
    QVBoxLayout v(&dialog);
    QLineEdit q;
    q.setObjectName("CommandSearch");
    q.setAccessibleName("Search commands");
    q.setPlaceholderText("Search commands or shortcuts");
    QListWidget l;
    l.setObjectName("CommandResults");
    l.setAccessibleName("Matching commands");
    QLabel count;
    count.setObjectName("CommandCount");
    v.addWidget(&q);
    v.addWidget(&l);
    v.addWidget(&count);
    auto fill = [&] {
        l.clear();
        auto words = q.text().simplified().split(' ', Qt::SkipEmptyParts);
        for (auto command = commands.cbegin(); command != commands.cend(); ++command) {
            auto a = command.value();
            auto searchable = a->text() + " " + a->shortcut().toString();
            bool matches = std::all_of(words.cbegin(), words.cend(), [&](const QString& word) {
                return searchable.contains(word, Qt::CaseInsensitive);
            });
            if (a->isEnabled() && matches) {
                auto it =
                    new QListWidgetItem(a->icon(), a->text() + "     " + a->shortcut().toString(), &l);
                it->setData(Qt::UserRole, command.key());
            }
        }
        count.setText(l.count() ? QString("%1 commands · Enter to run · Esc to close").arg(l.count())
                               : "No matching commands. Try another name or shortcut.");
        l.setCurrentRow(0);
    };
    fill();
    connect(&q, &QLineEdit::textChanged, &dialog, fill);
    connect(&q, &QLineEdit::returnPressed, &dialog, [&] {
        if (l.currentItem())
            dialog.accept();
    });
    connect(&l, &QListWidget::itemActivated, &dialog, &QDialog::accept);
    q.setFocus();
    if (dialog.exec() && l.currentItem()) {
        auto action = commands.value(l.currentItem()->data(Qt::UserRole).toString());
        if (action && action->isEnabled())
            action->trigger();
    }
}
} // namespace studio
