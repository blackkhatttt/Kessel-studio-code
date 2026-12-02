#include "viewport_widget.hpp"
#include <QColor>
#include <QLinearGradient>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
namespace KryonStudio {
ViewportWidget::ViewportWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(480, 320);
    setAutoFillBackground(false);
}
void ViewportWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QLinearGradient background(0, 0, 0, height());
    background.setColorAt(0.0, QColor(39, 43, 51));
    background.setColorAt(0.62, QColor(29, 33, 40));
    background.setColorAt(1.0, QColor(22, 25, 31));
    painter.fillRect(rect(), background);
    drawGrid(painter);
    drawSceneObjects(painter);
    painter.setPen(QColor(180, 187, 198));
    painter.drawText(18, 26, "Perspective");
    painter.setPen(QColor(120, 130, 143));
    painter.drawText(18, 46, "Lit  |  Show  |  Grid");
    painter.setPen(QColor(90, 100, 113));
    painter.drawText(QRect(0, height() - 28, width() - 14, 18),
                     Qt::AlignRight | Qt::AlignVCenter,
                     "Kryon Engine  -  Editor Viewport");
}
void ViewportWidget::drawGrid(QPainter& painter) {
    const QPointF horizon(width() * 0.5, height() * 0.48);
    const qreal floorY = height() * 0.96;
    painter.save();
    painter.setClipRect(QRect(0, static_cast<int>(horizon.y()), width(), height()));
    for (int i = -14; i <= 14; ++i) {
        const qreal x = horizon.x() + i * 34.0;
        QPen pen(QColor(80, 91, 105, i == 0 ? 150 : 62));
        pen.setWidthF(i == 0 ? 1.4 : 1.0);
        painter.setPen(pen);
        painter.drawLine(QPointF(horizon.x(), horizon.y()), QPointF(x * 2.0 - horizon.x(), floorY));
    }
    for (int i = 1; i <= 13; ++i) {
        const qreal t = static_cast<qreal>(i) / 13.0;
        const qreal y = horizon.y() + (floorY - horizon.y()) * t * t;
        painter.setPen(QPen(QColor(83, 94, 108, 45 + i * 3), 1));
        painter.drawLine(QPointF(0, y), QPointF(width(), y));
    }
    painter.setPen(QPen(QColor(210, 85, 75, 180), 2));
    painter.drawLine(QPointF(horizon.x() - 180, floorY - 2), QPointF(horizon.x() + 180, floorY - 2));
    painter.setPen(QPen(QColor(80, 145, 220, 190), 2));
    painter.drawLine(QPointF(horizon.x(), horizon.y()), QPointF(horizon.x(), floorY));
    painter.restore();
}
void ViewportWidget::drawSceneObjects(QPainter& painter) {
    const QPointF center(width() * 0.5, height() * 0.64);
    const qreal size = qBound(32.0, width() * 0.075, 72.0);
    QPolygonF front;
    front << QPointF(center.x() - size, center.y() - size * 0.55)
          << QPointF(center.x(), center.y() - size * 0.95)
          << QPointF(center.x() + size, center.y() - size * 0.55)
          << QPointF(center.x(), center.y() - size * 0.15);
    QPolygonF left;
    left << front[0] << front[3]
         << QPointF(center.x(), center.y() + size * 0.85)
         << QPointF(center.x() - size, center.y() + size * 0.45);
    QPolygonF right;
    right << front[3] << front[2]
          << QPointF(center.x() + size, center.y() + size * 0.45)
          << QPointF(center.x(), center.y() + size * 0.85);
    painter.setPen(QPen(QColor(18, 22, 29), 1.5));
    painter.setBrush(QColor(105, 121, 145));
    painter.drawPolygon(front);
    painter.setBrush(QColor(72, 88, 111));
    painter.drawPolygon(left);
    painter.setBrush(QColor(88, 104, 127));
    painter.drawPolygon(right);
    painter.setPen(QPen(QColor(238, 157, 68), 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPointF(center.x(), center.y() - size * 0.55), size * 1.18, size * 1.05);
    painter.drawLine(QPointF(center.x(), center.y() - size * 0.55),
                     QPointF(center.x() + size * 1.6, center.y() - size * 0.55));
    painter.drawLine(QPointF(center.x(), center.y() - size * 0.55),
                     QPointF(center.x(), center.y() - size * 1.9));
}
void ViewportWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    update();
}
} // namespace KryonStudio
