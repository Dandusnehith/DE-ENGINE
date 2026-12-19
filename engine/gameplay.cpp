#include "gameplay.h"
namespace de {
namespace {
template <typename V> Json encode(const QMap<QString, V>& map) {
    Json out;
    for (auto it = map.begin(); it != map.end(); ++it)
        out[it.key()] = it.value();
    return out;
}
template <typename V> void decode(QMap<QString, V>& map, Json o) {
    require(o.size() <= 2048, "Save data exceeds key count limit");
    for (auto it = o.begin(); it != o.end(); ++it) {
        require(it.key().size() <= 128 && it.value().isDouble(), "Invalid saved variable");
        if constexpr (std::is_integral_v<V>) {
            require(it.value().toInt(-1) >= 0, "Invalid count");
            map[it.key()] = it.value().toInt();
        } else
            map[it.key()] = it.value().toDouble();
    }
}
template <typename V> bool allowed(const QMap<QString, V>& map, const QString& key) {
    return !key.isEmpty() && key.size() <= 128 && (map.size() < 2048 || map.contains(key));
}
} // namespace
void Gameplay::adjust(QString item, double delta) {
    if (!allowed(items, item) || !std::isfinite(delta))
        return;
    int n = int(qBound(0., items.value(item) + std::trunc(delta), 1e9));
    if (n == 0)
        items.remove(item);
    else
        items[item] = n;
}
void Gameplay::quest(QString name, int stage) {
    if (allowed(quests, name))
        quests[name] = qMax(0, stage);
}
void Gameplay::writeValue(QString name, double number) {
    if (allowed(values, name) && std::isfinite(number))
        values[name] = number;
}
void Gameplay::damage(double amount) {
    if (std::isfinite(amount))
        health = qBound(0., health - amount, 100.);
}
QString Gameplay::slot(int index) const {
    require(!directory.isEmpty() && index >= 0 && index <= 9, "Choose a save slot between 0 and 9");
    return directory + QString("/slot-%1.dotSave").arg(index);
}
bool Gameplay::exists(int index) const {
    return index >= 0 && index <= 9 && QFileInfo::exists(slot(index));
}
void Gameplay::commit(double& score) {
    auto load = std::exchange(loadRequest, -1);
    auto save = std::exchange(saveRequest, -1);
    if (load >= 0) {
        auto obj = document(slot(load));
        Gameplay next;
        next.directory = directory;
        for (auto k : {"health", "score", "currency", "experience"})
            require(obj[k].isDouble(), "Incomplete save");
        next.health = qBound(0., obj["health"].toDouble(), 100.);
        next.currency = obj["currency"].toDouble();
        next.experience = obj["experience"].toDouble();
        decode(next.values, obj["variables"].toObject());
        decode(next.items, obj["items"].toObject());
        decode(next.quests, obj["quests"].toObject());
        if (obj.contains("x"))
            next.checkpoint = QPointF(obj["x"].toDouble(), obj["y"].toDouble());
        score = obj["score"].toDouble();
        *this = std::move(next);
    }
    if (save >= 0) {
        auto file = slot(save);
        require(QDir().mkpath(directory), "Cannot create save directory");
        Json obj{{"format", 1},
                 {"score", score},
                 {"health", health},
                 {"currency", currency},
                 {"experience", experience},
                 {"variables", encode(values)},
                 {"items", encode(items)},
                 {"quests", encode(quests)}};
        if (checkpoint) {
            obj["x"] = checkpoint->x();
            obj["y"] = checkpoint->y();
        }
        store(file, obj);
    }
}
QString Gameplay::format(QString text, double score) const {
    text.replace("{score}", QString::number(score));
    text.replace("{health}", QString::number(health));
    text.replace("{currency}", QString::number(currency));
    text.replace("{xp}", QString::number(experience));
    static QRegularExpression token(R"(\{(item|quest|global):([^}]+)\})");
    int offset = 0;
    while (true) {
        auto m = token.match(text, offset);
        if (!m.hasMatch())
            break;
        QString name = m.captured(2);
        auto v = QString::number(m.captured(1) == "item"    ? items.value(name)
                                 : m.captured(1) == "quest" ? quests.value(name)
                                                            : values.value(name));
        int start = m.capturedStart(), len = m.capturedLength();
        text.replace(start, len, v);
        offset = start + v.size();
    }
    return text;
}
} // namespace de
