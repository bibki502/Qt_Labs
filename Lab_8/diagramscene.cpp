#include "diagramscene.h"

#include <QGraphicsSceneMouseEvent>
#include <QKeyEvent>
#include <QPen>
#include <QTransform>

DiagramScene::DiagramScene(QObject *parent) : QGraphicsScene(parent) {
    setSceneRect(0, 0, 1400, 900);
}

void DiagramScene::setSelectMode() {
    cancelConnection();
    mode = Mode::Select;
}

void DiagramScene::setConnectMode(ArrowType type) {
    cancelConnection();
    mode = Mode::Connect;
    currentArrowType = type;
}

UmlClassItem *DiagramScene::addUmlClass(const QPointF &pos, const QString &name,
                                        const QString &fields, const QString &methods) {
    auto *item = new UmlClassItem(name, fields, methods);
    item->setPos(pos);
    addItem(item);
    return item;
}

FlowchartItem *DiagramScene::addFlowBlock(const QPointF &pos, FlowBlockType type,
                                          const QString &text) {
    auto *item = new FlowchartItem(type, text);
    item->setPos(pos);
    addItem(item);
    return item;
}

ArrowItem *DiagramScene::addArrow(DiagramNode *from, DiagramNode *to, ArrowType type) {
    if (!from || !to || from == to) {
        return nullptr;
    }
    auto *arrow = new ArrowItem(from, to, type);
    addItem(arrow);
    return arrow;
}

void DiagramScene::deleteSelected() {
    cancelConnection();

    QList<QGraphicsItem *> selected = selectedItems();
    QList<ArrowItem *> arrowsToDelete;
    QList<DiagramNode *> nodesToDelete;

    for (QGraphicsItem *item : selected) {
        if (auto *arrow = dynamic_cast<ArrowItem *>(item)) {
            arrowsToDelete.append(arrow);
        } else if (auto *node = dynamic_cast<DiagramNode *>(item)) {
            nodesToDelete.append(node);
        }
    }

    for (DiagramNode *node : nodesToDelete) {
        for (ArrowItem *arrow : node->getArrows()) {
            if (!arrowsToDelete.contains(arrow)) {
                arrowsToDelete.append(arrow);
            }
        }
    }

    for (ArrowItem *arrow : arrowsToDelete) {
        removeItem(arrow);
        delete arrow;
    }
    for (DiagramNode *node : nodesToDelete) {
        removeItem(node);
        delete node;
    }
}

void DiagramScene::clearAll() {
    connectStartNode = nullptr;
    tempLine = nullptr;
    clear();
}

void DiagramScene::cancelConnection() {
    connectStartNode = nullptr;
    if (tempLine) {
        removeItem(tempLine);
        delete tempLine;
        tempLine = nullptr;
    }
}

void DiagramScene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    if (event->button() == Qt::LeftButton && mode == Mode::Connect) {
        QGraphicsItem *clicked = itemAt(event->scenePos(), QTransform());
        auto *node = dynamic_cast<DiagramNode *>(clicked);

        if (!node) {
            cancelConnection();
            return;
        }

        if (!connectStartNode) {
            connectStartNode = node;
            tempLine = addLine(QLineF(node->scenePos(), event->scenePos()),
                               QPen(Qt::darkGray, 1.5, Qt::DashLine));
            tempLine->setZValue(-2);
        } else {
            if (node != connectStartNode) {
                addArrow(connectStartNode, node, currentArrowType);
            }
            cancelConnection();
        }
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

void DiagramScene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    if (mode == Mode::Connect && tempLine && connectStartNode) {
        tempLine->setLine(QLineF(connectStartNode->scenePos(), event->scenePos()));
        return;
    }
    QGraphicsScene::mouseMoveEvent(event);
}

void DiagramScene::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Delete) {
        deleteSelected();
        return;
    }
    QGraphicsScene::keyPressEvent(event);
}