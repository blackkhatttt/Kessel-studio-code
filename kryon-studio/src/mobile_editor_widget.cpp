#include "mobile_editor_widget.hpp"
#include "viewport_widget.hpp"

#include <QComboBox>
#include <QDir>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>

namespace KryonStudio {

MobileEditorWidget::MobileEditorWidget(QWidget* parent)
    : QWidget(parent), document_(SceneDocument::makeDefault()) {
    setWindowTitle("Kryon Studio");
    setMinimumSize(320, 480);
    setStyleSheet(R"(
        QWidget { background: #20242b; color: #e3e7ed; font-size: 14px; }
        QPushButton, QComboBox { background: #343d49; border: 1px solid #4a5666;
            border-radius: 7px; padding: 10px; min-height: 22px; }
        QPushButton:pressed { background: #4a617b; }
        QListWidget { background: #171b21; border: 1px solid #39414c;
            border-radius: 7px; padding: 5px; }
        QListWidget::item { padding: 9px; }
        QListWidget::item:selected { background: #405b7a; border-radius: 4px; }
        QLabel#sectionTitle { font-weight: 600; color: #aebdce; }
        QLabel#status { color: #aab6c5; font-size: 12px; }
    )");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    auto* header = new QHBoxLayout;
    auto* title = new QLabel("KRYON STUDIO");
    title->setStyleSheet("font-size: 18px; font-weight: 700; letter-spacing: 1px;");
    auto* saveButton = new QPushButton("Save");
    saveButton->setMinimumWidth(82);
    header->addWidget(title);
    header->addStretch();
    header->addWidget(saveButton);
    root->addLayout(header);

    viewport_ = new ViewportWidget(this);
    viewport_->setMinimumSize(280, 210);
    root->addWidget(viewport_, 3);

    auto* actorsTitle = new QLabel("SCENE OBJECTS");
    actorsTitle->setObjectName("sectionTitle");
    root->addWidget(actorsTitle);

    actorList_ = new QListWidget(this);
    actorList_->setMaximumHeight(130);
    root->addWidget(actorList_, 1);

    auto* addRow = new QHBoxLayout;
    actorType_ = new QComboBox(this);
    actorType_->addItems({"Cube", "Sphere", "Plane", "Camera", "Point Light", "Directional Light"});
    auto* addButton = new QPushButton("Add");
    addRow->addWidget(actorType_, 1);
    addRow->addWidget(addButton);
    root->addLayout(addRow);

    statusLabel_ = new QLabel("Ready | Touch-friendly editor preview");
    statusLabel_->setObjectName("status");
    statusLabel_->setWordWrap(true);
    root->addWidget(statusLabel_);

    connect(addButton, &QPushButton::clicked, this, &MobileEditorWidget::addSelectedActor);
    connect(saveButton, &QPushButton::clicked, this, &MobileEditorWidget::saveScene);
    refreshActorList();
}

void MobileEditorWidget::addSelectedActor() {
    const QString type = actorType_->currentText();
    SceneActor actor;
    actor.type = type;
    actor.name = type;
    if (type == "Point Light" || type == "Directional Light") {
        actor.name = type + QString::number(actorCounter_++);
    } else if (type == "Camera") {
        actor.name = "Camera" + QString::number(actorCounter_++);
    } else {
        actor.name = type + QString::number(actorCounter_++);
    }
    document_.addActor(actor);
    refreshActorList();
    appendStatus("Added " + actor.name);
}

void MobileEditorWidget::refreshActorList() {
    actorList_->clear();
    for (const SceneActor& actor : document_.actors()) actorList_->addItem(actor.name + "  [" + actor.type + "]");
}

void MobileEditorWidget::saveScene() {
    QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty()) directory = QDir::homePath() + "/KryonStudio";
    QDir().mkpath(directory);
    const QString path = directory + "/Scene.kscene";
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        appendStatus("Could not save the scene.");
        return;
    }
    file.write(document_.toJson().toJson(QJsonDocument::Indented));
    appendStatus("Saved Scene.kscene to app storage.");
}

void MobileEditorWidget::appendStatus(const QString& message) {
    statusLabel_->setText(message + "  |  " + QDateTime::currentDateTime().toString("HH:mm"));
}

} // namespace KryonStudio
