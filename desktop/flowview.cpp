#include "flowview.h"
#include "flowhelp.h"
namespace studio {
namespace {
QColor ink(QString type) {
    return type == "Exec" ? "#dbebee" : type == "Bool" ? "#ffa17c" : "#70dfc4";
}
QPointF location(const Node& n, int port) {
    switch (port) {
    case 0:
        return n.pos + QPointF(0, 48);
    case 1:
        return n.pos + QPointF(174, 48);
    case 2:
        return n.pos + QPointF(174, 74);
    case 3:
        return n.pos + QPointF(0, 75);
    default:
        return n.pos + QPointF(0, 100);
    }
}
void curve(QPainter& p, QPointF a, QPointF b, QColor color) {
    double d = qMax(42., qAbs(b.x() - a.x()) * .48);
    QPainterPath path(a);
    path.cubicTo(a + QPointF(d, 0), b - QPointF(d, 0), b);
    p.setPen(QPen(color, 2.2));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
}
} // namespace
QList<FlowView::Pin> FlowView::pins() const {
    QList<Pin> out;
    for (int i = 0; i < graph.nodes.size(); ++i) {
        auto& n = graph.nodes[i];
        auto t = library().value(n.op);
        auto pin = [&](int port, QString type, bool output) {
            out.append({i, port, type, location(n, port), output});
        };
        if (!t.event() && t.exec())
            pin(0, "Exec", false);
        pin(1, t.output, true);
        if (n.op == "Branch")
            pin(2, "Exec", true);
        if (!t.a.isEmpty())
            pin(3, t.a, false);
        if (!t.b.isEmpty())
            pin(4, t.b, false);
    }
    return out;
}
int FlowView::hit(QPointF pt) const {
    for (int i = graph.nodes.size() - 1; i >= 0; --i)
        if (QRectF(graph.nodes[i].pos, QSizeF(174, 118)).contains(pt))
            return i;
    return -1;
}
void FlowView::record() {
    undo.append(graph);
    if (undo.size() > 100)
        undo.removeFirst();
    redo.clear();
    modified();
}
void FlowView::history(bool forward) {
    auto& stack = forward ? redo : undo;
    if (stack.isEmpty())
        return;
    (forward ? undo : redo).append(graph);
    graph = stack.takeLast();
    selected = -1;
    active.reset();
    modified();
    update();
}
void FlowView::fit() {
    QRectF all;
    for (auto& n : graph.nodes)
        all |= QRectF(n.pos, QSizeF(174, 118));
    if (all.isEmpty())
        return;
    zoom = qBound(.2, qMin((width() - 56) / all.width(), (height() - 56) / all.height()), 1.25);
    pan = QPointF(width() / 2., height() / 2.) - all.center() * zoom;
    update();
}
void FlowView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor("#13161c"));
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#303541"), 1.5));
    double grain = 24 * zoom;
    while (grain < 10)
        grain *= 2;
    for (double x = fmod(pan.x(), grain); x < width(); x += grain)
        for (double y = fmod(pan.y(), grain); y < height(); y += grain)
            p.drawPoint(QPointF(x, y));
    if (graph.nodes.isEmpty()) {
        p.setPen(QColor("#acbac9"));
        p.drawText(rect(), Qt::AlignCenter, "Right-click to add a node");
    }
    p.translate(pan);
    p.scale(zoom, zoom);
    for (auto& n : std::as_const(graph.nodes)) {
        auto t = library().value(n.op);
        if (n.next >= 0)
            curve(p, location(n, 1), location(graph.nodes[n.next], 0), ink("Exec"));
        if (n.alt >= 0)
            curve(p, location(n, 2), location(graph.nodes[n.alt], 0), ink("Exec"));
        if (n.a >= 0)
            curve(p, location(graph.nodes[n.a], 1), location(n, 3), ink(t.a));
        if (n.b >= 0)
            curve(p, location(graph.nodes[n.b], 1), location(n, 4), ink(t.b));
    }
    if (active)
        curve(p, active->pos, cursor, ink(active->type));
    for (int i = 0; i < graph.nodes.size(); ++i) {
        auto& n = graph.nodes[i];
        auto t = library().value(n.op);
        p.save();
        p.translate(n.pos);
        auto tint = t.event() ? QColor("#bea2ff") : t.exec() ? QColor("#96b9fa") : ink(t.output);
        p.setBrush(QColor("#222730"));
        p.setPen(QPen(i == selected       ? QColor("#70edce")
                      : trace.contains(i) ? QColor("#ffcb75")
                                          : QColor("#414958"),
                      i == selected ? 2 : 1));
        p.drawRoundedRect(QRectF(0, 0, 174, 118), 6, 6);
        p.fillRect(QRectF(10, 31, 154, 1), QColor("#3a414c"));
        QFont f("Segoe UI");
        f.setPixelSize(14);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(tint);
        p.drawText(12, 21, n.op);
        if (n.breakpoint) {
            p.setBrush(QColor("#ff775f"));
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(160, 16), 5, 5);
        }
        f.setPixelSize(12);
        f.setWeight(QFont::Normal);
        p.setFont(f);
        p.setPen(QColor("#b8c2cc"));
        if (t.exec() && !t.event())
            p.drawText(12, 52, "In");
        p.drawText(QRectF(65, 37, 97, 22), Qt::AlignRight | Qt::AlignVCenter,
                   n.op == "Branch" ? "True"
                   : t.exec()       ? "Out"
                                    : t.output);
        if (n.op == "Branch")
            p.drawText(133, 78, "False");
        auto input = [&](QString type, QString name, int y, int connection, double value) {
            if (type.isEmpty())
                return;
            p.setPen(ink(type));
            p.drawText(12, y, name + "   " + (connection < 0 ? QString::number(value) : type));
        };
        input(t.a, "A", 79, n.a, n.va);
        input(t.b, "B", 104, n.b, n.vb);
        if (!t.field.isEmpty()) {
            p.setPen(QColor("#ffce87"));
            p.drawText(t.b.isEmpty() ? 12 : 91, 105,
                       p.fontMetrics().elidedText(n.param.isEmpty() ? t.field : n.param, Qt::ElideRight,
                                                  t.b.isEmpty() ? 148 : 75));
        }
        p.restore();
    }
    for (auto pin : pins()) {
        p.setPen(QPen(QColor("#15171c"), 2));
        p.setBrush(ink(pin.type));
        p.drawEllipse(pin.pos, 6, 6);
    }
}
void FlowView::disconnectPin(Pin pin) {
    record();
    auto& n = graph.nodes[pin.index];
    if (pin.port == 0) {
        for (auto& node : graph.nodes) {
            if (node.next == pin.index)
                node.next = -1;
            if (node.alt == pin.index)
                node.alt = -1;
        }
    }
    if (pin.port == 1) {
        n.next = -1;
        for (auto& node : graph.nodes) {
            if (node.a == pin.index)
                node.a = -1;
            if (node.b == pin.index)
                node.b = -1;
        }
    }
    if (pin.port == 2)
        n.alt = -1;
    if (pin.port == 3)
        n.a = -1;
    if (pin.port == 4)
        n.b = -1;
    update();
}
void FlowView::link(Pin a, Pin b) {
    if (!a.output)
        std::swap(a, b);
    require(a.output && !b.output && a.type == b.type, "Connect an output to an input of the same type.");
    auto candidate = graph;
    if (a.type == "Exec")
        (a.port == 1 ? candidate.nodes[a.index].next : candidate.nodes[a.index].alt) = b.index;
    else
        (b.port == 3 ? candidate.nodes[b.index].a : candidate.nodes[b.index].b) = a.index;
    candidate.validate();
    record();
    graph = candidate;
}
void FlowView::mousePressEvent(QMouseEvent* ev) {
    down = ev->position();
    auto pt = world(down);
    if (ev->button() == Qt::MiddleButton) {
        base = pan;
        panning = true;
        return;
    }
    for (auto pin : pins())
        if (QLineF(pin.pos, pt).length() < 10 / zoom) {
            if (ev->button() == Qt::RightButton) {
                disconnectPin(pin);
                active.reset();
                return;
            }
            if (active) {
                auto other = *active;
                active.reset();
                attempt([&] { link(other, pin); });
            } else
                active = pin;
            update();
            return;
        }
    active.reset();
    selected = hit(pt);
    if (ev->button() == Qt::RightButton) {
        if (selected < 0)
            add(pt);
        else {
            QMenu menu;
            menu.addAction("Edit values", [this] { edit(selected); });
            menu.addAction("Toggle breakpoint", [this] { toggle(); });
            menu.addAction("Duplicate", [this] { duplicate(); });
            menu.addAction("Delete", [this] { erase(); });
            menu.exec(ev->globalPosition().toPoint());
        }
    } else if (selected >= 0) {
        base = graph.nodes[selected].pos;
        dragging = true;
    } else {
        base = pan;
        panning = true;
    }
    update();
}
void FlowView::mouseMoveEvent(QMouseEvent* ev) {
    cursor = world(ev->position());
    if (panning)
        pan = base + ev->position() - down;
    if (dragging && selected >= 0) {
        if (graph.nodes.at(selected).pos == base)
            record();
        graph.nodes[selected].pos = base + (ev->position() - down) / zoom;
    }
    if (active || panning || dragging)
        update();
}
void FlowView::wheelEvent(QWheelEvent* ev) {
    auto pt = world(ev->position());
    zoom = qBound(.2, zoom * pow(1.15, ev->angleDelta().y() / 120.), 2.5);
    pan = ev->position() - pt * zoom;
    update();
}
void FlowView::mouseDoubleClickEvent(QMouseEvent* ev) {
    dragging = false;
    auto i = hit(world(ev->position()));
    if (i >= 0)
        edit(i);
}
void FlowView::edit(int i) {
    Node n = graph.nodes[i];
    auto t = library().value(n.op);
    QDialog d(this);
    d.setWindowTitle(n.op);
    QFormLayout form(&d);
    d.setMinimumWidth(330);
    auto explanation = label(flowHelp(n.op));
    explanation->setWordWrap(true);
    form.addRow(explanation);
    QLineEdit field(n.param);
    if (!t.field.isEmpty())
        form.addRow(t.field, &field);
    QDoubleSpinBox a, b;
    auto setup = [&](auto& box, QString type, double value, QString name) {
        if (type.isEmpty())
            return;
        box.setRange(type == "Bool" ? 0 : -1e6, type == "Bool" ? 1 : 1e6);
        box.setDecimals(type == "Bool" ? 0 : 4);
        box.setValue(value);
        form.addRow(name + " · " + type, &box);
    };
    setup(a, t.a, n.va, "A");
    setup(b, t.b, n.vb, "B");
    a.setEnabled(n.a < 0);
    b.setEnabled(n.b < 0);
    if (n.a >= 0 || n.b >= 0)
        form.addRow(label("Connected inputs use their wire, not the constant shown here."));
    QCheckBox bp("Pause after this tick");
    bp.setChecked(n.breakpoint);
    form.addRow(&bp);
    auto ok = button("Apply", 0, true);
    form.addRow(ok);
    connect(ok, &QPushButton::clicked, &d, &QDialog::accept);
    if (d.exec()) {
        record();
        n.param = field.text();
        n.va = a.value();
        n.vb = b.value();
        n.breakpoint = bp.isChecked();
        graph.nodes[i] = n;
        update();
    }
}
void FlowView::erase() {
    if (selected < 0)
        return;
    record();
    graph.nodes.removeAt(selected);
    for (auto& n : graph.nodes)
        for (auto field : {&n.next, &n.alt, &n.a, &n.b}) {
            if (*field == selected)
                *field = -1;
            else if (*field > selected)
                --*field;
        }
    selected = -1;
    active.reset();
    trace.clear();
    update();
}
void FlowView::toggle() {
    if (selected >= 0) {
        record();
        graph.nodes[selected].breakpoint = !graph.nodes[selected].breakpoint;
        update();
    }
}
void FlowView::duplicate() {
    if (selected < 0)
        return;
    record();
    auto n = graph.nodes[selected];
    n.pos += QPointF(20, 132);
    n.next = n.alt = -1;
    graph.nodes << n;
    selected = graph.nodes.size() - 1;
    update();
}
void FlowView::add(QPointF point) {
    QDialog dialog(this);
    dialog.setWindowTitle("DE Visual Flow   /   Add node");
    dialog.setObjectName("FlowNodeBrowser");
    dialog.resize(560, 640);
    QVBoxLayout layout(&dialog);
    QLineEdit query;
    query.setObjectName("FlowNodeSearch");
    query.setAccessibleName("Search nodes by purpose");
    query.setPlaceholderText("Search a purpose: move, jump, score, key…");
    layout.addWidget(&query);
    QComboBox category;
    category.setObjectName("FlowNodeCategory");
    category.addItem("All categories");
    QStringList groups;
    for (auto type : library())
        if (!groups.contains(type.group)) groups.append(type.group);
    groups.sort();
    category.addItems(groups);
    layout.addWidget(&category);
    QListWidget list;
    list.setObjectName("FlowNodeResults");
    layout.addWidget(&list);
    QLabel description;
    description.setWordWrap(true);
    description.setMinimumHeight(90);
    layout.addWidget(&description);
    QPushButton insert("Add selected node");
    layout.addWidget(&insert);
    for (auto it = library().cbegin(); it != library().cend(); ++it) {
        auto item = new QListWidgetItem(it->group + "    /    " + it.key(), &list);
        item->setData(Qt::UserRole, it.key());
    }
    list.sortItems();
    list.setCurrentRow(0);
    auto filter = [&] {
        list.setCurrentRow(-1);
        for (int i = 0; i < list.count(); ++i) {
            auto item = list.item(i);
            auto op = item->data(Qt::UserRole).toString();
            auto text = item->text() + " " + flowHelp(op);
            bool matches = true;
            for (auto word : query.text().simplified().split(' ', Qt::SkipEmptyParts))
                matches = matches && text.contains(word, Qt::CaseInsensitive);
            item->setHidden(!matches || (category.currentIndex() > 0 && library()[op].group != category.currentText()));
            if (!item->isHidden() && !list.currentItem())
                list.setCurrentRow(i);
        }
        insert.setEnabled(list.currentItem() != nullptr);
        if (!list.currentItem()) description.setText("No matching nodes. Try a shorter search or All categories.");
    };
    connect(&query, &QLineEdit::textChanged, &dialog, filter);
    connect(&category, &QComboBox::currentIndexChanged, &dialog, filter);
    connect(&list, &QListWidget::currentItemChanged, &dialog, [&](QListWidgetItem* item) {
        if (item) description.setText(flowHelp(item->data(Qt::UserRole).toString()));
    });
    filter();
    query.setFocus();
    auto accept = [&] { if (list.currentItem()) dialog.accept(); };
    connect(&insert, &QPushButton::clicked, &dialog, accept);
    connect(&query, &QLineEdit::returnPressed, &dialog, accept);
    connect(&list, &QListWidget::itemActivated, &dialog, &QDialog::accept);
    if (dialog.exec() && list.currentItem()) {
        record();
        Node n;
        n.op = list.currentItem()->data(Qt::UserRole).toString();
        n.pos = point.isNull() ? world(rect().center()) - QPointF(87, 59) : point;
        graph.nodes.append(n);
        selected = graph.nodes.size() - 1;
        update();
    }
}
void FlowView::recipes() {
    QDialog dialog(this);
    dialog.setObjectName("FlowRecipes");
    dialog.setWindowTitle("Start with a working behavior");
    QVBoxLayout layout(&dialog);
    QComboBox choice;
    choice.setObjectName("FlowRecipeChoice");
    choice.addItems({"Move left and right", "Platformer movement and jump", "Collect an item for points"});
    layout.addWidget(&choice);
    QLabel help;
    help.setWordWrap(true);
    help.setMinimumWidth(440);
    layout.addWidget(&help);
    auto explain = [&] {
        help.setText(choice.currentIndex() == 2
            ? "Attach this graph to the collectible. Set its Collider to Box or Circle and enable Sensor. Give the player the tag Player. Touching the item adds one point and removes the item."
            : "Attach this graph to your player. Set Rigidbody to Dynamic and Collider to Box. Left/Right arrows move. The jump recipe also uses Space and requires a solid floor. Double-click Multiply to change speed (B). Negative Y moves upward.");
    };
    connect(&choice, &QComboBox::currentIndexChanged, &dialog, explain);
    explain();
    QLabel warning("This replaces the current graph. Undo restores it. No scene settings are changed automatically.");
    warning.setWordWrap(true);
    layout.addWidget(&warning);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Ok)->setText("Use this behavior");
    layout.addWidget(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec()) {
        auto candidate = flowRecipe(choice.currentIndex());
        record();
        graph = candidate;
        active.reset();
        selected = -1;
        trace.clear();
        fit();
    }
}
} // namespace studio
