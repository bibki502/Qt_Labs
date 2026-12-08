#ifndef DIAGRAMITEMS_H
#define DIAGRAMITEMS_H

#include <QGraphicsItem>
#include <QGraphicsLineItem>
#include <QList>
#include <QPolygonF>
#include <QRectF>
#include <QString>

enum class ArrowType {
    Association,  // Обычная стрелка ->
    Inheritance,  // Наследование -|>
    Composition   // Композиция -<>
};

enum class FlowBlockType {
    StartEnd,
    Process,
    Decision,
    InputOutput
};

class ArrowItem;

class DiagramNode : public QGraphicsItem {
public:
    explicit DiagramNode(QGraphicsItem *parent = nullptr);
    ~DiagramNode() override;

    QRectF boundingRect() const override;

    void addArrow(ArrowItem *arrow);
    void removeArrow(ArrowItem *arrow);
    QList<ArrowItem *> getArrows() const;

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;
    void updateArrows();

    QRectF rect;
    QList<ArrowItem *> arrows;
};

class UmlClassItem : public DiagramNode {
public:
    UmlClassItem(const QString &name = "ClassName",
                 const QString &fields = "- id: int",
                 const QString &methods = "+ run(): void",
                 QGraphicsItem *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget = nullptr) override;

    void setData(const QString &name, const QString &fields, const QString &methods);
    QString getClassName() const { return className; }

protected:
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;

private:
    void updateSize();

    QString className;
    QString fieldsText;
    QString methodsText;
    double headerHeight = 30.0;
    double fieldsHeight = 34.0;
};

class FlowchartItem : public DiagramNode {
public:
    FlowchartItem(FlowBlockType type, const QString &text = "",
                  QGraphicsItem *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget = nullptr) override;

    void setText(const QString &text);
    QString getText() const { return blockText; }

protected:
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;

private:
    void updateSize();

    FlowBlockType blockType;
    QString blockText;
};

class ArrowItem : public QGraphicsLineItem {
public:
    ArrowItem(DiagramNode *start, DiagramNode *end, ArrowType type,
              QGraphicsItem *parent = nullptr);
    ~ArrowItem() override;

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget = nullptr) override;

    void updatePosition();
    void detachNode(DiagramNode *node);

private:
    DiagramNode *startNode;
    DiagramNode *endNode;
    ArrowType arrowType;
    QPolygonF arrowHead;
};

#endif // DIAGRAMITEMS_H