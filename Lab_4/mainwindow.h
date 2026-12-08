#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "canvaswidget.h"
#include <QMainWindow>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
private:
    CanvasWidget *canvas;
};
#endif // MAINWINDOW_H
