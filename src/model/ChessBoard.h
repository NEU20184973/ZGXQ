#ifndef CHESSBOARD_H
#define CHESSBOARD_H

#include "ChessPiece.h"
#include <QVector>
#include <QPoint>
#include <QString>
#include <optional>

namespace ZGXQ {

class ChessBoard {
public:
    ChessBoard();

    /// 重置到标准开局
    void reset();

    /// 清空棋盘（不放任何棋子），用于从 FEN 加载局面
    void clear();

    /// 查询某位置是否有棋子
    std::optional<ChessPiece> pieceAt(int row, int col) const;

    /// 直接放置棋子（不检查规则）
    void placePiece(int row, int col, ChessPiece piece);
    void removePiece(int row, int col);

    /// 执行走子（假设已通过规则检查）
    void movePiece(int fromRow, int fromCol, int toRow, int toCol);

    /// 检查走子是否合法
    bool isValidMove(int fromRow, int fromCol, int toRow, int toCol) const;

    /// 获取某位置棋子的所有合法走位
    QVector<QPoint> legalMoves(int row, int col) const;

    /// 当前走子方
    PieceColor currentPlayer() const;
    void setCurrentPlayer(PieceColor side);

    /// 胜负检测
    bool isCheckmate() const;      // 当前方被将死
    bool isStalemate() const;      // 当前方困毙
    bool isInCheck() const;        // 当前方被将军

    /// 是否有任何合法走子
    bool hasLegalMoves() const;

    /// 生成 FEN 串（用于 UCI 协议）
    QString toFen() const;

    /// 从 FEN 串恢复棋盘状态（与 toFen 互逆）
    bool fromFen(const QString &fen);

    /// 从 UCCI move 串解析并执行（如 "b2e2"）
    bool applyUcciMove(const QString &ucci);

    /// 将行列转换为 UCCI 坐标 ("b2" etc.)
    static QString toUcciCoord(int row, int col);
    static bool fromUcciCoord(const QString &s, int &row, int &col);

    /// Zobrist 哈希（用于重复局面检测）
    quint64 zobristHash() const;

    /// 半回合计数器（自上次吃子/兵移动后）
    int halfMoveClock() const;

    /// 上一手是否吃子
    bool lastMoveWasCapture() const;

private:
    using Grid = std::optional<ChessPiece>;
    Grid m_grid[10][9];   // row 0=黑方底线, row 9=红方底线
    PieceColor m_currentPlayer = PieceColor::Red;
    int m_halfMoves = 0;      // 半回合（自上次吃子/兵移动）
    int m_fullMoveNumber = 1; // 完整回合数（黑方走完后 +1）

    // ── 走子规则 ──
    QVector<QPoint> rawMovesForPiece(int row, int col) const;
    QVector<QPoint> kingRawMoves(int row, int col) const;
    QVector<QPoint> advisorRawMoves(int row, int col) const;
    QVector<QPoint> elephantRawMoves(int row, int col) const;
    QVector<QPoint> horseRawMoves(int row, int col) const;
    QVector<QPoint> rookRawMoves(int row, int col) const;
    QVector<QPoint> cannonRawMoves(int row, int col) const;
    QVector<QPoint> pawnRawMoves(int row, int col) const;

    // ── 辅助 ──
    bool isInsidePalace(int row, int col, PieceColor side) const;
    bool hasCrossedRiver(int row, PieceColor side) const;
    int piecesBetween(int r1, int c1, int r2, int c2) const;
    bool isKingFaceToFace() const;

    /// 模拟走子后当前方是否被将军
    bool wouldBeInCheck(int fromRow, int fromCol, int toRow, int toCol) const;

    /// 找到指定方的将/帅位置
    QPoint findKing(PieceColor side) const;

    /// 某方是否有棋子攻击指定位置
    bool isSquareAttacked(int row, int col, PieceColor bySide) const;

    // ── 棋盘常量 ──
    static constexpr int ROWS = 10;
    static constexpr int COLS = 9;

    // ── Zobrist 哈希表 ──
    static quint64 s_zobristTable[10][9][7][2]; // [row][col][pieceType(0-6)][color(0-1)]
    static quint64 s_zobristSide;                // 轮换方
    static bool s_zobristInitialized;
    static void initZobrist();

    bool m_lastCapture = false;
};

} // namespace ZGXQ

#endif // CHESSBOARD_H
