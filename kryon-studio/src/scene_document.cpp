#include "scene_document.hpp"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>

namespace KryonStudio {
namespace {
QJsonArray vectorToJson(const QVector3D& value) {
    return {value.x(), value.y(), value.z()};
}

QVector3D vectorFromJson(const QJsonValue& value, const QVector3D& fallback) {
    if (!value.isArray()) return fallback;
    const QJsonArray array = value.toArray();
    if (array.size() != 3) return fallback;
    return {
        static_cast<float>(array.at(0).toDouble(fallback.x())),
        static_cast<float>(array.at(1).toDouble(fallback.y())),
        static_cast<float>(array.at(2).toDouble(fallback.z()))
    };
}
}

SceneDocument::SceneDocument() = default;

const QString& SceneDocument::name() const noexcept { return name_; }
void SceneDocument::setName(const QString& name) { name_ = name.isEmpty() ? "Untitled" : name; }
const QVector<SceneActor>& SceneDocument::actors() const noexcept { return actors_; }
void SceneDocument::clear() { actors_.clear(); }
void SceneDocument::addActor(const SceneActor& actor) { actors_.append(actor); }

QJsonDocument SceneDocument::toJson() const {
    QJsonObject root;
    root.insert("format", "KryonScene");
    root.insert("version", 1);
    root.insert("name", name_);

    QJsonArray objects;
    for (const SceneActor& actor : actors_) {
        QJsonObject object;
        object.insert("name", actor.name);
        object.insert("type", actor.type);
        object.insert("location", vectorToJson(actor.location));
        object.insert("rotation", vectorToJson(actor.rotation));
        object.insert("scale", vectorToJson(actor.scale));
        objects.append(object);
    }
    root.insert("objects", objects);
    return QJsonDocument(root);
}

bool SceneDocument::fromJson(const QByteArray& data, QString* error) {
    QJsonParseError parseError;
    const QJsonDocument parsed = QJsonDocument::fromJson(data, &parseError);
    if (parsed.isNull() || !parsed.isObject()) {
        if (error) *error = parseError.errorString();
        return false;
    }

    const QJsonObject root = parsed.object();
    if (root.value("format").toString() != "KryonScene") {
        if (error) *error = "The file is not a Kryon Scene.";
        return false;
    }

    QVector<SceneActor> loadedActors;
    const QJsonArray objects = root.value("objects").toArray();
    for (const QJsonValue& value : objects) {
        if (!value.isObject()) continue;
        const QJsonObject object = value.toObject();
        SceneActor actor;
        actor.name = object.value("name").toString("Actor");
        actor.type = object.value("type").toString("Actor");
        actor.location = vectorFromJson(object.value("location"), actor.location);
        actor.rotation = vectorFromJson(object.value("rotation"), actor.rotation);
        actor.scale = vectorFromJson(object.value("scale"), actor.scale);
        loadedActors.append(actor);
    }

    name_ = root.value("name").toString("Untitled");
    actors_ = loadedActors;
    if (error) error->clear();
    return true;
}

SceneDocument SceneDocument::makeDefault() {
    SceneDocument document;
    document.setName("Untitled");
    document.addActor({"Camera", "Camera"});
    document.addActor({"DirectionalLight", "Directional Light"});
    document.addActor({"Cube", "Cube"});
    return document;
}

} // namespace KryonStudio
