#pragma once
#include "canvas.h"
#include "code.h"
#include "flowview.h"
namespace studio {
class Editor : public QMainWindow {
    Project project;
    Canvas* canvas;
    QTabWidget* tabs = new QTabWidget;
    QTreeWidget* tree = new QTreeWidget;
    QListWidget* files = new QListWidget;
    QScrollArea* inspector = new QScrollArea;
    QPlainTextEdit* console = new QPlainTextEdit;
    QPlainTextEdit* inspect = new QPlainTextEdit;
    QLabel* stats = label("");
    QLabel* position = label("");
    QLineEdit* filter = new QLineEdit;
    QLineEdit* fileFilter = new QLineEdit;
    QComboBox* fileType = new QComboBox;
    QToolBar *tools, *flowTools, *tileTools;
    QComboBox* palette = new QComboBox;
    QComboBox* workspacePicker = new QComboBox;
    QMap<QString, FlowView*> graphs;
    QMap<QString, Code*> codes;
    QMap<QString, QDockWidget*> docks;
    QMap<QString, QAction*> commands;
    struct Revision {
        Scene scene;
        QList<int> selection;
    };
    QList<Revision> undo, redo;
    QSet<QString> dirty;
    QTimer clock;
    QElapsedTimer elapsed;
    double accumulator = 0;
    std::unique_ptr<World> world;
    Audio audio;
    bool paused = false, animation = false;
    QString workspace = "General";
    QListWidget* timeline = new QListWidget;
    QSlider* scrub = new QSlider(Qt::Horizontal);
    QByteArray layoutDefault;
    QByteArray focusLayout;
    QPlainTextEdit* workshopReport = new QPlainTextEdit;
    QPlainTextEdit* watch = new QPlainTextEdit;
    bool slow = false, previewMuted = false, recording = false;
    QJsonArray recordingFrames;
    void setupWorkshop();
    void workshop(QString);
    void report(QString, QString);
    void closeEvent(QCloseEvent*) override;
    void panel(QString, QWidget*, Qt::DockWidgetArea);
    void buildUi();
    void setupCommands();
    void setupTimeline();
    void updateTimeline();
    void changeWorkspace(QString);
    void logLine(QString);
    void refresh();
    void selection();
    void properties();
    void batchProperties(QWidget* host, QVBoxLayout* body);
    void assets();
    void filterAssets();
    void filterHierarchy();
    void importFile(QString path = {});
    void openAsset(QString key);
    void newAsset(bool flow);
    void renameAsset();
    void mark(QString key = "scene");
    void checkpoint();
    void history(bool);
    void addEntity(Entity);
    void remove(bool duplicate);
    void tick();
    void play();
    void pause();
    void stop();
    void step();
    bool save();
    void build();
    void commandPalette();
    void prefab();
    void pixels(bool existing);
    FlowView* graph() const { return dynamic_cast<FlowView*>(tabs->currentWidget()); }
    Code* code() const { return dynamic_cast<Code*>(tabs->currentWidget()); }
    int current() const { return canvas->selected.isEmpty() ? -1 : canvas->selected.last(); }

  public:
    explicit Editor(Project);
};
} // namespace studio
