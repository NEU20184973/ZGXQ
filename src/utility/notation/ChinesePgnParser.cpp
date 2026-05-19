#include "ChinesePgnParser.h"
#include "model/ChessBoard.h"
#include "model/ChessPiece.h"
#include <QVector>
#include <QPoint>

namespace ZGXQ {

ParsedGame ChinesePgnParser::parse(const QString &content) {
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
            // 走子行: "1. 炮二平五 马8进7"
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

int ChinesePgnParser::chineseColToUcciCol(QChar ch, bool isRed) const {
    // Red: 一二三四五六七八九 → col 8,7,6,5,4,3,2,1,0
    // Black: 1-9 → col 0,1,2,3,4,5,6,7,8
    static const QString redNums = QStringLiteral("一二三四五六七八九");
    static const QString blkNums = QStringLiteral("１２３４５６７８９");

    if (isRed) {
        int idx = redNums.indexOf(ch);
        if (idx >= 0) return 8 - idx;
    } else {
        // Black column chars: 1-9 (fullwidth digits used in some PGN)
        int idx = blkNums.indexOf(ch);
        if (idx >= 0) return idx;
        // Try plain ASCII digits
        if (ch.isDigit() && ch != '0') return ch.digitValue() - 1;
    }
    return -1;
}

int ChinesePgnParser::chinesePieceToType(QChar ch) const {
    ushort u = ch.unicode();
    if (u == 0x5E05u || u == 0x5C06u) return static_cast<int>(PieceType::King);    // 帅 将
    if (u == 0x4ED5u || u == 0x58EBu) return static_cast<int>(PieceType::Advisor);  // 仕 士
    if (u == 0x76F8u || u == 0x8C61u) return static_cast<int>(PieceType::Elephant); // 相 象
    if (u == 0x99ACu || u == 0x9A6Cu) return static_cast<int>(PieceType::Horse);    // 馬 马
    if (u == 0x8ECA || u == 0x8F66u) return static_cast<int>(PieceType::Rook);      // 車 车
    if (u == 0x70AEu || u == 0x7832u) return static_cast<int>(PieceType::Cannon);   // 炮 砲
    if (u == 0x5175u || u == 0x5352u) return static_cast<int>(PieceType::Pawn);     // 兵 卒
    return -1;
}

QString ChinesePgnParser::resolveMove(const QString &notation, ChessBoard &board) {
    if (notation.length() < 4) return QString();

    // 格式: [前/后]? 棋子 [列]? [进/退/平] 目标
    // 有 前/后 时省略列号（双子在同列），列号通过棋子位置推断
    int pos = 0;
    bool front = false, back = false;

    if (notation[pos].unicode() == 0x524Du) { front = true; pos++; }      // 前
    else if (notation[pos].unicode() == 0x540Eu) { back = true; pos++; }  // 后

    QChar pieceCh = notation[pos++];
    int pieceType = chinesePieceToType(pieceCh);
    if (pieceType < 0) return QString();

    bool isRed = board.currentPlayer() == PieceColor::Red;

    // 判断第二个字符是列号还是动作
    QChar colCh;
    QChar action;
    QChar targetCh;
    bool hasSrcCol = false;

    if (pos < notation.length()) {
        QChar ch = notation[pos];
        // 动作字符：平(0x5E73) 进(0x8FDB) 退(0x9000)
        ushort u = ch.unicode();
        if (u == 0x5E73u || u == 0x8FDBu || u == 0x9000u) {
            // 无列号（前/后形式）
            action = ch;
            pos++;
        } else {
            // 有列号
            colCh = ch;
            pos++;
            hasSrcCol = true;
            if (pos < notation.length()) {
                action = notation[pos++];
            }
        }
        if (pos < notation.length()) {
            targetCh = notation[pos];
        }
    }

    int srcCol = -1;
    if (hasSrcCol) {
        srcCol = chineseColToUcciCol(colCh, isRed);
        if (srcCol < 0) return QString();
    }

    // 收集候选棋子
    QVector<QPoint> candidates;  // (row, col)
    if (hasSrcCol) {
        for (int r = 0; r < 10; ++r) {
            auto p = board.pieceAt(r, srcCol);
            if (p && static_cast<int>(p->type) == pieceType && p->color == board.currentPlayer())
                candidates.append({r, srcCol});
        }
    } else {
        // 无列号（前/后形式）：收集所有同类型棋子，按行排序
        for (int c = 0; c < 9; ++c) {
            for (int r = 0; r < 10; ++r) {
                auto p = board.pieceAt(r, c);
                if (p && static_cast<int>(p->type) == pieceType && p->color == board.currentPlayer())
                    candidates.append({r, c});
            }
        }
    }
    if (candidates.isEmpty()) return QString();
    if (srcCol < 0) srcCol = candidates.first().y();  // fallback

    int foundRow = -1, foundCol = -1;
    // 前 = 靠近对方（红方行号小，黑方行号大）
    // 后 = 靠近己方（红方行号大，黑方行号小）
    if (front) {
        auto &pt = isRed ? candidates.first() : candidates.last();
        foundRow = pt.x(); foundCol = pt.y();
    } else if (back) {
        auto &pt = isRed ? candidates.last() : candidates.first();
        foundRow = pt.x(); foundCol = pt.y();
    }
    if (foundCol >= 0) srcCol = foundCol;

    // 计算目标列（若可预先确定），用于多候选时筛选
    int dstRow = 0, dstCol = srcCol;

    bool isDiagonal = (pieceType == static_cast<int>(PieceType::Horse) ||
                       pieceType == static_cast<int>(PieceType::Elephant) ||
                       pieceType == static_cast<int>(PieceType::Advisor));

    // 先解析目标列/步数
    int targetVal = 0;
    bool targetIsColumn = false;
    if (action.unicode() == 0x5E73u) {  // 平 → 目标列
        targetIsColumn = true;
        dstCol = chineseColToUcciCol(targetCh, isRed);
        if (dstCol < 0) return QString();
        targetVal = dstCol;
    } else if (isDiagonal) {  // 进/退，斜线棋子 → 目标列
        targetIsColumn = true;
        dstCol = chineseColToUcciCol(targetCh, isRed);
        if (dstCol < 0) return QString();
        targetVal = dstCol;
    } else {  // 进/退，直线棋子 → 步数
        if (targetCh.isDigit())
            targetVal = targetCh.digitValue();
        else {
            static const QString nums = QStringLiteral("一二三四五六七八九");
            targetVal = nums.indexOf(targetCh) + 1;
        }
        if (targetVal <= 0) return QString();
        int dir = isRed ? -1 : 1;
        if (action.unicode() == 0x9000u) dir = -dir;
        targetVal *= dir;  // 编码方向到步数中
    }

    // 若无前/后标记且有多候选，通过合法走法筛选
    bool isAdvance = (action.unicode() == 0x8FDBu);  // 进=true, 退=false
    bool isRetreat = (action.unicode() == 0x9000u);
    if (foundRow < 0) {
        for (const auto &pt : candidates) {
            int r = pt.x();
            auto moves = board.legalMoves(r, srcCol);
            for (const auto &m : moves) {
                if (targetIsColumn) {
                    if (m.y() != targetVal) continue;
                    if (!isAdvance && !isRetreat) { /* 平 */ }
                    else {
                        int rowDelta = m.x() - r;
                        bool movingForward = isRed ? (rowDelta < 0) : (rowDelta > 0);
                        if (isAdvance != movingForward) continue;
                    }
                    foundRow = r; dstRow = m.x(); dstCol = m.y(); break;
                } else {
                    if (m.x() == r + targetVal) { foundRow = r; dstRow = m.x(); break; }
                }
            }
            if (foundRow >= 0) break;
        }
    }
    if (foundRow < 0) return QString();

    // 若前/后已确定 foundRow，补算 dstRow/dstCol
    if (front || back) {
        // 平 → 同行
        if (action.unicode() == 0x5E73u) { dstRow = foundRow; }
    }
    if (dstRow == 0 && dstCol == srcCol) {
        if (targetIsColumn) {
            dstCol = targetVal;
            auto moves = board.legalMoves(foundRow, srcCol);
            bool ok = false;
            for (const auto &m : moves) {
                if (m.y() == dstCol) { dstRow = m.x(); ok = true; break; }
            }
            if (!ok) return QString();
        } else {
            dstRow = foundRow + targetVal;
        }
    }
    if (dstRow < 0 || dstRow > 9 || dstCol < 0 || dstCol > 8) return QString();

    return ChessBoard::toUcciCoord(foundRow, srcCol)
         + ChessBoard::toUcciCoord(dstRow, dstCol);
}

} // namespace ZGXQ
