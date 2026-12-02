#pragma once
#include <QWidget>
class QPainter;
class QPaintEvent;
class QResizeEvent;
namespace KryonStudio {
class ViewportWidget final : public QWidget {
    Q_OBJECT
public:
    explicit ViewportWidget(QWidget* parent = nullptr);
protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
private:
    void drawGrid(QPainter& painter);
    void drawSceneObjects(QPainter& painter);
};
} // namespace KryonStudio
