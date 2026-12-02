#pragma once
#include <QMainWindow>
#include <QString>
class QTreeWidget;
class QListWidget;
class QPlainTextEdit;
class QLabel;
class QAction;
namespace KryonStudio {
class ViewportWidget;
class EditorWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit EditorWindow(QWidget* parent = nullptr);
private:
    void buildMenus();
    void buildToolbar();
    void buildPanels();
    void applyEditorTheme();
    void createScene();
    void saveScene();
    void togglePlay();
    void appendLog(const QString& message);
    void populateOutliner();
    ViewportWidget* viewport_{nullptr};
    QTreeWidget* outliner_{nullptr};
    QListWidget* contentBrowser_{nullptr};
    QPlainTextEdit* outputLog_{nullptr};
    QLabel* statusLabel_{nullptr};
    QAction* playAction_{nullptr};
    bool playing_{false};
    QString currentScene_{"Untitled"};
};
} // namespace KryonStudio
