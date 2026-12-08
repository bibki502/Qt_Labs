#include "mainwindow.h"
#include "cflowimporter.h"
#include "diagramscene.h"
#include "umlcodeimporter.h"

#include <QAction>
#include <QActionGroup>
#include <QFileDialog>
#include <QGraphicsView>
#include <QMessageBox>
#include <QPainter>
#include <QStatusBar>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("ЛР 8 — UML и блок-схемы по коду (cflow + lex/yacc)");
    resize(1100, 750);

    scene = new DiagramScene(this);
    view = new QGraphicsView(scene, this);
    view->setRenderHint(QPainter::Antialiasing, true);
    view->setDragMode(QGraphicsView::RubberBandDrag);
    setCentralWidget(view);

    QToolBar *umlBar = addToolBar("UML и стрелки");

    QActionGroup *modeGroup = new QActionGroup(this);
    modeGroup->setExclusive(true);

    QAction *selectAct = umlBar->addAction("Выбор");
    selectAct->setCheckable(true);
    selectAct->setChecked(true);
    modeGroup->addAction(selectAct);
    connect(selectAct, &QAction::triggered, this, [this]() {
        scene->setSelectMode();
        view->setDragMode(QGraphicsView::RubberBandDrag);
    });

    umlBar->addSeparator();

    QAction *addClassAct = umlBar->addAction("+ UML Класс");
    connect(addClassAct, &QAction::triggered, this, [this, selectAct]() {
        selectAct->trigger();
        double offset = (spawnCounter % 8) * 30.0;
        spawnCounter++;
        scene->addUmlClass(QPointF(180 + offset, 140 + offset),
                           QString("Class%1").arg(spawnCounter));
    });

    umlBar->addSeparator();

    auto addArrowMode = [&](const QString &title, ArrowType type) {
        QAction *act = umlBar->addAction(title);
        act->setCheckable(true);
        modeGroup->addAction(act);
        connect(act, &QAction::triggered, this, [this, type]() {
            scene->setConnectMode(type);
            view->setDragMode(QGraphicsView::NoDrag);
        });
    };

    addArrowMode("Стрелка / Ассоциация (→)", ArrowType::Association);
    addArrowMode("Наследование (▷)", ArrowType::Inheritance);
    addArrowMode("Композиция (◆)", ArrowType::Composition);

    umlBar->addSeparator();

    QAction *delAct = umlBar->addAction("Удалить");
    connect(delAct, &QAction::triggered, scene, &DiagramScene::deleteSelected);

    QAction *clearAct = umlBar->addAction("Очистить");
    connect(clearAct, &QAction::triggered, scene, &DiagramScene::clearAll);

    // Вторая панель — блок-схемы и генерация из кода
    addToolBarBreak();
    QToolBar *flowBar = addToolBar("Блок-схема и импорт");

    auto addFlowAction = [&](const QString &title, FlowBlockType type) {
        QAction *act = flowBar->addAction(title);
        connect(act, &QAction::triggered, this, [this, selectAct, type]() {
            selectAct->trigger();
            double offset = (spawnCounter % 8) * 30.0;
            spawnCounter++;
            scene->addFlowBlock(QPointF(220 + offset, 180 + offset), type);
        });
    };

    addFlowAction("+ Начало/Конец", FlowBlockType::StartEnd);
    addFlowAction("+ Действие", FlowBlockType::Process);
    addFlowAction("+ Условие", FlowBlockType::Decision);
    addFlowAction("+ Ввод/Вывод", FlowBlockType::InputOutput);

    flowBar->addSeparator();

    QAction *cflowAct = flowBar->addAction("Блок-схема по коду (cflow)");
    connect(cflowAct, &QAction::triggered, this, &MainWindow::importFlowchartFromCode);

    QAction *umlCodeAct = flowBar->addAction("UML по коду (lex/yacc)");
    connect(umlCodeAct, &QAction::triggered, this, &MainWindow::importUmlFromCode);

    statusBar()->showMessage(
        "Импорт: cflow строит блок-схему по C-файлу | lex/yacc строит UML-диаграмму по C++ файлу");
}

void MainWindow::importFlowchartFromCode() {
    QString filePath = QFileDialog::getOpenFileName(
        this, "Выберите C-файл для cflow", "", "C файлы (*.c *.h);;Все файлы (*)");
    if (filePath.isEmpty()) {
        return;
    }

    QString err;
    if (!CflowImporter::buildFromFile(filePath, scene, this, &err)) {
        QMessageBox::warning(this, "Ошибка cflow", err);
    }
}

void MainWindow::importUmlFromCode() {
    QString filePath = QFileDialog::getOpenFileName(
        this, "Выберите C++ файл для UML-парсера", "",
        "C++ файлы (*.h *.hpp *.cpp);;Все файлы (*)");
    if (filePath.isEmpty()) {
        return;
    }

    QString err;
    if (!UmlCodeImporter::buildFromFile(filePath, scene, this, &err)) {
        QMessageBox::warning(this, "Ошибка UML-парсера", err);
    }
}