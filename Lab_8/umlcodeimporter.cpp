#include "umlcodeimporter.h"
#include "diagramscene.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMap>
#include <QProcess>
#include <QRegularExpression>
#include <QStringList>
#include <QVector>
#include <algorithm>

struct ParsedClass {
    QString name;
    QStringList bases;
    QStringList fields;
    QStringList methods;
};

QString UmlCodeImporter::findParserExecutable(QWidget *parent) {
    static QString cachedPath;
    if (!cachedPath.isEmpty() && QFileInfo::exists(cachedPath)) {
        return cachedPath;
    }

    QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        appDir + "/uml_parser.exe",
        appDir + "/parser/uml_parser.exe",
        appDir + "/../parser/uml_parser.exe",
        appDir + "/../../parser/uml_parser.exe",
        QDir::currentPath() + "/parser/uml_parser.exe"
    };

    for (const QString &path : candidates) {
        if (QFileInfo::exists(path)) {
            cachedPath = QFileInfo(path).absoluteFilePath();
            return cachedPath;
        }
    }

    QString chosen = QFileDialog::getOpenFileName(
        parent, "Укажите путь к uml_parser.exe", "",
        "Исполняемые файлы (*.exe);;Все файлы (*)");
    if (!chosen.isEmpty()) {
        cachedPath = chosen;
    }
    return cachedPath;
}

bool UmlCodeImporter::buildFromFile(const QString &cppFilePath, DiagramScene *scene,
                                    QWidget *parent, QString *errorMsg) {
    QString parserPath = findParserExecutable(parent);
    if (parserPath.isEmpty()) {
        if (errorMsg) *errorMsg = "Не найден uml_parser.exe (соберите его из parser/uml.l и parser/uml.y).";
        return false;
    }

    QProcess proc;
    proc.setStandardInputFile(cppFilePath);
    proc.start(parserPath, QStringList());

    if (!proc.waitForStarted(5000)) {
        if (errorMsg) *errorMsg = "Не удалось запустить uml_parser.exe: " + proc.errorString();
        return false;
    }
    if (!proc.waitForFinished(10000)) {
        proc.kill();
        if (errorMsg) *errorMsg = "Превышено время ожидания парсера.";
        return false;
    }

    QString output = QString::fromUtf8(proc.readAllStandardOutput());
    QString errOut = QString::fromUtf8(proc.readAllStandardError()).trimmed();

    QVector<ParsedClass> classes;
    QStringList lines = output.split('\n');

    for (QString line : lines) {
        line = line.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (line.startsWith("CLASS ")) {
            ParsedClass cls;
            cls.name = line.mid(6).trimmed();
            classes.append(cls);
        } else if (!classes.isEmpty()) {
            if (line.startsWith("BASE ")) {
                classes.last().bases.append(line.mid(5).trimmed());
            } else if (line.startsWith("FIELD ")) {
                classes.last().fields.append(line.mid(6).trimmed());
            } else if (line.startsWith("METHOD ")) {
                classes.last().methods.append(line.mid(7).trimmed());
            }
        }
    }

    if (classes.isEmpty()) {
        if (errorMsg) {
            *errorMsg = errOut.isEmpty()
            ? "Классы в файле не найдены."
            : "Ошибка разбора:\n" + errOut;
        }
        return false;
    }

    scene->clearAll();

    QMap<QString, UmlClassItem *> itemsByName;
    int cols = 3;
    double maxX = 1200.0;
    double maxY = 800.0;

    for (int i = 0; i < classes.size(); ++i) {
        const ParsedClass &cls = classes[i];
        int col = i % cols;
        int row = i / cols;

        double x = 220.0 + col * 340.0;
        double y = 160.0 + row * 280.0;
        maxX = std::max(maxX, x + 280.0);
        maxY = std::max(maxY, y + 240.0);

        UmlClassItem *item = scene->addUmlClass(
            QPointF(x, y),
            cls.name,
            cls.fields.join('\n'),
            cls.methods.join('\n'));
        itemsByName[cls.name] = item;
    }

    // Протягиваем стрелки наследования и композиции
    for (const ParsedClass &cls : classes) {
        UmlClassItem *fromItem = itemsByName.value(cls.name, nullptr);
        if (!fromItem) continue;

        for (const QString &baseName : cls.bases) {
            UmlClassItem *baseItem = itemsByName.value(baseName, nullptr);
            if (baseItem && baseItem != fromItem) {
                scene->addArrow(fromItem, baseItem, ArrowType::Inheritance);
            }
        }

        for (const QString &fieldLine : cls.fields) {
            for (auto it = itemsByName.cbegin(); it != itemsByName.cend(); ++it) {
                if (it.key() == cls.name) continue;
                QRegularExpression re("\\b" + QRegularExpression::escape(it.key()) + "\\b");
                if (re.match(fieldLine).hasMatch()) {
                    scene->addArrow(it.value(), fromItem, ArrowType::Composition);
                }
            }
        }
    }

    scene->setSceneRect(0, 0, maxX, maxY);
    return true;
}