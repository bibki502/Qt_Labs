#ifndef CFLOWIMPORTER_H
#define CFLOWIMPORTER_H

#include <QString>

class DiagramScene;
class QWidget;

class CflowImporter {
public:
    static bool buildFromFile(const QString &cFilePath, DiagramScene *scene,
                              QWidget *parent, QString *errorMsg = nullptr);

private:
    static QString findCflowExecutable(QWidget *parent);
};

#endif // CFLOWIMPORTER_H