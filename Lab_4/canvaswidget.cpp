#include "canvaswidget.h"

#include <QInputDialog>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>

CanvasWidget::CanvasWidget(QWidget *parent) : QWidget(parent) {
    setMinimumSize(600, 400);
}

CanvasWidget::~CanvasWidget() {
    for (Block *b : blocks) {
        delete b;
    }
}

void CanvasWidget::addBlock(BlockType type) {
    int offset = (blocks.size() % 8) * 25;
    QRect rect(80 + offset, 60 + offset, 150, 65);
    QString defaultText;

    switch (type) {
    case BlockType::StartEnd:
        defaultText = "Начало";
        rect.setHeight(55);
        break;
    case BlockType::Process:
        defaultText = "Действие";
        break;
    case BlockType::Decision:
        defaultText = "Условие?";
        rect.setSize(QSize(160, 80));
        break;
    case BlockType::InputOutput:
        defaultText = "Ввод / Вывод";
        break;
    }

    Block *block = new Block(type, rect, defaultText);
    blocks.append(block);
    selectedBlock = block;
    update();
}

void CanvasWidget::setConnectMode(bool enabled) {
    connectMode = enabled;
    connectFrom = nullptr;
    setCursor(enabled ? Qt::CrossCursor : Qt::ArrowCursor);
    update();
}

void CanvasWidget::deleteSelected() {
    if (!selectedBlock) {
        return;
    }

    Block *target = selectedBlock;
    connections.erase(
        std::remove_if(connections.begin(), connections.end(),
                       [target](const Connection &c) {
                           return c.from == target || c.to == target;
                       }),
        connections.end());

    blocks.removeOne(target);
    delete target;

    selectedBlock = nullptr;
    draggingBlock = nullptr;
    connectFrom = nullptr;
    update();
}

void CanvasWidget::clearAll() {
    connections.clear();
    for (Block *b : blocks) {
        delete b;
    }
    blocks.clear();
    selectedBlock = nullptr;
    draggingBlock = nullptr;
    connectFrom = nullptr;
    update();
}

Block *CanvasWidget::findBlockAt(const QPoint &pos) const {
    for (int i = blocks.size() - 1; i >= 0; --i) {
        if (blocks[i]->contains(pos)) {
            return blocks[i];
        }
    }
    return nullptr;
}

void CanvasWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), Qt::white);

    // Сначала стрелки, потом блоки поверх них
    for (const Connection &conn : connections) {
        conn.draw(painter);
    }

    for (Block *block : blocks) {
        block->draw(painter, block == selectedBlock, block == connectFrom);
    }
}

void CanvasWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }

    Block *clicked = findBlockAt(event->pos());

    if (connectMode) {
        if (clicked) {
            if (!connectFrom) {
                connectFrom = clicked;
            } else if (clicked != connectFrom) {
                connections.append(Connection(connectFrom, clicked));
                connectFrom = nullptr;
            }
        } else {
            connectFrom = nullptr;
        }
    } else {
        selectedBlock = clicked;
        draggingBlock = clicked;
        lastMousePos = event->pos();
    }

    update();
}

void CanvasWidget::mouseMoveEvent(QMouseEvent *event) {
    if (!connectMode && draggingBlock && (event->buttons() & Qt::LeftButton)) {
        QPoint delta = event->pos() - lastMousePos;
        draggingBlock->moveBy(delta);
        lastMousePos = event->pos();
        update();
    }
}

void CanvasWidget::mouseReleaseEvent(QMouseEvent *) {
    draggingBlock = nullptr;
}

void CanvasWidget::mouseDoubleClickEvent(QMouseEvent *event) {
    Block *clicked = findBlockAt(event->pos());
    if (!clicked) {
        return;
    }

    bool ok = false;
    QString newText = QInputDialog::getText(
        this, "Редактировать блок", "Текст блока:",
        QLineEdit::Normal, clicked->text, &ok);

    if (ok) {
        clicked->text = newText;
        update();
    }
}