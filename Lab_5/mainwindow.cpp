#include "mainwindow.h"
#include "diagramscene.h"

#include <QAction>
#include <QActionGroup>
#include <QGraphicsView>
#include <QPainter>
#include <QStatusBar>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("ЛР 5 — Построитель UML-диаграмм (QGraphicsScene)");
    resize(1000, 700);

    scene = new DiagramScene(this);
    view = new QGraphicsView(scene, this);
    view->setRenderHint(QPainter::Antialiasing, true);
    view->setDragMode(QGraphicsView::RubberBandDrag);
    setCentralWidget(view);

    QToolBar *toolbar = addToolBar("Инструменты");

    QActionGroup *modeGroup = new QActionGroup(this);
    modeGroup->setExclusive(true);

    QAction *selectAct = toolbar->addAction("Выбор");
    selectAct->setCheckable(true);
    selectAct->setChecked(true);
    modeGroup->addAction(selectAct);
    connect(selectAct, &QAction::triggered, this, [this]() {
        scene->setSelectMode();
        view->setDragMode(QGraphicsView::RubberBandDrag);
    });

    toolbar->addSeparator();

    QAction *addClassAct = toolbar->addAction("+ UML Класс");
    connect(addClassAct, &QAction::triggered, this, [this, selectAct]() {
        selectAct->trigger();
        double offset = (spawnCounter % 8) * 30.0;
        spawnCounter++;
        scene->addUmlClass(QPointF(180 + offset, 140 + offset),
                           QString("Class%1").arg(spawnCounter));
    });

    toolbar->addSeparator();

    auto addArrowMode = [&](const QString &title, ArrowType type) {
        QAction *act = toolbar->addAction(title);
        act->setCheckable(true);
        modeGroup->addAction(act);
        connect(act, &QAction::triggered, this, [this, type]() {
            scene->setConnectMode(type);
            view->setDragMode(QGraphicsView::NoDrag);
        });
    };

    addArrowMode("Ассоциация (→)", ArrowType::Association);
    addArrowMode("Наследование (▷)", ArrowType::Inheritance);
    addArrowMode("Композиция (◆)", ArrowType::Composition);

    toolbar->addSeparator();

    QAction *delAct = toolbar->addAction("Удалить");
    connect(delAct, &QAction::triggered, scene, &DiagramScene::deleteSelected);

    QAction *clearAct = toolbar->addAction("Очистить");
    connect(clearAct, &QAction::triggered, scene, &DiagramScene::clearAll);

    statusBar()->showMessage(
        "Двойной клик по классу — редактировать | Delete — удалить выделенное | Стрелки — клик по двум классам");
}