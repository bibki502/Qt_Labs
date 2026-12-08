#include "cflowimporter.h"
#include "diagramscene.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QMap>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <algorithm>

QString CflowImporter::findCflowExecutable(QWidget *parent) {
    static QString cachedPath;
    if (!cachedPath.isEmpty() && QFileInfo::exists(cachedPath)) {
        return cachedPath;
    }

    QString found = QStandardPaths::findExecutable("cflow");
    if (!found.isEmpty()) {
        cachedPath = found;
        return cachedPath;
    }

    const QStringList candidates = {
        "C:/msys64/usr/bin/cflow.exe",
        "D:/msys64/usr/bin/cflow.exe",
        "C:/msys32/usr/bin/cflow.exe"
    };
    for (const QString &path : candidates) {
        if (QFileInfo::exists(path)) {
            cachedPath = path;
            return cachedPath;
        }
    }

    QString chosen = QFileDialog::getOpenFileName(
        parent, "Укажите путь к cflow.exe", "C:/msys64/usr/bin",
        "Исполняемые файлы (*.exe);;Все файлы (*)");
    if (!chosen.isEmpty()) {
        cachedPath = chosen;
    }
    return cachedPath;
}

static FlowBlockType guessBlockType(const QString &funcName, int depth) {
    if (depth == 0) {
        return FlowBlockType::StartEnd;
    }
    QString lower = funcName.toLower();
    if (lower.contains("print") || lower.contains("scan") ||
        lower.contains("read") || lower.contains("write") ||
        lower.contains("input") || lower.contains("output") ||
        lower.contains("puts") || lower.contains("gets")) {
        return FlowBlockType::InputOutput;
    }
    if (lower.contains("check") || lower.startsWith("is") ||
        lower.startsWith("has") || lower.contains("compare") ||
        lower.contains("validate")) {
        return FlowBlockType::Decision;
    }
    return FlowBlockType::Process;
}

bool CflowImporter::buildFromFile(const QString &cFilePath, DiagramScene *scene,
                                  QWidget *parent, QString *errorMsg) {
    QString cflowPath = findCflowExecutable(parent);
    if (cflowPath.isEmpty()) {
        if (errorMsg) *errorMsg = "Не найден cflow.exe.";
        return false;
    }

    QFileInfo fileInfo(cFilePath);
    QProcess proc;
    proc.setWorkingDirectory(fileInfo.absolutePath());

    // Добавляем папку cflow в PATH, чтобы подхватилась msys-2.0.dll
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QString cflowDir = QFileInfo(cflowPath).absolutePath();
    env.insert("PATH", cflowDir + ";" + env.value("PATH"));
    proc.setProcessEnvironment(env);

    proc.start(cflowPath, QStringList() << fileInfo.fileName());
    if (!proc.waitForStarted(5000)) {
        if (errorMsg) *errorMsg = "Не удалось запустить cflow: " + proc.errorString();
        return false;
    }
    if (!proc.waitForFinished(10000)) {
        proc.kill();
        if (errorMsg) *errorMsg = "Превышено время ожидания cflow.";
        return false;
    }

    QString output = QString::fromUtf8(proc.readAllStandardOutput());
    QString errOut = QString::fromUtf8(proc.readAllStandardError()).trimmed();

    if (output.trimmed().isEmpty()) {
        if (errorMsg) {
            *errorMsg = errOut.isEmpty()
            ? "cflow ничего не вернул. Проверьте, что в файле есть функции на C."
            : "Ошибка cflow:\n" + errOut;
        }
        return false;
    }

    scene->clearAll();

    QMap<int, FlowchartItem *> lastAtDepth;
    QStringList lines = output.split('\n');
    int row = 0;
    double maxX = 1200.0;
    double maxY = 800.0;

    for (QString line : lines) {
        line.remove('\r');
        if (line.trimmed().isEmpty()) {
            continue;
        }

        int spaces = 0;
        while (spaces < line.size() && line[spaces] == ' ') {
            spaces++;
        }
        int depth = spaces / 4; // стандартный отступ GNU cflow — 4 пробела

        QString trimmed = line.trimmed();
        int cutPos = trimmed.indexOf('(');
        QString funcName = (cutPos > 0) ? trimmed.left(cutPos + 1) + ")"
                                        : trimmed.section(' ', 0, 0);

        double x = 180.0 + depth * 230.0;
        double y = 80.0 + row * 95.0;
        row++;

        maxX = std::max(maxX, x + 260.0);
        maxY = std::max(maxY, y + 140.0);

        FlowBlockType type = guessBlockType(funcName, depth);
        FlowchartItem *node = scene->addFlowBlock(QPointF(x, y), type, funcName);

        if (depth > 0 && lastAtDepth.contains(depth - 1)) {
            scene->addArrow(lastAtDepth[depth - 1], node, ArrowType::Association);
        }
        lastAtDepth[depth] = node;
    }

    scene->setSceneRect(0, 0, maxX, maxY);
    return true;
}