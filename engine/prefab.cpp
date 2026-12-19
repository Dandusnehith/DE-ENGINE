#include "project.h"
namespace de {
namespace {
Json properties(const Entity& entity) {
    auto obj = entity.json();
    for (auto name : {"prefab", "inherited", "uid"})
        obj.remove(name);
    return obj;
}
Json differences(Json now, const Json& base) {
    for (auto it = base.begin(); it != base.end(); ++it)
        if (now.value(it.key()) == it.value())
            now.remove(it.key());
    return now;
}
void merge(Json& obj, const Json& changes) {
    for (auto it = changes.begin(); it != changes.end(); ++it)
        obj[it.key()] = it.value();
}
Entity build(QString key, QString uid, Json defaults, const Json& local = {}) {
    Json combined = defaults;
    merge(combined, local);
    combined["uid"] = uid;
    auto e = Entity::load(combined);
    e.prefab = key;
    e.inherited = defaults;
    return e;
}
} // namespace
Json Project::prefabDefaults(QString key) const {
    QList<Json> stack;
    QSet<QString> seen;
    while (!key.isEmpty()) {
        require(!seen.contains(key) && seen.size() < 32,
                "Circular or excessive prefab inheritance: " + key);
        require(assets.value(key).endsWith(".dotPrefab", Qt::CaseInsensitive), "Missing prefab: " + key);
        seen.insert(key);
        auto doc = document(asset(key));
        require(doc["entity"].isObject(), "Bad prefab: " + assets[key]);
        stack.prepend(doc["entity"].toObject());
        key = doc["base"].toString();
    }
    Json result;
    for (auto& local : stack)
        merge(result, local);
    result["uid"] = "validation";
    auto e = Entity::load(result);
    for (auto& ref : {e.sprite, e.audio, e.flow, e.lua})
        require(ref.isEmpty() || assets.contains(ref), "Missing prefab dependency " + ref);
    return properties(e);
}
Entity Project::instantiate(QString key) const {
    return build(key, id(), prefabDefaults(key));
}
void Project::resolveInstances() {
    QMap<QString, Json> definitions;
    for (auto& e : scene.entities)
        if (!e.prefab.isEmpty()) {
            if (!definitions.contains(e.prefab))
                definitions[e.prefab] = prefabDefaults(e.prefab);
            e = build(e.prefab, e.uid, definitions[e.prefab], differences(properties(e), e.inherited));
        }
}
QString Project::savePrefab(const Entity& e, QString name) {
    auto rel = "Prefabs/" + safeName(name) + ".dotPrefab";
    require(!QFileInfo::exists(path(rel)), "Already exists");
    auto props = properties(e);
    if (!e.prefab.isEmpty())
        props = differences(props, prefabDefaults(e.prefab));
    store(path(rel), {{"format", 1}, {"base", e.prefab}, {"entity", props}});
    auto key = id();
    assets[key] = rel;
    saveIndex();
    return key;
}
void Project::applyInstance(int index) {
    auto e = scene.entities.at(index);
    require(!e.prefab.isEmpty(), "Select a prefab instance.");
    auto path = asset(e.prefab);
    auto doc = document(path);
    auto base = doc["base"].toString();
    auto props = properties(e);
    if (!base.isEmpty())
        props = differences(props, prefabDefaults(base));
    auto old = doc;
    doc["entity"] = props;
    store(path, doc);
    auto prior = scene;
    try {
        resolveInstances();
        validate();
    } catch (...) {
        scene = prior;
        store(path, old);
        throw;
    }
}
} // namespace de
