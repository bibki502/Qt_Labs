#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class DiagramScene;
class QGraphicsView;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void importFlowchartFromCode();
    void importUmlFromCode();

private:
    DiagramScene *scene;
    QGraphicsView *view;
    int spawnCounter = 0;
};

#endif // MAINWINDOW_H