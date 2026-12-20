#include "editor.h"
namespace studio {
void Editor::batchProperties(QWidget* host, QVBoxLayout* body) {
    const auto indices = canvas->selected;
    QStringList uids;
    QList<int> editable;
    QSet<int> seen;
    bool valid = true;
    for (int i : indices) {
        if (i < 0 || i >= project.scene.entities.size() || seen.contains(i)) {
            valid = false;
            uids.append(QString());
            continue;
        }
        seen.insert(i);
        const auto& e = project.scene.entities.at(i);
        uids.append(e.uid);
        if (!e.locked)
            editable.append(i);
    }
    auto note = [&](QString name, QString text) {
        auto w = label(text);
        w->setObjectName(name);
        w->setWordWrap(true);
        body->addWidget(w);
        return w;
    };
    note("BatchSelection", QString("%1 selected / %2 editable").arg(indices.size()).arg(editable.size()));
    note("BatchHelp", "Movement is relative to each entity's current position (limited to -100000 through 100000). "
                      "Appearance and physics replace both values in their group on Apply, including mixed values. "
                      "Initial values come from the first editable entity. Locks are respected: locked entities are skipped.");
    if (!valid)
        note("BatchInvalidSelection", "Invalid selection. Reselect entities before applying changes.");
    const Entity first = editable.isEmpty() ? Entity{} : project.scene.entities.at(editable.first());
    QStringList mixed;
    auto checkMixed = [&](QString name, auto field) {
        for (int i : editable)
            if (project.scene.entities.at(i).*field != first.*field) {
                mixed.append(name);
                break;
            }
    };
    checkMixed("Layer", &Entity::layer);
    checkMixed("Opacity", &Entity::opacity);
    checkMixed("Body", &Entity::body);
    checkMixed("Shape", &Entity::shape);
    auto warning = note("BatchMixedWarning", mixed.isEmpty() ? QString() :
                        "Mixed values: " + mixed.join(", ") + ". Apply replaces them with the displayed values.");
    warning->setVisible(!mixed.isEmpty());

    // Validate every captured identity before making any change, including locked entries.
    auto apply = [this, host, indices, uids, valid](auto edit) {
        if (!valid || world || inspector->widget() != host || canvas->selected != indices)
            return;
        for (qsizetype n = 0; n < indices.size(); ++n) {
            int i = indices.at(n);
            if (i < 0 || i >= project.scene.entities.size() || project.scene.entities.at(i).uid != uids.at(n))
                return;
        }
        QList<QPair<int, Entity>> changes;
        for (int i : indices) {
            const auto& prior = project.scene.entities.at(i);
            if (prior.locked)
                continue;
            auto next = prior;
            if (edit(next))
                changes.append({i, next});
        }
        if (changes.isEmpty())
            return;
        checkpoint();
        for (const auto& change : changes)
            project.scene.entities[change.first] = change.second;
        refresh();
    };
    QFormLayout* form = nullptr;
    auto group = [&](QString title) {
        auto box = new QGroupBox(title);
        form = new QFormLayout(box);
        form->setContentsMargins(5, 10, 5, 5);
        form->setSpacing(7);
        body->addWidget(box);
    };
    auto numeric = [&](QString name, QString title, double value, double lo, double hi, int decimals = 2) {
        auto spin = new QDoubleSpinBox;
        spin->setObjectName(name);
        spin->setRange(lo, hi);
        spin->setDecimals(decimals);
        spin->setKeyboardTracking(false);
        spin->setValue(value);
        if (hi == 1)
            spin->setSingleStep(.05);
        form->addRow(title, spin);
        return spin;
    };
    auto action = [&](QString name, auto edit) {
        auto b = button("Apply");
        b->setObjectName(name);
        b->setEnabled(valid && !editable.isEmpty() && !world);
        form->addRow(b);
        connect(b, &QPushButton::clicked, host, [apply, edit] { apply(edit); });
    };
    group("Relative movement");
    auto dx = numeric("BatchOffsetX", "Offset X", 0, -100000, 100000);
    auto dy = numeric("BatchOffsetY", "Offset Y", 0, -100000, 100000);
    action("BatchMove", [dx, dy](Entity& e) {
        double x = dx->value() == 0 ? e.x : qBound(-100000.0, e.x + dx->value(), 100000.0);
        double y = dy->value() == 0 ? e.y : qBound(-100000.0, e.y + dy->value(), 100000.0);
        if (e.x == x && e.y == y)
            return false;
        e.x = x;
        e.y = y;
        return true;
    });
    group("Shared appearance");
    auto layer = numeric("BatchLayer", "Layer", first.layer, -1000, 1000, 0);
    auto opacity = numeric("BatchOpacity", "Opacity", first.opacity, 0, 1);
    action("BatchAppearance", [layer, opacity](Entity& e) {
        int value = int(layer->value());
        if (e.layer == value && e.opacity == opacity->value())
            return false;
        e.layer = value;
        e.opacity = opacity->value();
        return true;
    });
    group("Shared physics");
    auto combo = [&](QString name, QString title, QString value, QStringList choices) {
        auto cb = new QComboBox;
        cb->setObjectName(name);
        cb->addItems(choices);
        cb->setCurrentIndex(qMax(0, cb->findText(value)));
        form->addRow(title, cb);
        return cb;
    };
    auto rigid = combo("BatchBody", "Body", first.body, {"None", "Static", "Dynamic", "Kinematic"});
    auto shape = combo("BatchShape", "Shape", first.shape, {"None", "Box", "Circle"});
    action("BatchPhysics", [rigid, shape](Entity& e) {
        if (e.body == rigid->currentText() && e.shape == shape->currentText())
            return false;
        e.body = rigid->currentText();
        e.shape = shape->currentText();
        return true;
    });
    body->addStretch();
}
} // namespace studio
