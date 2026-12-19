#pragma once
#include "studio.h"
#include "world.h"
namespace studio {
class Canvas : public QWidget {
    QPointF pan, down, initial, origin;
    QList<Entity> before;
    bool panning = false, dragging = false, marquee = false;
    QRectF selection;
    int handle = -1;
    double scale() const;
    QPointF offset() const;
    QPointF local(QPointF p) const { return (p - offset()) / scale(); }
    void paintEvent(QPaintEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void keyReleaseEvent(QKeyEvent*) override;
    void focusOutEvent(QFocusEvent*) override { keys.clear(); }
    void tile(QPointF, bool);

  public:
    Project& project;
    World* game = nullptr;
    Images images;
    QList<int> selected;
    QSet<QString> keys;
    std::optional<QPointF> click;
    std::function<void()> changed, checkpoint, selectedChanged;
    std::function<void(QString)> status;
    bool grid = false, snap = false, debug = false, painting = false;
    bool guides = false, rulers = false;
    int step = 16, tool = 0, layer = 0, draws = 0;
    QString brush;
    bool solid = false;
    double zoom = 1, preview = 0;
    explicit Canvas(Project& p) : project(p) {
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
        setMinimumSize(260, 180);
    }
    void fit() {
        zoom = 1;
        pan = {};
        update();
    }
    void frameSelection();
    QImage capture();
};
} // namespace studio
