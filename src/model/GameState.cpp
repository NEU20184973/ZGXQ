#include "GameState.h"
#include "utility/Logger.h"
#include <QRandomGenerator>

namespace ZGXQ {

GameState::GameState(QObject *parent) : QObject(parent) {}

void GameState::newGame() {
    m_board.reset();
    m_result = GameResult::None;
    m_moveHistory.clear();
    m_positionHistory.clear();
    // 记录初始局面
    m_positionHistory.append(m_board.zobristHash());
    emit boardChanged();
    emit turnChanged(m_board.currentPlayer());
}

void GameState::setMode(GameMode mode) {
    if (m_mode == mode) return;
    m_mode = mode;
    newGame();
    emit modeChanged(mode);
}

GameMode GameState::mode() const { return m_mode; }

void GameState::setPlayerSide(PlayerSide side) {
    m_playerSide = side;
    newGame();
}

PlayerSide GameState::playerSide() const { return m_playerSide; }

PieceColor GameState::playerColor() const {
    if (m_playerSide == PlayerSide::Random) {
        return (QRandomGenerator::global()->bounded(2) == 0)
            ? PieceColor::Red : PieceColor::Black;
    }
    return (m_playerSide == PlayerSide::Red) ? PieceColor::Red : PieceColor::Black;
}

PieceColor GameState::aiColor() const {
    return (playerColor() == PieceColor::Red) ? PieceColor::Black : PieceColor::Red;
}

bool GameState::makeMove(int fromRow, int fromCol, int toRow, int toCol) {
    if (m_result != GameResult::None) return false;

    auto piece = m_board.pieceAt(fromRow, fromCol);
    if (!piece) return false;
    if (piece->color != m_board.currentPlayer()) return false;
    if (!m_board.isValidMove(fromRow, fromCol, toRow, toCol)) return false;

    // 记录走子前的状态（用于悔棋）
    std::optional<ChessPiece> captured = m_board.pieceAt(toRow, toCol);
    MoveRecord rec{fromRow, fromCol, toRow, toCol, *piece, captured};
    m_moveHistory.push(rec);

    Logger::info(QStringLiteral("走子: %1%2 → %3%4")
        .arg(ChessBoard::toUcciCoord(fromRow, fromCol))
        .arg(ChessBoard::toUcciCoord(toRow, toCol)));
    m_board.movePiece(fromRow, fromCol, toRow, toCol);

    // 记录局面哈希（用于重复检测）
    m_positionHistory.append(m_board.zobristHash());

    // 检查游戏结束
    checkGameOver();
    if (m_result != GameResult::None) {
        Logger::info(QStringLiteral("游戏结束: %1").arg(resultText()));
    }
    emit boardChanged();
    emit turnChanged(m_board.currentPlayer());

    return true;
}

std::optional<MoveRecord> GameState::lastMove() const {
    if (m_moveHistory.isEmpty()) return std::nullopt;
    return m_moveHistory.top();
}

bool GameState::applyUcciMove(const QString &ucci) {
    // 解析 UCCI 坐标并执行
    int fr, fc, tr, tc;
    if (!ChessBoard::fromUcciCoord(ucci.mid(0, 2), fr, fc)) return false;
    if (!ChessBoard::fromUcciCoord(ucci.mid(2, 2), tr, tc)) return false;
    return makeMove(fr, fc, tr, tc);
}

bool GameState::undoMove() {
    if (m_moveHistory.isEmpty()) return false;
    if (m_result != GameResult::None) {
        // 允许在游戏结束后悔棋重来
        m_result = GameResult::None;
    }

    MoveRecord rec = m_moveHistory.pop();

    // 反向操作
    m_board.removePiece(rec.toRow, rec.toCol);
    m_board.placePiece(rec.fromRow, rec.fromCol, rec.moved);
    if (rec.captured) {
        m_board.placePiece(rec.toRow, rec.toCol, *rec.captured);
    }
    // 切换回原来的走子方
    m_board.setCurrentPlayer(rec.moved.color);

    // 移除最后的局面记录
    if (!m_positionHistory.isEmpty()) m_positionHistory.removeLast();

    emit boardChanged();
    emit turnChanged(m_board.currentPlayer());
    return true;
}

void GameState::resign() {
    if (m_result != GameResult::None) return;
    m_result = (m_board.currentPlayer() == PieceColor::Red)
        ? GameResult::BlackWin : GameResult::RedWin;
    emit gameOver(m_result);
    emit boardChanged();
}

ChessBoard &GameState::board() { return m_board; }
const ChessBoard &GameState::board() const { return m_board; }
GameResult GameState::result() const { return m_result; }

QString GameState::resultText() const {
    switch (m_result) {
    case GameResult::RedWin:  return QStringLiteral("红方胜！");
    case GameResult::BlackWin: return QStringLiteral("黑方胜！");
    case GameResult::Draw:    return QStringLiteral("和棋！");
    default: return QString();
    }
}

bool GameState::isDrawByRepetition() const {
    // 三次重复局面 → 和棋
    if (m_positionHistory.size() < 9) return false; // 最小需要至少3次重复
    quint64 last = m_positionHistory.last();
    int count = 0;
    for (auto h : m_positionHistory) {
        if (h == last) count++;
    }
    return count >= 3;
}

bool GameState::isDrawBySixtyMoveRule() const {
    // 中国象棋规则：自然限着为六十回合（120个半回合）未吃子判和
    return m_board.halfMoveClock() >= 120;
}

void GameState::checkGameOver() {
    // 被将死
    if (m_board.isCheckmate()) {
        m_result = (m_board.currentPlayer() == PieceColor::Red)
            ? GameResult::BlackWin : GameResult::RedWin;
        emit gameOver(m_result);
        return;
    }
    // 困毙（无子可走但未被将军 → 被困毙方输）
    if (!m_board.hasLegalMoves()) {
        m_result = (m_board.currentPlayer() == PieceColor::Red)
            ? GameResult::BlackWin : GameResult::RedWin;
        emit gameOver(m_result);
        return;
    }
    // 重复局面判和
    if (isDrawByRepetition()) {
        m_result = GameResult::Draw;
        emit gameOver(m_result);
        return;
    }
    // 五十回合规则
    if (isDrawBySixtyMoveRule()) {
        m_result = GameResult::Draw;
        emit gameOver(m_result);
        return;
    }
}

} // namespace ZGXQ
