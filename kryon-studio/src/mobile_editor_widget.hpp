#pragma once

#include "scene_document.hpp"

#include <QWidget>

class QLabel;
class QListWidget;
class QPushButton;
class QComboBox;

namespace KryonStudio {
class ViewportWidget;

class MobileEditorWidget final : public QWidget {
    Q_OBJECT
public:
    explicit MobileEditorWidget(QWidget* parent = nullptr);

private:
    void addSelectedActor();
    void refreshActorList();
    void saveScene();
    void appendStatus(const QString& message);

    SceneDocument document_;
    ViewportWidget* viewport_{nullptr};
    QListWidget* actorList_{nullptr};
    QComboBox* actorType_{nullptr};
    QLabel* statusLabel_{nullptr};
    int actorCounter_{1};
};

} // namespace KryonStudio
