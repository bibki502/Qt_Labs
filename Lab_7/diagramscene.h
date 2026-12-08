#ifndef DIAGRAMSCENE_H
#define DIAGRAMSCENE_H

#include "diagramitems.h"
#include <QGraphicsScene>

class DiagramScene : public QGraphicsScene {
    Q_OBJECT

public:
    enum class Mode {
        Select,
        Connect
    };

    explicit DiagramScene(QObject *parent = nullptr);

    void setSelectMode();
    void setConnectMode(ArrowType type);

    UmlClassItem *addUmlClass(const QPointF &pos,
                              const QString &name = "ClassName",
                              const QString &fields = "- id: int",
                              const QString &methods = "+ run(): void");
    FlowchartItem *addFlowBlock(const QPointF &pos, FlowBlockType type,
                                const QString &text = "");
    ArrowItem *addArrow(DiagramNode *from, DiagramNode *to, ArrowType type);

    void deleteSelected();
    void clearAll();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void cancelConnection();

    Mode mode = Mode::Select;
    ArrowType currentArrowType = ArrowType::Association;
    DiagramNode *connectStartNode = nullptr;
    QGraphicsLineItem *tempLine = nullptr;
};

#endif // DIAGRAMSCENE_H