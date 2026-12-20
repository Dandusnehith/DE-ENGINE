#pragma once
#include "behavior.h"
#include "studio.h"
namespace studio {
class FlowView : public QWidget {
    struct Pin {
        int index, port;
        QString type;
        QPointF pos;
        bool output;
    };
    QList<Pin> pins() const;
    std::optional<Pin> active;
    QPointF pan{32, 52}, cursor, down, base;
    double zoom = .75;
    int selected = -1;
    bool dragging = false, panning = false;
    QList<Graph> undo, redo;
    void record();
    QPointF world(QPointF p) const { return (p - pan) / zoom; }
    int hit(QPointF pt) const;
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override { dragging = panning = false; }
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void link(Pin, Pin);
    void edit(int);
    void disconnectPin(Pin);

  public:
    Graph graph;
    QList<int> trace;
    std::function<void()> modified;
    explicit FlowView(Graph g) : graph(std::move(g)) {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
    }
    QPoint viewportPoint(QPointF pos) const { return (pan + pos * zoom).toPoint(); }
    void history(bool forward);
    void erase();
    void duplicate();
    void add(QPointF point = {});
    void recipes();
    void toggle();
    void fit();
};
} // namespace studio
