#include "pixel.h"
namespace studio {
PixelCanvas::PixelCanvas(QImage image) {
    layers.append({"Base", image.convertToFormat(QImage::Format_ARGB32)});
    zoom = qBound(1, 480 / qMax(image.width(), image.height()), 24);
    resizeCanvas();
    setCursor(Qt::CrossCursor);
}
void PixelCanvas::resizeCanvas() {
    setFixedSize(layers[0].image.size() * zoom);
    update();
}
QImage PixelCanvas::compose() const {
    QImage result(layers[0].image.size(), QImage::Format_ARGB32);
    result.fill(Qt::transparent);
    QPainter p(&result);
    for (auto& layer : layers)
        if (layer.visible)
            p.drawImage(0, 0, layer.image);
    return result;
}
void PixelCanvas::paintEvent(QPaintEvent* ev) {
    QPainter p(this);
    auto clip = ev->rect();
    for (int y = clip.top() / 12 * 12; y <= clip.bottom(); y += 12)
        for (int x = clip.left() / 12 * 12; x <= clip.right(); x += 12)
            p.fillRect(x, y, 12, 12, QColor(((x / 12 + y / 12) % 2) ? "#353942" : "#414650"));
    p.drawImage(rect(), compose());
    if (zoom >= 9) {
        p.setPen(QColor(0, 0, 0, 55));
        for (int x = 0; x < width(); x += zoom)
            p.drawLine(x, 0, x, height());
        for (int y = 0; y < height(); y += zoom)
            p.drawLine(0, y, width(), y);
    }
}
void PixelCanvas::record() {
    undo.append(Snapshot{layers, current});
    if (undo.size() > 48)
        undo.removeFirst();
    redo.clear();
}
void PixelCanvas::history(bool forward) {
    auto& from = forward ? redo : undo;
    if (from.isEmpty())
        return;
    (forward ? undo : redo).append(Snapshot{layers, current});
    auto snapshot = from.takeLast();
    layers = snapshot.layers;
    current = snapshot.current;
    changed();
    update();
}
void PixelCanvas::addLayer() {
    record();
    QImage image(layers[0].image.size(), QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    current = layers.size();
    layers.append({"Layer " + QString::number(current), image});
    changed();
    update();
}
void PixelCanvas::populate(QListWidget* list) {
    QSignalBlocker guard(list);
    list->clear();
    for (auto& layer : layers) {
        auto item = new QListWidgetItem(layer.name, list);
        item->setCheckState(layer.visible ? Qt::Checked : Qt::Unchecked);
    }
    list->setCurrentRow(current);
}
void PixelCanvas::select(int row) {
    if (row >= 0)
        current = row;
}
void PixelCanvas::toggle(int row) {
    if (row < 0)
        return;
    record();
    layers[row].visible = !layers[row].visible;
    update();
}
void PixelCanvas::mousePressEvent(QMouseEvent* ev) {
    start = previous = QPoint(ev->pos().x() / zoom, ev->pos().y() / zoom);
    if (ev->button() == Qt::RightButton || tool == 6) {
        color = compose().pixelColor(start);
        changed();
        return;
    }
    if (!layers[current].visible)
        return;
    record();
    auto& img = layers[current].image;
    if (tool == 2) {
        auto src = img.pixel(start), dest = color.rgba();
        if (src == dest)
            return;
        QList<QPoint> queue{start};
        while (!queue.isEmpty()) {
            auto pos = queue.takeLast();
            if (!img.valid(pos) || img.pixel(pos) != src)
                continue;
            img.setPixel(pos, dest);
            for (auto delta : {QPoint(-1, 0), QPoint(1, 0), QPoint(0, 1), QPoint(0, -1)})
                queue.append(pos + delta);
        }
        update();
        return;
    }
    initial = img;
    drawing = true;
    trace(start);
}
void PixelCanvas::trace(QPoint target) {
    auto& img = layers[current].image;
    if (tool >= 3)
        img = initial;
    QPainter p(&img);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.setPen(tool == 1 ? QColor(Qt::transparent) : color);
    auto r = QRect(start, target).normalized().adjusted(0, 0, -1, -1);
    if (tool == 4)
        p.drawRect(r);
    else if (tool == 5)
        p.drawEllipse(r);
    else {
        auto anchor = tool == 3 ? start : previous;
        if (anchor == target)
            p.drawPoint(target);
        else
            p.drawLine(anchor, target);
    }
    previous = target;
    update();
}
void PixelCanvas::mouseMoveEvent(QMouseEvent* ev) {
    if (drawing)
        trace(
            {qBound(0, ev->pos().x(), width() - 1) / zoom, qBound(0, ev->pos().y(), height() - 1) / zoom});
}
bool editPixels(QWidget* parent, QImage& image) {
    require(!image.isNull() && image.width() <= 1024 && image.height() <= 1024,
            "Pixel editor supports images up to 1024 × 1024.");
    QDialog dialog(parent);
    dialog.resize(910, 640);
    dialog.setWindowTitle("Pixel Studio   /   " + QString::number(image.width()) + " × " +
                          QString::number(image.height()));
    auto canvas = new PixelCanvas(image);
    QVBoxLayout layout(&dialog);
    auto row = new QHBoxLayout;
    layout.addLayout(row);
    auto group = new QButtonGroup(&dialog);
    int i = 0;
    for (QString name : {"Pencil", "Eraser", "Fill", "Line", "Rectangle", "Ellipse", "Sampler"}) {
        auto b = button(name);
        b->setCheckable(true);
        group->addButton(b, i++);
        row->addWidget(b);
        if (i == 1)
            b->setChecked(true);
    }
    QObject::connect(group, &QButtonGroup::idClicked, &dialog, [=](int tool) { canvas->tool = tool; });
    auto undo = button("", 0xe7a7), redo = button("", 0xe7a6);
    row->addWidget(undo);
    row->addWidget(redo);
    undo->setShortcut(QKeySequence::Undo);
    redo->setShortcut(QKeySequence::Redo);
    QObject::connect(undo, &QPushButton::clicked, &dialog, [=] { canvas->history(false); });
    QObject::connect(redo, &QPushButton::clicked, &dialog, [=] { canvas->history(true); });
    auto middle = new QHBoxLayout;
    layout.addLayout(middle, 1);
    auto view = new QScrollArea;
    view->setAlignment(Qt::AlignCenter);
    view->setWidget(canvas);
    middle->addWidget(view, 1);
    auto side = new QVBoxLayout;
    middle->addLayout(side);
    auto color = button("Color…");
    side->addWidget(color);
    auto layers = new QListWidget;
    layers->setFixedWidth(165);
    side->addWidget(label("Layers   /   base first"));
    side->addWidget(layers);
    auto add = button("Add layer", 0xe710);
    side->addWidget(add);
    auto zoom = new QSpinBox;
    zoom->setSuffix(" ×");
    zoom->setRange(1, 48);
    zoom->setValue(canvas->zoom);
    side->addWidget(zoom);
    QObject::connect(zoom, &QSpinBox::valueChanged, &dialog, [=](int z) {
        canvas->zoom = z;
        canvas->resizeCanvas();
    });
    QObject::connect(layers, &QListWidget::currentRowChanged, canvas, &PixelCanvas::select);
    QObject::connect(layers, &QListWidget::itemChanged, &dialog,
                     [=](auto it) { canvas->toggle(layers->row(it)); });
    QObject::connect(add, &QPushButton::clicked, canvas, &PixelCanvas::addLayer);
    canvas->changed = [=] {
        canvas->populate(layers);
        color->setStyleSheet("border-left:24px solid " + canvas->color.name() + ";");
    };
    canvas->changed();
    QObject::connect(color, &QPushButton::clicked, &dialog, [&] {
        auto c = QColorDialog::getColor(canvas->color, &dialog);
        if (c.isValid()) {
            canvas->color = c;
            canvas->changed();
        }
    });
    auto bottom = new QHBoxLayout;
    layout.addLayout(bottom);
    bottom->addWidget(label("Right-click samples a pixel. Layers flatten into a new PNG."));
    bottom->addStretch();
    auto cancel = button("Cancel"), save = button("Save as PNG…", 0xe74e, true);
    bottom->addWidget(cancel);
    bottom->addWidget(save);
    QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(save, &QPushButton::clicked, &dialog, &QDialog::accept);
    if (!dialog.exec())
        return false;
    image = canvas->compose();
    return true;
}
} // namespace studio
