#ifndef FLOWCHART_H
#define FLOWCHART_H

#include <QPainter>
#include <QPoint>
#include <QRect>
#include <QString>

enum class BlockType {
    StartEnd,
    Process,
    Decision,
    InputOutput
};

class Block {
public:
    BlockType type;
    QRect rect;
    QString text;

    Block(BlockType type, const QRect &rect, const QString &text);

    void draw(QPainter &painter, bool isSelected, bool isConnectSource) const;
    bool contains(const QPoint &point) const;
    QPoint center() const;
    void moveBy(const QPoint &delta);
};

class Connection {
public:
    Block *from;
    Block *to;

    Connection(Block *from, Block *to);

    void draw(QPainter &painter) const;
};

#endif // FLOWCHART_H
