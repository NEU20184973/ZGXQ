#ifndef GAMESTATE_H
#define GAMESTATE_H

#include "ChessBoard.h"
#include <QObject>
#include <QStack>
#include <QVector>

namespace ZGXQ {

enum class GameMode {
    PvP,        // 人人对战
    PvAI,       // 人机对战
};

enum class PlayerSide {
    Red,
    Black,
    Random      // 随机（仅用于选择）
};

enum class GameResult {
    None,
    RedWin,
    BlackWin,
    Draw
};

struct MoveRecord {
    int fromRow, fromCol;
    int toRow, toCol;
    ChessPiece moved;
    std::optional<ChessPiece> captured;
};

class GameState : public QObject {
    Q_OBJECT
public:
    explicit GameState(QObject *parent = nullptr);

    void newGame();
    void setMode(GameMode mode);
    GameMode mode() const;

    void setPlayerSide(PlayerSide side);
    PlayerSide playerSide() const;
    PieceColor playerColor() const;
    PieceColor aiColor() const;

    /// 执行走子（行列坐标，GameState 内部管理记录）
    bool makeMove(int fromRow, int fromCol, int toRow, int toCol);

    /// 通过 UCCI 坐标串执行走子（用于 AI 回应）
    bool applyUcciMove(const QString &ucci);

    /// 上一步走子（用于高亮显示），无历史时返回 nullopt
    std::optional<MoveRecord> lastMove() const;

    /// 悔棋
    bool undoMove();

    /// 认输
    void resign();

    ChessBoard &board();
    const ChessBoard &board() const;

    GameResult result() const;
    QString resultText() const;

    bool isDrawByRepetition() const;
    bool isDrawBySixtyMoveRule() const;

    /// 获取全部走法的 UCCI 序列（用于棋谱导出）
    QStringList allMovesUcci() const;

signals:
    void modeChanged(GameMode mode);
    void gameOver(GameResult result);
    void boardChanged();
    void turnChanged(PieceColor side);

private:
    void checkGameOver();

    ChessBoard m_board;
    GameMode m_mode = GameMode::PvP;
    PlayerSide m_playerSide = PlayerSide::Red;
    GameResult m_result = GameResult::None;
    QStack<MoveRecord> m_moveHistory;
    QVector<quint64> m_positionHistory;
};

} // namespace ZGXQ

#endif // GAMESTATE_H
