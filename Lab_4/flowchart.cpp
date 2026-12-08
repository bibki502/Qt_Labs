#include "flowchart.h"

#include <QPolygon>
#include <QPolygonF>
#include <algorithm>
#include <cmath>

Block::Block(BlockType type, const QRect &rect, const QString &text)
    : type(type), rect(rect), text(text) {}

void Block::draw(QPainter &painter, bool isSelected, bool isConnectSource) const {
    if (isConnectSource) {
        painter.setPen(QPen(Qt::darkGreen, 3));
    } else if (isSelected) {
        painter.setPen(QPen(Qt::blue, 3));
    } else {
        painter.setPen(QPen(Qt::black, 2));
    }

    painter.setBrush(QColor(245, 248, 255));

    switch (type) {
    case BlockType::StartEnd:
        painter.drawRoundedRect(rect, rect.height() / 2, rect.height() / 2);
        break;

    case BlockType::Process:
        painter.drawRect(rect);
        break;

    case BlockType::Decision: {
        QPolygon diamond;
        diamond << QPoint(rect.center().x(), rect.top())
                << QPoint(rect.right(), rect.center().y())
                << QPoint(rect.center().x(), rect.bottom())
                << QPoint(rect.left(), rect.center().y());
        painter.drawPolygon(diamond);
        break;
    }

    case BlockType::InputOutput: {
        int skew = 18;
        QPolygon para;
        para << QPoint(rect.left() + skew, rect.top())
             << QPoint(rect.right(), rect.top())
             << QPoint(rect.right() - skew, rect.bottom())
             << QPoint(rect.left(), rect.bottom());
        painter.drawPolygon(para);
        break;
    }
    }

    painter.setPen(Qt::black);
    painter.drawText(rect.adjusted(14, 6, -14, -6),
                     Qt::AlignCenter | Qt::TextWordWrap, text);
}

bool Block::contains(const QPoint &point) const {
    return rect.contains(point);
}

QPoint Block::center() const {
    return rect.center();
}

void Block::moveBy(const QPoint &delta) {
    rect.translate(delta);
}

Connection::Connection(Block *from, Block *to)
    : from(from), to(to) {}

// Находим точку на границе прямоугольника, чтобы наконечник стрелки не прятался под блоком
static QPointF edgePoint(const QRect &rect, const QPointF &from) {
    QPointF c = rect.center();
    double dx = from.x() - c.x();
    double dy = from.y() - c.y();
    if (dx == 0.0 && dy == 0.0) {
        return c;
    }
    double hw = rect.width() / 2.0;
    double hh = rect.height() / 2.0;
    double sx = (dx == 0.0) ? 1e9 : std::abs(hw / dx);
    double sy = (dy == 0.0) ? 1e9 : std::abs(hh / dy);
    double scale = std::min(sx, sy);
    return QPointF(c.x() + dx * scale, c.y() + dy * scale);
}

void Connection::draw(QPainter &painter) const {
    if (!from || !to) {
        return;
    }

    QPointF p1 = from->center();
    QPointF p2 = edgePoint(to->rect, p1);

    painter.setPen(QPen(Qt::black, 2));
    painter.setBrush(Qt::black);
    painter.drawLine(p1, p2);

    double angle = std::atan2(p1.y() - p2.y(), p1.x() - p2.x());
    double arrowSize = 12.0;
    double spread = 0.45;

    QPointF a1 = p2 + QPointF(std::cos(angle + spread) * arrowSize,
                              std::sin(angle + spread) * arrowSize);
    QPointF a2 = p2 + QPointF(std::cos(angle - spread) * arrowSize,
                              std::sin(angle - spread) * arrowSize);

    QPolygonF arrowHead;
    arrowHead << p2 << a1 << a2;
    painter.drawPolygon(arrowHead);
}