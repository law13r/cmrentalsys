#include "HazardStripe.h"
#include "Theme.h"

#include <QPainter>
#include <QPolygon>

HazardStripe::HazardStripe(QWidget* parent) : QWidget(parent) {
    setFixedHeight(8);
}

void HazardStripe::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), Theme::Yellow);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::Graphite);
    const int h = height();
    for (int x = 0; x < width() + h; x += 3 * h)
        painter.drawPolygon(QPolygon({QPoint(x, 0), QPoint(x + h, 0), QPoint(x, h), QPoint(x - h, h)}));
}
