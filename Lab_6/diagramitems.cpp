#include "diagramitems.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFontMetrics>
#include <QFormLayout>
#include <QGraphicsSceneMouseEvent>
#include <QInputDialog>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPathStroker>
#include <QPen>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

// ==================== DiagramNode ====================

DiagramNode::DiagramNode(QGraphicsItem *parent)
    : QGraphicsItem(parent), rect(-80, -40, 160, 80) {
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
}

DiagramNode::~DiagramNode() {
    for (ArrowItem *arrow : arrows) {
        arrow->detachNode(this);
    }
}

QRectF DiagramNode::boundingRect() const {
    return rect;
}

void DiagramNode::addArrow(ArrowItem *arrow) {
    if (!arrows.contains(arrow)) {
        arrows.append(arrow);
    }
}

void DiagramNode::removeArrow(ArrowItem *arrow) {
    arrows.removeOne(arrow);
}

QList<ArrowItem *> DiagramNode::getArrows() const {
    return arrows;
}

QVariant DiagramNode::itemChange(GraphicsItemChange change, const QVariant &value) {
    if (change == ItemPositionHasChanged) {
        updateArrows();
    }
    return QGraphicsItem::itemChange(change, value);
}

void DiagramNode::updateArrows() {
    for (ArrowItem *arrow : arrows) {
        arrow->updatePosition();
    }
}

// ==================== UmlClassItem ====================

UmlClassItem::UmlClassItem(const QString &name, const QString &fields,
                           const QString &methods, QGraphicsItem *parent)
    : DiagramNode(parent), className(name), fieldsText(fields), methodsText(methods) {
    updateSize();
}

void UmlClassItem::setData(const QString &name, const QString &fields, const QString &methods) {
    className = name;
    fieldsText = fields;
    methodsText = methods;
    updateSize();
    update();
}

void UmlClassItem::updateSize() {
    QFont titleFont;
    titleFont.setBold(true);
    QFont bodyFont;

    QFontMetrics titleFm(titleFont);
    QFontMetrics bodyFm(bodyFont);

    int maxW = std::max(160, titleFm.boundingRect(className).width() + 30);

    auto measureBlock = [&](const QString &text, double &outHeight) {
        QStringList lines = text.split('\n');
        int count = std::max(1, static_cast<int>(lines.size()));
        for (const QString &line : lines) {
            maxW = std::max(maxW, bodyFm.boundingRect(line).width() + 24);
        }
        outHeight = std::max(28.0, count * bodyFm.lineSpacing() + 14.0);
    };

    headerHeight = titleFm.lineSpacing() + 14.0;
    double methodsHeight = 28.0;
    measureBlock(fieldsText, fieldsHeight);
    measureBlock(methodsText, methodsHeight);

    double totalH = headerHeight + fieldsHeight + methodsHeight;

    prepareGeometryChange();
    rect = QRectF(-maxW / 2.0, -totalH / 2.0, maxW, totalH);
    updateArrows();
}

void UmlClassItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) {
    QPen borderPen(isSelected() ? Qt::blue : Qt::black, isSelected() ? 2.5 : 1.5);
    painter->setPen(borderPen);
    painter->setBrush(Qt::white);
    painter->drawRect(rect);

    QRectF headerRect(rect.left(), rect.top(), rect.width(), headerHeight);
    painter->fillRect(headerRect.adjusted(1, 1, -1, 0), QColor(232, 240, 255));
    painter->drawLine(headerRect.bottomLeft(), headerRect.bottomRight());

    QFont titleFont = painter->font();
    titleFont.setBold(true);
    painter->setFont(titleFont);
    painter->setPen(Qt::black);
    painter->drawText(headerRect.adjusted(6, 2, -6, -2), Qt::AlignCenter, className);

    QFont bodyFont = painter->font();
    bodyFont.setBold(false);
    painter->setFont(bodyFont);

    QRectF fieldsRect(rect.left(), headerRect.bottom(), rect.width(), fieldsHeight);
    painter->drawText(fieldsRect.adjusted(8, 5, -8, -5),
                      Qt::AlignLeft | Qt::AlignVCenter, fieldsText);

    painter->setPen(borderPen);
    painter->drawLine(fieldsRect.bottomLeft(), fieldsRect.bottomRight());

    QRectF methodsRect(rect.left(), fieldsRect.bottom(),
                       rect.width(), rect.bottom() - fieldsRect.bottom());
    painter->setPen(Qt::black);
    painter->drawText(methodsRect.adjusted(8, 5, -8, -5),
                      Qt::AlignLeft | Qt::AlignVCenter, methodsText);
}

void UmlClassItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) {
    QDialog dlg;
    dlg.setWindowTitle("Редактировать UML-класс");
    dlg.resize(320, 260);

    QLineEdit *nameEdit = new QLineEdit(className, &dlg);
    QPlainTextEdit *fieldsEdit = new QPlainTextEdit(fieldsText, &dlg);
    QPlainTextEdit *methodsEdit = new QPlainTextEdit(methodsText, &dlg);

    QFormLayout *form = new QFormLayout;
    form->addRow("Имя класса:", nameEdit);
    form->addRow("Поля:", fieldsEdit);
    form->addRow("Методы:", methodsEdit);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    QVBoxLayout *layout = new QVBoxLayout(&dlg);
    layout->addLayout(form);
    layout->addWidget(buttons);

    if (dlg.exec() == QDialog::Accepted) {
        setData(nameEdit->text().trimmed().isEmpty() ? "ClassName" : nameEdit->text().trimmed(),
                fieldsEdit->toPlainText().trimmed(),
                methodsEdit->toPlainText().trimmed());
    }
    event->accept();
}

// ==================== FlowchartItem ====================

FlowchartItem::FlowchartItem(FlowBlockType type, const QString &text, QGraphicsItem *parent)
    : DiagramNode(parent), blockType(type), blockText(text) {
    if (blockText.isEmpty()) {
        switch (blockType) {
        case FlowBlockType::StartEnd:
            blockText = "Начало";
            break;
        case FlowBlockType::Process:
            blockText = "Действие";
            break;
        case FlowBlockType::Decision:
            blockText = "Условие?";
            break;
        case FlowBlockType::InputOutput:
            blockText = "Ввод / Вывод";
            break;
        }
    }
    updateSize();
}

void FlowchartItem::setText(const QString &text) {
    blockText = text;
    updateSize();
    update();
}

void FlowchartItem::updateSize() {
    QFontMetrics fm(QFont{});
    int textW = fm.boundingRect(blockText).width();

    double w = 150.0;
    double h = 64.0;

    switch (blockType) {
    case FlowBlockType::StartEnd:
        w = std::max(140.0, textW + 44.0);
        h = 54.0;
        break;
    case FlowBlockType::Process:
        w = std::max(150.0, textW + 34.0);
        h = 62.0;
        break;
    case FlowBlockType::Decision:
        w = std::max(160.0, textW + 76.0);
        h = 80.0;
        break;
    case FlowBlockType::InputOutput:
        w = std::max(160.0, textW + 58.0);
        h = 62.0;
        break;
    }

    prepareGeometryChange();
    rect = QRectF(-w / 2.0, -h / 2.0, w, h);
    updateArrows();
}

void FlowchartItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) {
    QPen borderPen(isSelected() ? Qt::blue : Qt::black, isSelected() ? 2.5 : 1.8);
    painter->setPen(borderPen);
    painter->setBrush(QColor(245, 250, 240));

    switch (blockType) {
    case FlowBlockType::StartEnd:
        painter->drawRoundedRect(rect, rect.height() / 2.0, rect.height() / 2.0);
        break;

    case FlowBlockType::Process:
        painter->drawRect(rect);
        break;

    case FlowBlockType::Decision: {
        QPolygonF diamond;
        diamond << QPointF(rect.center().x(), rect.top())
                << QPointF(rect.right(), rect.center().y())
                << QPointF(rect.center().x(), rect.bottom())
                << QPointF(rect.left(), rect.center().y());
        painter->drawPolygon(diamond);
        break;
    }

    case FlowBlockType::InputOutput: {
        double skew = 18.0;
        QPolygonF para;
        para << QPointF(rect.left() + skew, rect.top())
             << QPointF(rect.right(), rect.top())
             << QPointF(rect.right() - skew, rect.bottom())
             << QPointF(rect.left(), rect.bottom());
        painter->drawPolygon(para);
        break;
    }
    }

    painter->setPen(Qt::black);
    painter->drawText(rect.adjusted(16, 6, -16, -6),
                      Qt::AlignCenter | Qt::TextWordWrap, blockText);
}

void FlowchartItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) {
    bool ok = false;
    QString newText = QInputDialog::getText(
        nullptr, "Редактировать блок", "Текст блока:",
        QLineEdit::Normal, blockText, &ok);

    if (ok) {
        setText(newText);
    }
    event->accept();
}

// ==================== ArrowItem ====================

static QPointF rectEdgePoint(const QRectF &r, const QPointF &from) {
    QPointF c = r.center();
    double dx = from.x() - c.x();
    double dy = from.y() - c.y();
    if (dx == 0.0 && dy == 0.0) {
        return c;
    }
    double hw = r.width() / 2.0;
    double hh = r.height() / 2.0;
    double sx = (dx == 0.0) ? 1e9 : std::abs(hw / dx);
    double sy = (dy == 0.0) ? 1e9 : std::abs(hh / dy);
    double scale = std::min(sx, sy);
    return QPointF(c.x() + dx * scale, c.y() + dy * scale);
}

ArrowItem::ArrowItem(DiagramNode *start, DiagramNode *end, ArrowType type,
                     QGraphicsItem *parent)
    : QGraphicsLineItem(parent), startNode(start), endNode(end), arrowType(type) {
    setZValue(-1);
    setFlag(ItemIsSelectable, true);
    setPen(QPen(Qt::black, 2));

    if (startNode) {
        startNode->addArrow(this);
    }
    if (endNode) {
        endNode->addArrow(this);
    }
    updatePosition();
}

ArrowItem::~ArrowItem() {
    if (startNode) {
        startNode->removeArrow(this);
    }
    if (endNode) {
        endNode->removeArrow(this);
    }
}

void ArrowItem::detachNode(DiagramNode *node) {
    if (startNode == node) {
        startNode = nullptr;
    }
    if (endNode == node) {
        endNode = nullptr;
    }
}

void ArrowItem::updatePosition() {
    if (!startNode || !endNode) {
        return;
    }

    prepareGeometryChange();

    QRectF startRect = startNode->mapRectToScene(startNode->boundingRect());
    QRectF endRect = endNode->mapRectToScene(endNode->boundingRect());

    QPointF p1 = rectEdgePoint(startRect, endRect.center());
    QPointF p2 = rectEdgePoint(endRect, startRect.center());
    setLine(QLineF(p1, p2));

    arrowHead.clear();
    if (line().length() < 1.0) {
        return;
    }

    double angle = std::atan2(p1.y() - p2.y(), p1.x() - p2.x());
    double size = 14.0;
    double spread = 0.45;

    QPointF a1 = p2 + QPointF(std::cos(angle + spread) * size,
                              std::sin(angle + spread) * size);
    QPointF a2 = p2 + QPointF(std::cos(angle - spread) * size,
                              std::sin(angle - spread) * size);

    if (arrowType == ArrowType::Composition) {
        QPointF back = p2 + QPointF(std::cos(angle) * size * 1.8,
                                    std::sin(angle) * size * 1.8);
        arrowHead << p2 << a1 << back << a2;
    } else {
        arrowHead << p2 << a1 << a2;
    }

    update();
}

QRectF ArrowItem::boundingRect() const {
    return QGraphicsLineItem::boundingRect().adjusted(-20, -20, 20, 20);
}

QPainterPath ArrowItem::shape() const {
    QPainterPath base;
    base.moveTo(line().p1());
    base.lineTo(line().p2());

    QPainterPathStroker stroker;
    stroker.setWidth(12);
    QPainterPath path = stroker.createStroke(base);
    path.addPolygon(arrowHead);
    return path;
}

void ArrowItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) {
    if (!startNode || !endNode || line().length() < 1.0) {
        return;
    }

    QColor color = isSelected() ? Qt::blue : Qt::black;
    painter->setPen(QPen(color, isSelected() ? 2.5 : 2.0));
    painter->drawLine(line());

    if (arrowHead.size() < 3) {
        return;
    }

    switch (arrowType) {
    case ArrowType::Association:
        painter->drawLine(arrowHead[0], arrowHead[1]);
        painter->drawLine(arrowHead[0], arrowHead[2]);
        break;
    case ArrowType::Inheritance:
        painter->setBrush(Qt::white);
        painter->drawPolygon(arrowHead);
        break;
    case ArrowType::Composition:
        painter->setBrush(color);
        painter->drawPolygon(arrowHead);
        break;
    }
}