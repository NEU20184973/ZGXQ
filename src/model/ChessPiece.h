#ifndef CHESSPIECE_H
#define CHESSPIECE_H

#include <QString>
#include <QChar>

namespace ZGXQ {

enum class PieceType {
    King,       // 将/帅
    Advisor,    // 士/仕
    Elephant,   // 象/相
    Horse,      // 马
    Rook,       // 车
    Cannon,     // 炮
    Pawn        // 兵/卒
};

enum class PieceColor {
    Red,
    Black
};

struct ChessPiece {
    PieceType type;
    PieceColor color;
    int row = -1;  // 0-9, 红方底线=9, 黑方底线=0; -1 = unset
    int col = -1;  // 0-8; -1 = unset

    /// 中文符号
    QString symbol() const;

    /// .qrc 中 SVG 资源的路径 (如 ":/svg/red_king.svg")
    QString svgResourcePath() const;

    /// 用于 FEN 的字符 (R=红车, r=黑车, N=红马, n=黑马, K=红帅, k=黑将, 等)
    QChar fenChar() const;
};

} // namespace ZGXQ

#endif // CHESSPIECE_H
