#ifndef UMLCODEIMPORTER_H
#define UMLCODEIMPORTER_H

#include <QString>

class DiagramScene;
class QWidget;

class UmlCodeImporter {
public:
    static bool buildFromFile(const QString &cppFilePath, DiagramScene *scene,
                              QWidget *parent, QString *errorMsg = nullptr);

private:
    static QString findParserExecutable(QWidget *parent);
};

#endif // UMLCODEIMPORTER_H