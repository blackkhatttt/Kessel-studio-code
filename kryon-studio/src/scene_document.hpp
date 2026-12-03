#pragma once

#include <QJsonDocument>
#include <QString>
#include <QVector>
#include <QVector3D>

namespace KryonStudio {

struct SceneActor {
    QString name;
    QString type;
    QVector3D location{0.0F, 0.0F, 0.0F};
    QVector3D rotation{0.0F, 0.0F, 0.0F};
    QVector3D scale{1.0F, 1.0F, 1.0F};
};

class SceneDocument final {
public:
    SceneDocument();

    const QString& name() const noexcept;
    void setName(const QString& name);
    const QVector<SceneActor>& actors() const noexcept;
    void clear();
    void addActor(const SceneActor& actor);

    QJsonDocument toJson() const;
    bool fromJson(const QByteArray& data, QString* error = nullptr);

    static SceneDocument makeDefault();

private:
    QString name_{"Untitled"};
    QVector<SceneActor> actors_;
};

} // namespace KryonStudio
