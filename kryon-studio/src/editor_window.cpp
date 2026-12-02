#include "editor_window.hpp"
#include "viewport_widget.hpp"
#include <QAction>
#include <QApplication>
#include <QDateTime>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QLabel>
#include <QListView>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QToolBar>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
namespace KryonStudio {
namespace {
QDockWidget* makeDock(const QString& title, QWidget* content, QWidget* parent) {
    auto* dock = new QDockWidget(title, parent);
    dock->setObjectName(title);
    dock->setWidget(content);
    dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    return dock;
}
QWidget* makePanelContainer(QWidget* child, QWidget* parent = nullptr) {
    auto* container = new QWidget(parent);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(5, 5, 5, 5);
    layout->addWidget(child);
    return container;
}
}
EditorWindow::EditorWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Kryon Studio");
    resize(1500, 900);
    setMinimumSize(1000, 650);
    applyEditorTheme();
    buildPanels();
    buildMenus();
    buildToolbar();
    statusLabel_ = new QLabel("Ready");
    statusBar()->addWidget(statusLabel_, 1);
    statusBar()->addPermanentWidget(new QLabel("Vulkan | Kryon Engine 0.1.0"));
    appendLog("Kryon Studio initialized.");
    appendLog("Viewport is an editor preview; runtime rendering will be connected next.");
}
void EditorWindow::applyEditorTheme() {
    setStyleSheet(R"(
        QMainWindow, QWidget { background: #25282e; color: #d7dbe2; }
        QMenuBar { background: #202329; border-bottom: 1px solid #15171b; padding: 4px; }
        QMenuBar::item { padding: 6px 10px; background: transparent; }
        QMenuBar::item:selected { background: #3a414c; }
        QMenu { background: #292e36; border: 1px solid #11151b; }
        QMenu::item { padding: 6px 28px 6px 22px; }
        QMenu::item:selected { background: #3d4654; }
        QToolBar { background: #292d34; border: none; border-bottom: 1px solid #171a20; spacing: 6px; padding: 5px; }
        QToolButton { background: #343a44; border: 1px solid #424a57; border-radius: 3px; padding: 6px 12px; }
        QToolButton:hover { background: #465161; }
        QDockWidget { font-weight: 600; }
        QDockWidget::title { background: #303640; padding: 7px 9px; border-bottom: 1px solid #171a20; }
        QTreeWidget, QListWidget, QPlainTextEdit { background: #1d2026; alternate-background-color: #242830; border: 1px solid #171a20; selection-background-color: #3e5878; }
        QTreeWidget::item, QListWidget::item { padding: 4px; }
        QTreeWidget::item:hover, QListWidget::item:hover { background: #303946; }
        QStatusBar { background: #1d2025; border-top: 1px solid #14171b; }
        QScrollBar:vertical { background: #20242b; width: 10px; }
        QScrollBar::handle:vertical { background: #4a5361; min-height: 24px; border-radius: 4px; }
        QHeaderView::section { background: #2d333c; color: #cbd1da; border: none; padding: 5px; }
    )");
}
void EditorWindow::buildMenus() {
    auto* fileMenu = menuBar()->addMenu("&File");
    auto* newSceneAction = fileMenu->addAction("New Scene");
    newSceneAction->setShortcut(QKeySequence::New);
    connect(newSceneAction, &QAction::triggered, this, &EditorWindow::createScene);
    auto* saveAction = fileMenu->addAction("Save Scene...");
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &EditorWindow::saveScene);
    fileMenu->addSeparator();
    connect(fileMenu->addAction("Exit"), &QAction::triggered, qApp, &QApplication::quit);
    auto* editMenu = menuBar()->addMenu("&Edit");
    editMenu->addAction("Undo", QKeySequence::Undo);
    editMenu->addAction("Redo", QKeySequence::Redo);
    auto* windowMenu = menuBar()->addMenu("&Window");
    for (auto* dock : findChildren<QDockWidget*>()) windowMenu->addAction(dock->toggleViewAction());
    auto* helpMenu = menuBar()->addMenu("&Help");
    connect(helpMenu->addAction("About Kryon Studio"), &QAction::triggered, this, [this] {
        QMessageBox::about(this, "About Kryon Studio", "Kryon Studio 0.1.0\nA real-time editor for Kryon Engine.");
    });
}
void EditorWindow::buildToolbar() {
    auto* toolbar = addToolBar("Main Toolbar");
    toolbar->setMovable(false);
    toolbar->addAction("Save", this, &EditorWindow::saveScene);
    toolbar->addSeparator();
    playAction_ = toolbar->addAction("Play", this, &EditorWindow::togglePlay);
    toolbar->addAction("Build", this, [this] {
        appendLog("Build requested. Build pipeline integration is not connected yet.");
        statusLabel_->setText("Build pipeline not connected");
    });
    toolbar->addSeparator();
    toolbar->addAction("Content", this, [this] {
        for (auto* dock : findChildren<QDockWidget*>()) {
            if (dock->windowTitle() == "Content Browser") {
                dock->show();
                dock->raise();
            }
        }
    });
}
void EditorWindow::buildPanels() {
    viewport_ = new ViewportWidget(this);
    setCentralWidget(viewport_);
    auto* placeList = new QListWidget;
    placeList->addItems({"Basic", "  Cube", "  Sphere", "  Plane", "  Camera", "  Point Light", "  Directional Light"});
    placeList->setCurrentRow(0);
    auto* placeDock = makeDock("Place Actors", makePanelContainer(placeList), this);
    addDockWidget(Qt::LeftDockWidgetArea, placeDock);
    outliner_ = new QTreeWidget;
    outliner_->setHeaderLabels({"World Outliner"});
    populateOutliner();
    auto* outlinerDock = makeDock("World Outliner", makePanelContainer(outliner_), this);
    addDockWidget(Qt::RightDockWidgetArea, outlinerDock);
    auto* details = new QTreeWidget;
    details->setColumnCount(2);
    details->setHeaderLabels({"Details", "Value"});
    auto* transform = new QTreeWidgetItem(details, {"Transform", ""});
    transform->addChild(new QTreeWidgetItem(QStringList{"Location", "0, 0, 0"}));
    transform->addChild(new QTreeWidgetItem(QStringList{"Rotation", "0, 0, 0"}));
    transform->addChild(new QTreeWidgetItem(QStringList{"Scale", "1, 1, 1"}));
    auto* rendering = new QTreeWidgetItem(details, {"Rendering", ""});
    rendering->addChild(new QTreeWidgetItem(QStringList{"Mobility", "Static"}));
    details->expandAll();
    auto* detailsDock = makeDock("Details", makePanelContainer(details), this);
    addDockWidget(Qt::RightDockWidgetArea, detailsDock);
    tabifyDockWidget(outlinerDock, detailsDock);
    outlinerDock->raise();
    contentBrowser_ = new QListWidget;
    contentBrowser_->setViewMode(QListView::IconMode);
    contentBrowser_->setIconSize(QSize(48, 48));
    contentBrowser_->setGridSize(QSize(112, 74));
    contentBrowser_->addItems({"Content", "Maps", "Materials", "Meshes", "Textures", "Audio"});
    auto* contentDock = makeDock("Content Browser", makePanelContainer(contentBrowser_), this);
    addDockWidget(Qt::BottomDockWidgetArea, contentDock);
    outputLog_ = new QPlainTextEdit;
    outputLog_->setReadOnly(true);
    outputLog_->setMaximumBlockCount(500);
    auto* outputDock = makeDock("Output Log", makePanelContainer(outputLog_), this);
    addDockWidget(Qt::BottomDockWidgetArea, outputDock);
    tabifyDockWidget(contentDock, outputDock);
    contentDock->raise();
    resizeDocks({placeDock, outlinerDock}, {220, 280}, Qt::Horizontal);
    resizeDocks({contentDock}, {190}, Qt::Vertical);
}
void EditorWindow::populateOutliner() {
    outliner_->clear();
    auto* world = new QTreeWidgetItem(outliner_, {currentScene_});
    new QTreeWidgetItem(world, {"Camera"});
    new QTreeWidgetItem(world, {"DirectionalLight"});
    new QTreeWidgetItem(world, {"Cube"});
    outliner_->expandAll();
}
void EditorWindow::createScene() {
    currentScene_ = "Untitled Scene";
    populateOutliner();
    appendLog("Created a new scene.");
    statusLabel_->setText("New scene");
}
void EditorWindow::saveScene() {
    const QString path = QFileDialog::getSaveFileName(this, "Save Kryon Scene",
        currentScene_ + ".kscene", "Kryon Scene (*.kscene)");
    if (path.isEmpty()) return;
    QJsonObject scene;
    scene.insert("format", "KryonScene");
    scene.insert("version", 1);
    scene.insert("name", QFileInfo(path).completeBaseName());
    QJsonArray objects;
    if (outliner_->topLevelItemCount() > 0) {
        auto* root = outliner_->topLevelItem(0);
        for (int index = 0; index < root->childCount(); ++index) {
            QJsonObject object;
            object.insert("name", root->child(index)->text(0));
            objects.append(object);
        }
    }
    scene.insert("objects", objects);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Save failed", "Could not write the scene file.");
        return;
    }
    file.write(QJsonDocument(scene).toJson(QJsonDocument::Indented));
    currentScene_ = QFileInfo(path).completeBaseName();
    appendLog("Saved scene: " + path);
    statusLabel_->setText("Saved " + currentScene_);
    populateOutliner();
}
void EditorWindow::togglePlay() {
    playing_ = !playing_;
    playAction_->setText(playing_ ? "Stop" : "Play");
    statusLabel_->setText(playing_ ? "Play mode (preview)" : "Editor mode");
    appendLog(playing_ ? "Entered play preview." : "Returned to editor.");
}
void EditorWindow::appendLog(const QString& message) {
    if (outputLog_) outputLog_->appendPlainText(
        "[" + QDateTime::currentDateTime().toString("HH:mm:ss") + "] " + message);
}
} // namespace KryonStudio
