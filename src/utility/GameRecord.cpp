#include "GameRecord.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QDirIterator>
#include <algorithm>

namespace ZGXQ {

QString GameRecord::recordDir() {
    // 与 Logger 同级：%APPDATA%/ZGXQ/fen/
#ifdef Q_OS_WIN
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#else
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#endif
    QString dir = QDir(base).filePath("fen");
    QDir().mkpath(dir);
    return dir;
}

QStringList GameRecord::listFiles() {
    QString dir = recordDir();
    QStringList files;
    QDirIterator it(dir, QStringList() << QStringLiteral("*") + EXT,
                    QDir::Files, QDirIterator::NoIteratorFlags);
    while (it.hasNext()) {
        files.append(it.next());
    }
    // 按修改时间降序（最新的在前）
    std::sort(files.begin(), files.end(), [](const QString &a, const QString &b) {
        return QFileInfo(a).lastModified() > QFileInfo(b).lastModified();
    });
    return files;
}

QString GameRecord::serialize(const GameData &data) {
    QString out;
    out += QStringLiteral("[Date] %1\n").arg(data.dateTime);
    out += QStringLiteral("[Mode] %1\n").arg(data.mode);
    out += QStringLiteral("[Player] %1\n").arg(data.playerSide);
    if (!data.difficulty.isEmpty())
        out += QStringLiteral("[Difficulty] %1\n").arg(data.difficulty);
    out += QStringLiteral("[Result] %1\n").arg(data.result);
    out += QStringLiteral("[FEN] %1\n").arg(data.initialFen);
    out += QStringLiteral("[Moves]\n");
    for (const auto &m : data.moves)
        out += m + "\n";
    return out;
}

GameData GameRecord::parse(const QString &content) {
    GameData data;
    QStringList lines = content.split('\n', Qt::SkipEmptyParts);
    bool inMoves = false;
    for (const auto &line : lines) {
        if (line.startsWith("[Date] "))        data.dateTime    = line.mid(7).trimmed();
        else if (line.startsWith("[Mode] "))   data.mode        = line.mid(7).trimmed();
        else if (line.startsWith("[Player] ")) data.playerSide  = line.mid(9).trimmed();
        else if (line.startsWith("[Difficulty] ")) data.difficulty = line.mid(13).trimmed();
        else if (line.startsWith("[Result] ")) data.result      = line.mid(9).trimmed();
        else if (line.startsWith("[FEN] "))    data.initialFen  = line.mid(6).trimmed();
        else if (line.startsWith("[Moves]"))   inMoves = true;
        else if (inMoves && !line.trimmed().isEmpty())
            data.moves.append(line.trimmed());
    }
    return data;
}

bool GameRecord::save(const GameData &data) {
    QString dir = recordDir();
    // 文件名：日期时间 + 序号
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString path = QDir(dir).filePath(timestamp + EXT);
    // 如果重名则加序号
    int seq = 1;
    while (QFileInfo::exists(path)) {
        path = QDir(dir).filePath(
            QStringLiteral("%1_%2%3").arg(timestamp).arg(seq++).arg(EXT));
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    file.write(serialize(data).toUtf8());
    file.close();
    return true;
}

GameData GameRecord::load(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    QString content = QString::fromUtf8(file.readAll());
    file.close();
    return parse(content);
}

bool GameRecord::remove(const QString &filePath) {
    return QFile::remove(filePath);
}

} // namespace ZGXQ
