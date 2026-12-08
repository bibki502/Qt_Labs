#ifndef CANVASWIDGET_H
#define CANVASWIDGET_H

#include "flowchart.h"
#include <QVector>
#include <QWidget>

class CanvasWidget : public QWidget {
    Q_OBJECT

public:
    explicit CanvasWidget(QWidget *parent = nullptr);
    ~CanvasWidget() override;

    void addBlock(BlockType type);
    void setConnectMode(bool enabled);
    void deleteSelected();
    void clearAll();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    Block *findBlockAt(const QPoint &pos) const;

    QVector<Block *> blocks;
    QVector<Connection> connections;

    Block *selectedBlock = nullptr;
    Block *draggingBlock = nullptr;
    Block *connectFrom = nullptr;
    QPoint lastMousePos;
    bool connectMode = false;
};

#endif // CANVASWIDGET_H
