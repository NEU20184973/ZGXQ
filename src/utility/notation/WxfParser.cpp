#include "WxfParser.h"
#include "model/ChessBoard.h"
#include "model/ChessPiece.h"
#include <QVector>
#include <QPoint>

namespace ZGXQ {

ParsedGame WxfParser::parse(const QString &content) {
    ParsedGame game;
    game.initialFen = QStringLiteral(
        "rnbakabnr/9/1c5c1/p1p1p1p1p/9/9/P1P1P1P1P/1C5C1/9/RNBAKABNR w - - 0 1");

    ChessBoard board;
    board.fromFen(game.initialFen);

    QStringList lines = content.split('\n');
    for (const auto &raw : lines) {
        QString line = raw.trimmed();
        if (line.isEmpty()) continue;

        if (line.startsWith("[")) {
            if (line.contains("Title")) {
                int s = line.indexOf('"') + 1, e = line.lastIndexOf('"');
                game.title = line.mid(s, e - s);
            } else if (line.contains("Result")) {
                int s = line.indexOf('"') + 1, e = line.lastIndexOf('"');
                QString r = line.mid(s, e - s);
                if (r == "红胜") game.result = QStringLiteral("红方胜");
                else if (r == "黑胜") game.result = QStringLiteral("黑方胜");
                else game.result = QStringLiteral("和棋");
            }
        } else if (line.contains('.')) {
            QString clean = line.section('.', 1).trimmed();
            QStringList parts = clean.split(' ', Qt::SkipEmptyParts);
            for (const auto &p : parts) {
                if (p == "*") continue;
                QString ucci = resolveMove(p, board);
                if (!ucci.isEmpty()) {
                    game.ucciMoves.append(ucci);
                    board.applyUcciMove(ucci);
                }
            }
        }
    }

    game.valid = !game.ucciMoves.isEmpty();
    return game;
}

int WxfParser::wxfToPieceType(QChar ch) const {
    // WXF uses same letters as fenChar: K/A/B/N/R/C/P
    QChar upper = ch.toUpper();
    if (upper == 'K') return static_cast<int>(PieceType::King);
    if (upper == 'A') return static_cast<int>(PieceType::Advisor);
    if (upper == 'B') return static_cast<int>(PieceType::Elephant);
    if (upper == 'N') return static_cast<int>(PieceType::Horse);
    if (upper == 'R') return static_cast<int>(PieceType::Rook);
    if (upper == 'C') return static_cast<int>(PieceType::Cannon);
    if (upper == 'P') return static_cast<int>(PieceType::Pawn);
    return -1;
}

int WxfParser::wxfColToUcciCol(QChar ch, bool isRed) const {
    // WXF columns: 1-9 from right for red, 1-9 from right for black
    // Red rightmost = 一 = col 8, Black rightmost = 1 = col 0
    if (!ch.isDigit() || ch == '0') return -1;
    int num = ch.digitValue();  // 1-9
    if (isRed)
        return 9 - num;   // Red: 1→8, 9→0
    else
        return num - 1;   // Black: 1→0, 9→8
}

QString WxfParser::resolveMove(const QString &notation, ChessBoard &board) {
    // 格式: C2.5 / N8+7 / C+.3 (前炮平三) / R1-3
    if (notation.length() < 4) return QString();

    QChar pieceCh = notation[0];
    int pieceType = wxfToPieceType(pieceCh);
    if (pieceType < 0) return QString();

    bool isRed = board.currentPlayer() == PieceColor::Red;

    // 检测第二个字符：数字=列号，+/-=前/后标记（省略列号）
    QChar colCh;
    QChar action;
    QString targetStr;
    bool hasSrcCol = false;

    bool frontWxf = false, backWxf = false;
    QChar ch1 = notation[1];
    if (ch1.isDigit()) {
        colCh = ch1;
        hasSrcCol = true;
        action = notation[2];
        targetStr = notation.mid(3);
    } else if (ch1 == '+' || ch1 == '-') {
        // 前/后省略列号：C+.3 / C-3 / R-.6 (后车平六)
        frontWxf = (ch1 == '+');
        backWxf  = (ch1 == '-');
        if (notation.length() > 3 && notation[2] == '.') {
            action = '.';  // R-.6 → action = 平
            targetStr = notation.mid(3);
        } else {
            action = notation[2];
            targetStr = notation.mid(3);
        }
    } else {
        return QString();
    }

    int srcCol = -1;
    if (hasSrcCol) {
        srcCol = wxfColToUcciCol(colCh, isRed);
        if (srcCol < 0) return QString();
    }

    // 收集候选棋子
    QVector<QPoint> candidates;
    if (hasSrcCol) {
        for (int r = 0; r < 10; ++r) {
            auto p = board.pieceAt(r, srcCol);
            if (p && static_cast<int>(p->type) == pieceType && p->color == board.currentPlayer())
                candidates.append({r, srcCol});
        }
    } else {
        // 无列号：收集所有同类型棋子，按行排序
        for (int c = 0; c < 9; ++c) {
            for (int r = 0; r < 10; ++r) {
                auto p = board.pieceAt(r, c);
                if (p && static_cast<int>(p->type) == pieceType && p->color == board.currentPlayer())
                    candidates.append({r, c});
            }
        }
    }
    if (candidates.isEmpty()) return QString();
    if (srcCol < 0) srcCol = candidates.first().y();

    int foundRow = -1, foundCol = -1, dstRow = 0, dstCol = srcCol;

    // 前/后选择
    if (frontWxf) {
        auto &pt = isRed ? candidates.first() : candidates.last();
        foundRow = pt.x(); foundCol = pt.y();
    } else if (backWxf) {
        auto &pt = isRed ? candidates.last() : candidates.first();
        foundRow = pt.x(); foundCol = pt.y();
    }
    if (foundCol >= 0) srcCol = foundCol;
    // 同行水平移动时保持 foundRow
    if ((frontWxf || backWxf) && action == '.') {
        dstRow = foundRow;
    }
    bool ok;
    int target = targetStr.toInt(&ok);
    if (!ok || target < 1 || target > 9) return QString();

    bool isDiagonal = (pieceType == static_cast<int>(PieceType::Horse) ||
                       pieceType == static_cast<int>(PieceType::Elephant) ||
                       pieceType == static_cast<int>(PieceType::Advisor));
    bool targetIsColumn = (action == '.' || isDiagonal);
    int targetVal = target;

    if (targetIsColumn) {
        dstCol = wxfColToUcciCol(QChar('0' + target), isRed);
        if (dstCol < 0) return QString();
        targetVal = dstCol;
    }

    // 多候选时通过合法走法筛选（含进/退方向过滤）
    if (foundRow < 0) {
    for (const auto &pt : candidates) {
        int r = pt.x();
        auto moves = board.legalMoves(r, srcCol);
        for (const auto &m : moves) {
            if (targetIsColumn) {
                if (m.y() != targetVal) continue;
                // +/- 方向过滤（'.' 则跳过）
                if (action != '.') {
                    int rowDelta = m.x() - r;
                    bool movingForward = isRed ? (rowDelta < 0) : (rowDelta > 0);
                    bool isAdvance = (action == '+');
                    if (isAdvance != movingForward) continue;
                }
                foundRow = r; dstRow = m.x(); dstCol = m.y(); break;
            } else {
                int dir = isRed ? -1 : 1;
                if (action == '-') dir = -dir;
                if (m.x() == r + dir * target) { foundRow = r; dstRow = m.x(); break; }
            }
        }
        if (foundRow >= 0) break;
    }
    } // if (foundRow < 0)
    if (foundRow < 0) return QString();

    if (dstRow < 0 || dstRow > 9 || dstCol < 0 || dstCol > 8) return QString();

    return ChessBoard::toUcciCoord(foundRow, srcCol)
         + ChessBoard::toUcciCoord(dstRow, dstCol);
}

} // namespace ZGXQ
