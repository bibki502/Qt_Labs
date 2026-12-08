#include "mainwindow.h"
#include "canvaswidget.h"

#include <QAction>
#include <QStatusBar>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("ЛР 4 — Построитель блок-схем (QWidget + QPainter)");
    resize(900, 650);

    canvas = new CanvasWidget(this);
    setCentralWidget(canvas);

    QToolBar *toolbar = addToolBar("Инструменты");

    QAction *arrowAct = new QAction("Стрелка", this);
    arrowAct->setCheckable(true);
    connect(arrowAct, &QAction::toggled, canvas, &CanvasWidget::setConnectMode);

    auto addBlockAction = [&](const QString &title, BlockType type) {
        QAction *act = toolbar->addAction(title);
        connect(act, &QAction::triggered, this, [=]() {
            arrowAct->setChecked(false);
            canvas->addBlock(type);
        });
    };

    addBlockAction("Начало/Конец", BlockType::StartEnd);
    addBlockAction("Действие", BlockType::Process);
    addBlockAction("Условие", BlockType::Decision);
    addBlockAction("Ввод/Вывод", BlockType::InputOutput);

    toolbar->addSeparator();
    toolbar->addAction(arrowAct);
    toolbar->addSeparator();

    QAction *delAct = toolbar->addAction("Удалить");
    connect(delAct, &QAction::triggered, canvas, &CanvasWidget::deleteSelected);

    QAction *clearAct = toolbar->addAction("Очистить");
    connect(clearAct, &QAction::triggered, canvas, &CanvasWidget::clearAll);
}