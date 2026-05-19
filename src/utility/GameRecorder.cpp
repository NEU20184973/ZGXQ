#include "GameRecorder.h"
#include "model/GameState.h"
#include "model/ChessBoard.h"
#include "utility/Logger.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>

namespace ZGXQ {

GameRecorder::GameRecorder(GameState *state, QObject *parent)
    : QObject(parent), m_state(state) {
    connect(m_state, &GameState::boardChanged, this, &GameRecorder::recordMove);
    connect(m_state, &GameState::gameOver, this, &GameRecorder::onGameOver);
}

QString GameRecorder::recordDir() {
    QString baseDir;
#ifdef Q_OS_WIN
    baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#else
    baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#endif
    QString fenDir = QDir(baseDir).filePath("fen");
    QDir().mkpath(fenDir);
    return fenDir;
}

QStringList GameRecorder::savedGames() {
    QDir dir(recordDir());
    QStringList files = dir.entryList({"*.fen", "*.pgn"}, QDir::Files, QDir::Time);
    QStringList result;
    for (const auto &f : files)
        result.append(dir.filePath(f));
    return result;
}

void GameRecorder::newGame() {
    m_initialFen = m_state->board().toFen();
    m_moves.clear();
    m_recording = true;
    Logger::info(QStringLiteral("棋谱记录开始 — 初始 FEN: %1").arg(m_initialFen));
}

void GameRecorder::recordMove() {
    if (!m_recording) return;
    if (m_state->result() != GameResult::None) return;

    // 从上一步走子记录中提取 UCCI 走子串
    auto last = m_state->lastMove();
    if (!last) return;

    QString ucci = ChessBoard::toUcciCoord(last->fromRow, last->fromCol)
                 + ChessBoard::toUcciCoord(last->toRow,   last->toCol);
    if (m_moves.isEmpty() || m_moves.last() != ucci) {
        m_moves.append(ucci);
        Logger::debug(QStringLiteral("记录走子: %1").arg(ucci));
    }
}

void GameRecorder::onGameOver() {
    if (!m_recording) return;
    m_recording = false;
    saveToFile();
}

void GameRecorder::saveToFile() {
    if (m_moves.isEmpty()) return;

    QString dir = recordDir();
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString filename = QStringLiteral("game_%1.fen").arg(timestamp);
    QString filePath = QDir(dir).filePath(filename);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        Logger::error(QStringLiteral("无法保存棋谱: %1").arg(filePath));
        return;
    }

    QTextStream stream(&file);
    stream << QStringLiteral("# ZGXQ 棋谱记录\n");
    stream << QStringLiteral("# 时间: %1\n").arg(
        QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    stream << QStringLiteral("# 结果: %1\n").arg(m_state->resultText());
    stream << m_initialFen << "\n";           // 初始 FEN
    for (const auto &m : m_moves) {
        stream << m << "\n";                   // UCCI 走子序列
    }
    file.close();

    Logger::info(QStringLiteral("棋谱已保存: %1 (%2 步)").arg(filename).arg(m_moves.size()));
}

} // namespace ZGXQ
