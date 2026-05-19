#include "ChessPiece.h"

namespace ZGXQ {

QString ChessPiece::symbol() const {
    if (color == PieceColor::Red) {
        switch (type) {
        case PieceType::King:     return QStringLiteral("帅");
        case PieceType::Advisor:  return QStringLiteral("仕");
        case PieceType::Elephant: return QStringLiteral("相");
        case PieceType::Horse:    return QStringLiteral("馬");
        case PieceType::Rook:     return QStringLiteral("車");
        case PieceType::Cannon:   return QStringLiteral("炮");
        case PieceType::Pawn:     return QStringLiteral("兵");
        }
    } else {
        switch (type) {
        case PieceType::King:     return QStringLiteral("将");
        case PieceType::Advisor:  return QStringLiteral("士");
        case PieceType::Elephant: return QStringLiteral("象");
        case PieceType::Horse:    return QStringLiteral("馬");
        case PieceType::Rook:     return QStringLiteral("車");
        case PieceType::Cannon:   return QStringLiteral("炮");
        case PieceType::Pawn:     return QStringLiteral("卒");
        }
    }
    return QStringLiteral("?");
}

QString ChessPiece::svgResourcePath() const {
    QString prefix = (color == PieceColor::Red) ? QStringLiteral(":/svg/red_") : QStringLiteral(":/svg/black_");
    switch (type) {
    case PieceType::King:     return prefix + QStringLiteral("king.svg");
    case PieceType::Advisor:  return prefix + QStringLiteral("advisor.svg");
    case PieceType::Elephant: return prefix + QStringLiteral("elephant.svg");
    case PieceType::Horse:    return prefix + QStringLiteral("horse.svg");
    case PieceType::Rook:     return prefix + QStringLiteral("rook.svg");
    case PieceType::Cannon:   return prefix + QStringLiteral("cannon.svg");
    case PieceType::Pawn:     return prefix + QStringLiteral("pawn.svg");
    }
    return QString();
}

QChar ChessPiece::fenChar() const {
    // UCCI/FEN convention: uppercase = Red, lowercase = Black
    QChar c;
    switch (type) {
    case PieceType::King:     c = 'K'; break;
    case PieceType::Advisor:  c = 'A'; break;
    case PieceType::Elephant: c = 'B'; break;  // Bishop
    case PieceType::Horse:    c = 'N'; break;  // kNight
    case PieceType::Rook:     c = 'R'; break;
    case PieceType::Cannon:   c = 'C'; break;
    case PieceType::Pawn:     c = 'P'; break;
    }
    return (color == PieceColor::Red) ? c : c.toLower();
}

} // namespace ZGXQ
