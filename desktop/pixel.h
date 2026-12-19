#pragma once
#include "studio.h"
namespace studio {
class PixelCanvas : public QWidget {
    struct Layer {
        QString name;
        QImage image;
        bool visible = true;
    };
    struct Snapshot {
        QList<Layer> layers;
        int current;
    };
    QList<Layer> layers;
    QList<Snapshot> undo, redo;
    int current = 0;
    QPoint start, previous;
    QImage initial;
    bool drawing = false;
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override { drawing = false; }
    void trace(QPoint);
    void record();

  public:
    int zoom = 12, tool = 0;
    QColor color = "#65dfbc";
    std::function<void()> changed;
    explicit PixelCanvas(QImage);
    QImage compose() const;
    void history(bool);
    void addLayer();
    void select(int row);
    void toggle(int row);
    void resizeCanvas();
    void populate(QListWidget*);
};
bool editPixels(QWidget* parent, QImage& image);
} // namespace studio
