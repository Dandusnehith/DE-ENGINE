#include "studio.h"
using namespace studio;
class Hub : public QMainWindow {
    QSettings prefs;
    QStringList recent = prefs.value("projects").toStringList();
    QTreeWidget* table = new QTreeWidget;
    QLineEdit* search = new QLineEdit;
    QWidget* empty = new QWidget;
    QString editor = home() + "/DOT ENGINE EDITOR.exe";
    QString base() const {
        return prefs
            .value("base",
                   QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/DOT Projects")
            .toString();
    }
    void refresh() {
        table->clear();
        for (auto& file : recent) {
            QFileInfo fi(file);
            if (!file.contains(search->text(), Qt::CaseInsensitive))
                continue;
            auto item = new QTreeWidgetItem(
                table, {fi.completeBaseName(), QDir::toNativeSeparators(fi.absolutePath()),
                        fi.exists() ? QFileInfo(fi.absolutePath() + "/Scenes/Main.dotScene")
                                          .lastModified()
                                          .toString("dd MMM yyyy  HH:mm")
                                    : "Missing"});
            item->setData(0, Qt::UserRole, file);
            item->setSizeHint(0, QSize(160, 42));
            item->setIcon(0, glyph(0xe8b7, "#6ddbb9"));
        }
        empty->setVisible(recent.isEmpty());
        table->setVisible(!recent.isEmpty());
        search->setVisible(!recent.isEmpty());
    }
    void remember(QString file) {
        recent.removeAll(file);
        recent.prepend(file);
        prefs.setValue("projects", recent);
        refresh();
    }
    void open(QString file) {
        if (file.isEmpty())
            return;
        attempt([&] {
            auto project = Project::open(file);
            project.index();
            require(QFileInfo(editor).isFile(), "Editor missing: " + editor);
            qint64 pid = 0;
            require(QProcess::startDetached(editor, {project.file}, home(), &pid), "Editor launch failed");
            log("Editor " + QString::number(pid) + "  " + project.file);
            remember(project.file);
            statusBar()->showMessage("Opened " + project.name, 4000);
        });
    }
    void create(int mode = 0) {
        QDialog dialog(this);
        dialog.setWindowTitle("New project");
        dialog.setMinimumWidth(510);
        QVBoxLayout v(&dialog);
        v.setContentsMargins(24, 22, 24, 22);
        v.setSpacing(16);
        auto title = label("Create a project", "font-size:21px;font-weight:600");
        v.addWidget(title);
        auto preview = new QLabel;
        preview->setFixedSize(462, 132);
        v.addWidget(preview);
        auto form = new QFormLayout;
        v.addLayout(form);
        form->setSpacing(12);
        auto name = new QLineEdit("Sunfall Relay");
        name->setObjectName("name");
        name->selectAll();
        auto tmpl = new QComboBox;
        tmpl->addItems({"Platformer   /   DE Visual Flow", "Platformer   /   Lua", "Empty scene"});
        tmpl->setCurrentIndex(mode);
        auto res = new QComboBox;
        res->addItems({"1280 × 720", "1920 × 1080", "960 × 540", "640 × 360"});
        auto path = new QLineEdit(base());
        auto pick = button("", 0xe838);
        auto row = new QHBoxLayout;
        row->addWidget(path);
        row->addWidget(pick);
        form->addRow("Name", name);
        form->addRow("Template", tmpl);
        form->addRow("Game window", res);
        form->addRow("Location", row);
        auto hint = label("", "color:#91a2b0");
        v.addWidget(hint);
        auto update = [=] {
            bool blank = tmpl->currentIndex() == 2;
            preview->setVisible(!blank);
            preview->setPixmap(QPixmap(resources() + "/Templates/Platformer/Assets/Relay Valley.png")
                                   .scaledToWidth(462, Qt::FastTransformation)
                                   .copy(0, 49, 462, 132));
            hint->setText(blank ? "640 × 360 canvas  /  No entities"
                                : "Collect all four cells. Move with A / D and jump with Space.");
        };
        update();
        connect(tmpl, &QComboBox::currentIndexChanged, &dialog, update);
        connect(pick, &QPushButton::clicked, &dialog, [&] {
            auto dir = QFileDialog::getExistingDirectory(&dialog, "Projects folder", path->text());
            if (!dir.isEmpty())
                path->setText(dir);
        });
        auto actions = new QHBoxLayout;
        v.addLayout(actions);
        actions->addStretch();
        auto cancel = button("Cancel"), go = button("Create and open", 0xe710, true);
        actions->addWidget(cancel);
        actions->addWidget(go);
        go->setDefault(true);
        connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
        connect(go, &QPushButton::clicked, &dialog, [&] {
            attempt([&] {
                auto dims = res->currentText().split(" × ");
                auto dir = path->text();
                require(QDir::isAbsolutePath(dir), "Use an absolute project directory");
                auto project = Project::create(
                    dir, name->text().trimmed(), {dims[0].toInt(), dims[1].toInt()},
                    tmpl->currentIndex() == 2 ? QString() : resources() + "/Templates/Platformer");
                if (tmpl->currentIndex() == 1)
                    useLua(project);
                prefs.setValue("base", dir);
                remember(project.file);
                dialog.accept();
                open(project.file);
            });
        });
        dialog.exec();
    }
    void menu(QPoint pt) {
        auto item = table->itemAt(pt);
        if (!item)
            return;
        auto file = item->data(0, Qt::UserRole).toString();
        QMenu m;
        auto launch = m.addAction("Open in Editor");
        auto reveal = m.addAction("Reveal folder");
        auto backup = m.addAction("Back up to…");
        auto duplicate = m.addAction("Duplicate project…");
        m.addSeparator();
        auto remove = m.addAction("Forget from list");
        auto chosen = m.exec(table->viewport()->mapToGlobal(pt));
        if (!chosen)
            return;
        if (chosen == launch)
            open(file);
        else if (chosen == remove) {
            recent.removeAll(file);
            prefs.setValue("projects", recent);
            refresh();
        } else if (chosen == reveal)
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(file).absolutePath()));
        else
            attempt([&] {
                auto p = Project::open(file);
                bool arch = chosen == backup;
                auto dir = QFileDialog::getExistingDirectory(this, "Choose destination", base());
                if (dir.isEmpty())
                    return;
                auto name = arch ? p.name + " " + QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss")
                                 : QInputDialog::getText(this, "Duplicate", "New project name",
                                                         QLineEdit::Normal, p.name + " Copy");
                if (name.isEmpty())
                    return;
                require(!QFileInfo(dir).canonicalFilePath().startsWith(
                            QFileInfo(p.root).canonicalFilePath() + "/", Qt::CaseInsensitive) &&
                            QFileInfo(dir) != QFileInfo(p.root),
                        "Choose a destination outside the project.");
                auto copy = Project::create(dir, name, p.resolution);
                for (auto& folder : {"Assets", "Scripts", "VisualScripts", "Animations", "Prefabs", "UI"})
                    if (QDir(p.path(folder)).exists())
                        copyTree(p.path(folder), copy.path(folder));
                copy.assets = p.assets;
                copy.scene = p.scene;
                copy.saveScene();
                copy.saveIndex();
                copy.validate();
                if (!arch)
                    remember(copy.file);
                statusBar()->showMessage("Copied to " + copy.root, 8000);
            });
    }

  public:
    Hub() {
        resize(1050, 666);
        setMinimumSize(840, 540);
        setWindowTitle("DOT ENGINE HUB");
        auto host = new QWidget;
        setCentralWidget(host);
        auto shell = new QHBoxLayout(host);
        shell->setSpacing(0);
        shell->setContentsMargins(0, 0, 0, 0);
        auto side = new QWidget;
        side->setFixedWidth(208);
        side->setBackgroundRole(QPalette::Base);
        side->setAutoFillBackground(true);
        shell->addWidget(side);
        auto rail = new QVBoxLayout(side);
        rail->setContentsMargins(15, 24, 15, 18);
        rail->setSpacing(5);
        auto brand = new QHBoxLayout;
        auto mark = new QLabel;
        mark->setPixmap(windowIcon().pixmap(38, 38));
        brand->addWidget(mark);
        brand->addWidget(label("DOT ENGINE", "font-size:17px;font-weight:700;letter-spacing:1px;"), 1);
        rail->addLayout(brand);
        rail->addSpacing(35);
        auto nav = [&](QString text, ushort icon, auto fn) {
            auto b = button("   " + text, icon);
            b->setObjectName("rail");
            rail->addWidget(b);
            connect(b, &QPushButton::clicked, this, fn);
            return b;
        };
        auto projects = nav("Projects", 0xe8f1, [this] { search->setFocus(); });
        projects->setCheckable(true);
        projects->setChecked(true);
        connect(projects, &QPushButton::clicked, this, [projects] { projects->setChecked(true); });
        nav("Templates", 0xe80a, [this] { create(); });
        nav("User manual", 0xe8f1, manual);
        rail->addStretch();
        nav("Switch theme", 0xe793, toggleTheme);
        nav("Installation", 0xe946, [this] {
            QStringList info;
            for (auto& f : {"DOT ENGINE EDITOR.exe", "SDL3.dll",
                            "Resources/Templates/Platformer/Settings/assets.json", "Player/Player.exe"})
                info << QString(QFileInfo::exists(home() + "/" + f) ? "Installed   " : "Missing   ") + f;
            QMessageBox::information(this, "DOT ENGINE   /   0.1.0",
                                     home() + "\n\n" + info.join('\n') +
                                         "\n\nDandusnehith   ·   DS_DEX_DEV Studios");
        });
        rail->addSpacing(10);
        rail->addWidget(label("    HUB   /   0.1.0    •    x64", "color:#8593a6;font-size:12px"));
        auto body = new QVBoxLayout;
        shell->addLayout(body, 1);
        body->setContentsMargins(30, 32, 30, 24);
        body->setSpacing(22);
        auto top = new QHBoxLayout;
        body->addLayout(top);
        top->addWidget(label("Projects", "font-size:26px;font-weight:600"), 1);
        auto add = button("Open project", 0xe838), make = button("New project", 0xe710, true);
        top->addWidget(add);
        top->addWidget(make);
        connect(make, &QPushButton::clicked, this, [this] { create(); });
        connect(add, &QPushButton::clicked, this, [this] {
            open(QFileDialog::getOpenFileName(this, "Open project", base(), "DOT Project (*.dotproj)"));
        });
        search->setPlaceholderText("Search recent projects and folders");
        search->setClearButtonEnabled(true);
        body->addWidget(search);
        connect(search, &QLineEdit::textChanged, this, [this] { refresh(); });
        table->setHeaderLabels({"Project", "Location", "Last edit"});
        table->setRootIsDecorated(false);
        table->setUniformRowHeights(true);
        table->header()->setStretchLastSection(false);
        table->header()->setSectionResizeMode(1, QHeaderView::Stretch);
        table->setColumnWidth(0, 185);
        table->setColumnWidth(2, 164);
        table->header()->setDefaultAlignment(Qt::AlignLeft);
        table->setSortingEnabled(true);
        table->sortByColumn(-1, Qt::AscendingOrder);
        table->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(table, &QTreeWidget::customContextMenuRequested, this, &Hub::menu);
        connect(table, &QTreeWidget::itemActivated, this,
                [this](auto it) { open(it->data(0, Qt::UserRole).toString()); });
        body->addWidget(table, 1);
        auto start = new QVBoxLayout(empty);
        start->setContentsMargins(0, 5, 0, 0);
        start->setSpacing(14);
        start->addWidget(label("START FROM A TEMPLATE",
                               "font-weight:600;font-size:11px;letter-spacing:1.5px;color:#93a2b3"));
        auto cover = new QLabel;
        cover->setPixmap(
            QPixmap(resources() + "/Templates/Platformer/Assets/Relay Valley.png").copy(0, 44, 640, 224));
        cover->setScaledContents(true);
        cover->setMaximumHeight(240);
        cover->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
        start->addWidget(cover);
        start->addWidget(label("Sunfall Relay", "font-size:22px;font-weight:600"));
        start->addWidget(
            label("Platformer    /    640 × 360    /    Physics, animated pickups and a score HUD",
                  "color:#93a2b3"));
        auto choices = new QHBoxLayout;
        start->addLayout(choices);
        for (int i = 0; i < 3; i++) {
            auto b = button(QStringList{"Use Visual Flow", "Use Lua", "Empty scene"}[i], 0, i == 0);
            choices->addWidget(b);
            connect(b, &QPushButton::clicked, this, [=, this] { create(i); });
        }
        choices->addStretch();
        start->addStretch();
        body->addWidget(empty, 1);
        refresh();
    }
};
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    init("DOT ENGINE HUB");
    Hub h;
    h.show();
    return app.exec();
}
