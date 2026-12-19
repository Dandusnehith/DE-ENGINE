#include "canvas.h"
namespace studio {
QImage Canvas::capture() {
    auto& p = game ? game->project : project;
    QImage image(p.scene.width, p.scene.height, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    paint(painter, p, images, game, false, preview);
    return image;
}
void Canvas::frameSelection() {
    QRectF bounds;
    for (int i : selected)
        bounds = bounds.united(project.scene.entities.at(i).bounds());
    if (bounds.isEmpty() || game)
        return;
    fit();
    double base = scale();
    zoom = qBound(.15, qMin((width()-100.) / bounds.width(),
                            (height()-100.) / bounds.height()) / base, 20.);
    pan = QPointF(width()/2., height()/2.) - offset() - bounds.center()*scale();
    update();
}
double Canvas::scale() const {
    auto& s = project.scene;
    double border = game ? 0 : 48;
    return qMin((width() - border) / s.width, (height() - border) / s.height) * (game ? 1 : zoom);
}
QPointF Canvas::offset() const {
    auto& s = project.scene;
    return QPointF((width() - s.width * scale()) / 2, (height() - s.height * scale()) / 2) +
           (game ? QPointF() : pan);
}
void Canvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), game ? Qt::black : QColor("#111419"));
    auto& model = game ? game->project : project;
    auto& s = model.scene;
    double z = scale();
    p.translate(offset());
    p.scale(z, z);
    QRectF scene(0, 0, s.width, s.height);
    p.save();
    p.setClipRect(scene);
    try {
        draws = paint(p, model, images, game, debug, preview);
    } catch (std::exception& ex) {
        p.restore();
        p.resetTransform();
        p.setPen(QColor("#ff9387"));
        p.drawText(rect().adjusted(15, 15, -15, -15), Qt::TextWordWrap, ex.what());
        return;
    }
    p.restore();
    if (guides) {
        p.setPen(QPen(QColor("#e2bb73"), 0, Qt::DashLine));
        p.drawRect(scene.adjusted(s.width*.05, s.height*.05, -s.width*.05, -s.height*.05));
        p.drawRect(scene.adjusted(s.width*.1, s.height*.1, -s.width*.1, -s.height*.1));
    }
    if (rulers && !game) {
        QFont font("Consolas");
        font.setPixelSize(qMax(8, int(10/z)));
        p.setFont(font);
        p.setPen(QColor("#95a5b1"));
        int increment = 50;
        while (increment*z < 55)
            increment *= 2;
        for (int x = 0; x <= s.width; x += increment) {
            p.drawLine(QPointF(x, -5/z), QPointF(x, -11/z));
            p.drawText(QPointF(x+3/z, -6/z), QString::number(x));
        }
        for (int y = 0; y <= s.height; y += increment)
            p.drawText(QPointF(-34/z, y), QString::number(y));
    }
    if (game)
        return;
    if (grid || painting) {
        p.setPen(QPen(QColor(230, 237, 255, 54), 0));
        int inc = step;
        while (inc * z < 7)
            inc *= 2;
        for (int x = inc; x < s.width; x += inc)
            p.drawLine(x, 0, x, s.height);
        for (int y = inc; y < s.height; y += inc)
            p.drawLine(0, y, s.width, y);
    }
    p.setPen(QPen(QColor("#555f6d"), 0));
    p.drawRect(scene);
    for (int i : selected)
        if (i >= 0 && i < s.entities.size()) {
            auto& e = s.entities[i];
            p.save();
            p.translate(e.x, e.y);
            p.rotate(e.angle);
            QRectF r(-e.w / 2, -e.h / 2, e.w, e.h);
            p.setPen(QPen(QColor("#75ffe0"), 1.5 / z));
            p.drawRect(r);
            for (auto pt : {r.topLeft(), r.topRight(), r.bottomLeft(), r.bottomRight()})
                p.fillRect(QRectF(pt - QPointF(3, 3) / z, QSizeF(6, 6) / z), QColor("#bcfff1"));
            p.drawLine(QPointF(0, -e.h / 2), QPointF(0, -e.h / 2 - 15 / z));
            p.drawEllipse(QPointF(0, -e.h / 2 - 18 / z), 3 / z, 3 / z);
            p.restore();
        }
    if (marquee) {
        p.setPen(QPen(QColor("#70dfbc"), 0));
        p.setBrush(QColor(67, 213, 168, 35));
        p.drawRect(selection);
    }
}
void Canvas::wheelEvent(QWheelEvent* ev) {
    if (game)
        return;
    auto pt = local(ev->position());
    zoom = qBound(.15, zoom * std::pow(1.18, ev->angleDelta().y() / 120.), 20.);
    pan += ev->position() - offset() - pt * scale();
    update();
}
void Canvas::tile(QPointF pt, bool erase) {
    auto& s = project.scene;
    if (!QRectF(0, 0, s.width, s.height).contains(pt))
        return;
    double x = floor(pt.x() / step) * step + step * .5, y = floor(pt.y() / step) * step + step * .5;
    auto& es = s.entities;
    for (int i = 0; i < es.size(); ++i)
        if (es[i].tag == "Tile" && es[i].x == x && es[i].y == y && es[i].layer == layer) {
            if (erase)
                es.removeAt(i);
            else {
                es[i].sprite = brush;
                es[i].shape = solid ? "Box" : "None";
            }
            update();
            return;
        }
    if (erase)
        return;
    Entity e;
    e.name = QString("Tile %1:%2").arg(int(x / step)).arg(int(y / step));
    e.tag = "Tile";
    e.layer = layer;
    e.sprite = brush;
    e.x = x;
    e.y = y;
    e.w = e.h = step;
    e.shape = solid ? "Box" : "None";
    es.append(e);
    update();
}
void Canvas::mousePressEvent(QMouseEvent* ev) {
    down = ev->position();
    initial = local(down);
    if (game) {
        click = initial;
        return;
    }
    if (ev->button() == Qt::MiddleButton) {
        panning = true;
        origin = pan;
        setCursor(Qt::ClosedHandCursor);
        return;
    }
    if (painting) {
        checkpoint();
        selected.clear();
        dragging = true;
        tile(initial, ev->button() == Qt::RightButton);
        return;
    }
    if (ev->button() != Qt::LeftButton)
        return;
    auto& scene = project.scene;
    int hit = -1;
    handle = tool;
    auto order = drawOrder(scene);
    for (auto it = order.crbegin(); it != order.crend(); ++it) {
        auto& e = scene.entities[*it];
        if (!e.visible || e.locked)
            continue;
        auto pt = QTransform().rotate(-e.angle).map(initial - e.bounds().center());
        if (selected.contains(*it)) {
            if (QLineF(pt, QPointF(0, -e.h / 2 - 18 / scale())).length() * scale() < 7) {
                hit = *it;
                handle = 1;
                break;
            }
            if (qAbs(qAbs(pt.x()) - e.w / 2) * scale() < 6 && qAbs(qAbs(pt.y()) - e.h / 2) * scale() < 6) {
                hit = *it;
                handle = 2;
                break;
            }
        }
        if (qAbs(pt.x()) <= e.w / 2 && qAbs(pt.y()) <= e.h / 2) {
            hit = *it;
            break;
        }
    }
    bool multi = ev->modifiers().testFlag(Qt::ControlModifier);
    if (hit < 0) {
        if (!multi)
            selected.clear();
        marquee = true;
        selection = {initial, QSizeF()};
    } else {
        if (multi && selected.contains(hit))
            selected.removeAll(hit);
        else {
            if (!selected.contains(hit)) {
                if (!multi)
                    selected.clear();
                selected << hit;
            }
            before = scene.entities;
            dragging = true;
            origin = initial;
        }
    }
    selectedChanged();
    update();
}
void Canvas::mouseMoveEvent(QMouseEvent* ev) {
    if (game)
        return;
    auto pt = local(ev->position());
    status(QString("X  %1     Y  %2      /      %3%")
               .arg(qRound(pt.x()))
               .arg(qRound(pt.y()))
               .arg(qRound(100 * scale())));
    if (panning)
        pan = origin + ev->position() - down;
    else if (marquee)
        selection = QRectF(initial, pt).normalized();
    else if (dragging && painting)
        tile(pt, ev->buttons().testFlag(Qt::RightButton));
    else if (dragging) {
        if (origin == initial && pt != initial) {
            checkpoint();
            origin = QPointF(1e9, 1e9);
        }
        for (int i : selected) {
            auto& e = project.scene.entities[i];
            if (e.locked)
                continue;
            auto& old = before[i];
            auto d = pt - initial;
            auto round = [&](double v) { return snap ? double(qRound(v / step) * step) : v; };
            if (handle == 1) {
                auto c = old.bounds().center();
                double a = old.angle + QLineF(c, initial).angle() - QLineF(c, pt).angle();
                e.angle = snap ? qRound(a / 15) * 15 : a;
            } else if (handle == 2) {
                auto v = QTransform().rotate(-old.angle).map(pt - old.bounds().center());
                e.w = qBound(1., round(2 * qAbs(v.x())), 32768.);
                e.h = qBound(1., round(2 * qAbs(v.y())), 32768.);
            } else {
                e.x = round(old.x + d.x());
                e.y = round(old.y + d.y());
            }
        }
    } else
        return;
    update();
}
void Canvas::mouseReleaseEvent(QMouseEvent*) {
    if (marquee) {
        int i = 0;
        for (auto& e : project.scene.entities) {
            if (!e.locked && e.visible && selection.intersects(e.bounds()) && !selected.contains(i))
                selected << i;
            ++i;
        }
        selectedChanged();
    }
    if (dragging && (painting || origin != initial))
        changed();
    marquee = panning = dragging = false;
    unsetCursor();
    update();
}
void Canvas::keyPressEvent(QKeyEvent* e) {
    if (game) {
        for (auto key : keysFor(e->key()))
            keys.insert(key);
    } else
        QWidget::keyPressEvent(e);
}
void Canvas::keyReleaseEvent(QKeyEvent* e) {
    if (!e->isAutoRepeat())
        for (auto key : keysFor(e->key()))
            keys.remove(key);
}
} // namespace studio
