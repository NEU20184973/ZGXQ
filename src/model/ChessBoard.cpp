#include "ChessBoard.h"
#include <algorithm>
#include <QRandomGenerator>

namespace ZGXQ {

// ── Zobrist 静态成员 ──────────────────────────────────────────────────
quint64 ChessBoard::s_zobristTable[10][9][7][2] = {};
quint64 ChessBoard::s_zobristSide = 0;
bool ChessBoard::s_zobristInitialized = false;

void ChessBoard::initZobrist() {
    if (s_zobristInitialized) return;
    auto *rng = QRandomGenerator::global();
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 9; ++c)
            for (int t = 0; t < 7; ++t)
                for (int s = 0; s < 2; ++s)
                    s_zobristTable[r][c][t][s] = rng->generate64();
    s_zobristSide = rng->generate64();
    s_zobristInitialized = true;
}

// ═══════════════════════════════════════════════════════════════════════
//  Construction / Reset
// ═══════════════════════════════════════════════════════════════════════

ChessBoard::ChessBoard() { reset(); }

void ChessBoard::clear() {
    for (int r = 0; r < ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            m_grid[r][c] = std::nullopt;
    m_currentPlayer = PieceColor::Red;
    m_halfMoves = 0;
    m_fullMoveNumber = 1;
}

void ChessBoard::reset() {
    // 清空
    for (int r = 0; r < ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            m_grid[r][c] = std::nullopt;

    // 黑方 (row 0-4)
    m_grid[0][0] = ChessPiece{PieceType::Rook,     PieceColor::Black, 0, 0};
    m_grid[0][1] = ChessPiece{PieceType::Horse,    PieceColor::Black, 0, 1};
    m_grid[0][2] = ChessPiece{PieceType::Elephant, PieceColor::Black, 0, 2};
    m_grid[0][3] = ChessPiece{PieceType::Advisor,  PieceColor::Black, 0, 3};
    m_grid[0][4] = ChessPiece{PieceType::King,     PieceColor::Black, 0, 4};
    m_grid[0][5] = ChessPiece{PieceType::Advisor,  PieceColor::Black, 0, 5};
    m_grid[0][6] = ChessPiece{PieceType::Elephant, PieceColor::Black, 0, 6};
    m_grid[0][7] = ChessPiece{PieceType::Horse,    PieceColor::Black, 0, 7};
    m_grid[0][8] = ChessPiece{PieceType::Rook,     PieceColor::Black, 0, 8};
    m_grid[2][1] = ChessPiece{PieceType::Cannon,   PieceColor::Black, 2, 1};
    m_grid[2][7] = ChessPiece{PieceType::Cannon,   PieceColor::Black, 2, 7};
    m_grid[3][0] = ChessPiece{PieceType::Pawn,     PieceColor::Black, 3, 0};
    m_grid[3][2] = ChessPiece{PieceType::Pawn,     PieceColor::Black, 3, 2};
    m_grid[3][4] = ChessPiece{PieceType::Pawn,     PieceColor::Black, 3, 4};
    m_grid[3][6] = ChessPiece{PieceType::Pawn,     PieceColor::Black, 3, 6};
    m_grid[3][8] = ChessPiece{PieceType::Pawn,     PieceColor::Black, 3, 8};

    // 红方 (row 5-9)
    m_grid[9][0] = ChessPiece{PieceType::Rook,     PieceColor::Red, 9, 0};
    m_grid[9][1] = ChessPiece{PieceType::Horse,    PieceColor::Red, 9, 1};
    m_grid[9][2] = ChessPiece{PieceType::Elephant, PieceColor::Red, 9, 2};
    m_grid[9][3] = ChessPiece{PieceType::Advisor,  PieceColor::Red, 9, 3};
    m_grid[9][4] = ChessPiece{PieceType::King,     PieceColor::Red, 9, 4};
    m_grid[9][5] = ChessPiece{PieceType::Advisor,  PieceColor::Red, 9, 5};
    m_grid[9][6] = ChessPiece{PieceType::Elephant, PieceColor::Red, 9, 6};
    m_grid[9][7] = ChessPiece{PieceType::Horse,    PieceColor::Red, 9, 7};
    m_grid[9][8] = ChessPiece{PieceType::Rook,     PieceColor::Red, 9, 8};
    m_grid[7][1] = ChessPiece{PieceType::Cannon,   PieceColor::Red, 7, 1};
    m_grid[7][7] = ChessPiece{PieceType::Cannon,   PieceColor::Red, 7, 7};
    m_grid[6][0] = ChessPiece{PieceType::Pawn,     PieceColor::Red, 6, 0};
    m_grid[6][2] = ChessPiece{PieceType::Pawn,     PieceColor::Red, 6, 2};
    m_grid[6][4] = ChessPiece{PieceType::Pawn,     PieceColor::Red, 6, 4};
    m_grid[6][6] = ChessPiece{PieceType::Pawn,     PieceColor::Red, 6, 6};
    m_grid[6][8] = ChessPiece{PieceType::Pawn,     PieceColor::Red, 6, 8};

    m_currentPlayer = PieceColor::Red;
    m_halfMoves = 0;
    m_fullMoveNumber = 1;
}

// ═══════════════════════════════════════════════════════════════════════
//  Accessors
// ═══════════════════════════════════════════════════════════════════════

std::optional<ChessPiece> ChessBoard::pieceAt(int row, int col) const {
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return std::nullopt;
    return m_grid[row][col];
}

void ChessBoard::placePiece(int row, int col, ChessPiece piece) {
    if (row >= 0 && row < ROWS && col >= 0 && col < COLS) {
        piece.row = row;
        piece.col = col;
        m_grid[row][col] = piece;
    }
}

void ChessBoard::removePiece(int row, int col) {
    if (row >= 0 && row < ROWS && col >= 0 && col < COLS) {
        m_grid[row][col] = std::nullopt;
    }
}

void ChessBoard::movePiece(int fromRow, int fromCol, int toRow, int toCol) {
    m_lastCapture = m_grid[toRow][toCol].has_value();
    m_grid[toRow][toCol] = m_grid[fromRow][fromCol];
    m_grid[fromRow][fromCol] = std::nullopt;
    if (m_grid[toRow][toCol]) {
        m_grid[toRow][toCol]->row = toRow;
        m_grid[toRow][toCol]->col = toCol;
    }
    m_currentPlayer = (m_currentPlayer == PieceColor::Red) ? PieceColor::Black : PieceColor::Red;

    if (m_lastCapture || (m_grid[toRow][toCol] && m_grid[toRow][toCol]->type == PieceType::Pawn))
        m_halfMoves = 0;
    else
        m_halfMoves++;

    // 完整回合数：黑方走完后 +1（此时 currentPlayer 已切换为 Red）
    if (m_currentPlayer == PieceColor::Red)
        m_fullMoveNumber++;
}

PieceColor ChessBoard::currentPlayer() const { return m_currentPlayer; }

void ChessBoard::setCurrentPlayer(PieceColor side) { m_currentPlayer = side; }

// ═══════════════════════════════════════════════════════════════════════
//  Public rule checks
// ═══════════════════════════════════════════════════════════════════════

bool ChessBoard::isValidMove(int fromRow, int fromCol, int toRow, int toCol) const {
    auto piece = pieceAt(fromRow, fromCol);
    if (!piece) return false;
    if (piece->color != m_currentPlayer) return false;

    // 目标不能是自己的棋子
    auto target = pieceAt(toRow, toCol);
    if (target && target->color == piece->color) return false;

    // 检查原始走法
    auto moves = rawMovesForPiece(fromRow, fromCol);
    bool found = false;
    for (const auto &m : moves) {
        if (m.x() == toRow && m.y() == toCol) { found = true; break; }
    }
    if (!found) return false;

    // 走子后不能送将
    if (wouldBeInCheck(fromRow, fromCol, toRow, toCol)) return false;

    return true;
}

QVector<QPoint> ChessBoard::legalMoves(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    if (piece->color != m_currentPlayer) return {};

    QVector<QPoint> legal;
    auto raw = rawMovesForPiece(row, col);
    for (const auto &m : raw) {
        if (!wouldBeInCheck(row, col, m.x(), m.y())) {
            legal.append(m);
        }
    }
    return legal;
}

bool ChessBoard::isInCheck() const {
    QPoint kp = findKing(m_currentPlayer);
    return isSquareAttacked(kp.x(), kp.y(),
        (m_currentPlayer == PieceColor::Red) ? PieceColor::Black : PieceColor::Red);
}

bool ChessBoard::hasLegalMoves() const {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            auto piece = pieceAt(r, c);
            if (piece && piece->color == m_currentPlayer) {
                if (!legalMoves(r, c).isEmpty()) return true;
            }
        }
    }
    return false;
}

bool ChessBoard::isCheckmate() const {
    return isInCheck() && !hasLegalMoves();
}

bool ChessBoard::isStalemate() const {
    return !isInCheck() && !hasLegalMoves();
}

// ═══════════════════════════════════════════════════════════════════════
//  Raw move generation per piece type
// ═══════════════════════════════════════════════════════════════════════

QVector<QPoint> ChessBoard::rawMovesForPiece(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    switch (piece->type) {
    case PieceType::King:     return kingRawMoves(row, col);
    case PieceType::Advisor:  return advisorRawMoves(row, col);
    case PieceType::Elephant: return elephantRawMoves(row, col);
    case PieceType::Horse:    return horseRawMoves(row, col);
    case PieceType::Rook:     return rookRawMoves(row, col);
    case PieceType::Cannon:   return cannonRawMoves(row, col);
    case PieceType::Pawn:     return pawnRawMoves(row, col);
    }
    return {};
}

QVector<QPoint> ChessBoard::kingRawMoves(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    QVector<QPoint> moves;
    static const int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (auto &d : dirs) {
        int nr = row + d[0], nc = col + d[1];
        if (isInsidePalace(nr, nc, piece->color)) {
            auto t = pieceAt(nr, nc);
            if (!t || t->color != piece->color) {
                moves.append({nr, nc});
            }
        }
    }
    return moves;
}

QVector<QPoint> ChessBoard::advisorRawMoves(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    QVector<QPoint> moves;
    static const int dirs[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    for (auto &d : dirs) {
        int nr = row + d[0], nc = col + d[1];
        if (isInsidePalace(nr, nc, piece->color)) {
            auto t = pieceAt(nr, nc);
            if (!t || t->color != piece->color) {
                moves.append({nr, nc});
            }
        }
    }
    return moves;
}

QVector<QPoint> ChessBoard::elephantRawMoves(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    QVector<QPoint> moves;
    // 象走"田"字：先斜走一步到"眼"，再斜走一步到目标
    static const int steps[4][4] = {
        {-1,-1, -2,-2}, {-1,1, -2,2}, {1,-1, 2,-2}, {1,1, 2,2}
    };
    for (auto &s : steps) {
        int eyeR = row + s[0], eyeC = col + s[1];   // 象眼
        int nr   = row + s[2], nc   = col + s[3];   // 目标

        // 不能过河
        if (piece->color == PieceColor::Red && nr < 5) continue;
        if (piece->color == PieceColor::Black && nr > 4) continue;

        if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;

        // 塞象眼
        if (pieceAt(eyeR, eyeC)) continue;

        auto t = pieceAt(nr, nc);
        if (!t || t->color != piece->color) {
            moves.append({nr, nc});
        }
    }
    return moves;
}

QVector<QPoint> ChessBoard::horseRawMoves(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    QVector<QPoint> moves;
    // 马走"日"字：先直走一步到"腿"，再斜走一步到目标
    // 8 个方向: {legR, legC, targetR, targetC}
    static const int steps[8][4] = {
        {-1,0, -2,-1}, {-1,0, -2,1},
        {1,0,  2,-1},  {1,0,  2,1},
        {0,-1, -1,-2}, {0,-1, 1,-2},
        {0,1,  -1,2},  {0,1,  1,2}
    };
    for (auto &s : steps) {
        int legR = row + s[0], legC = col + s[1];
        int nr   = row + s[2], nc   = col + s[3];

        if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;

        // 蹩马腿
        if (pieceAt(legR, legC)) continue;

        auto t = pieceAt(nr, nc);
        if (!t || t->color != piece->color) {
            moves.append({nr, nc});
        }
    }
    return moves;
}

QVector<QPoint> ChessBoard::rookRawMoves(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    QVector<QPoint> moves;
    static const int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (auto &d : dirs) {
        int nr = row + d[0], nc = col + d[1];
        while (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS) {
            auto t = pieceAt(nr, nc);
            if (t) {
                if (t->color != piece->color) moves.append({nr, nc});
                break;
            }
            moves.append({nr, nc});
            nr += d[0]; nc += d[1];
        }
    }
    return moves;
}

QVector<QPoint> ChessBoard::cannonRawMoves(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    QVector<QPoint> moves;
    static const int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (auto &d : dirs) {
        int nr = row + d[0], nc = col + d[1];
        // 移动（不吃子）：沿直线走到碰到的第一个棋子之前
        while (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS) {
            auto t = pieceAt(nr, nc);
            if (t) break; // 碰到棋子，移动阶段结束
            moves.append({nr, nc});
            nr += d[0]; nc += d[1];
        }
        // 吃子：跳过第一个棋子（炮架），寻找第一个敌方棋子
        if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS && pieceAt(nr, nc)) {
            nr += d[0]; nc += d[1]; // 跳过炮架
            while (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS) {
                auto t = pieceAt(nr, nc);
                if (t) {
                    if (t->color != piece->color) moves.append({nr, nc});
                    break;
                }
                nr += d[0]; nc += d[1];
            }
        }
    }
    return moves;
}

QVector<QPoint> ChessBoard::pawnRawMoves(int row, int col) const {
    auto piece = pieceAt(row, col);
    if (!piece) return {};
    QVector<QPoint> moves;
    int forward = (piece->color == PieceColor::Red) ? -1 : 1; // 红方向上(行号减小)，黑方向下

    // 向前
    int nr = row + forward, nc = col;
    if (nr >= 0 && nr < ROWS) {
        auto t = pieceAt(nr, nc);
        if (!t || t->color != piece->color) moves.append({nr, nc});
    }

    // 过河后可以横走
    if (hasCrossedRiver(row, piece->color)) {
        for (int dc : {-1, 1}) {
            nc = col + dc;
            if (nc >= 0 && nc < COLS) {
                auto t = pieceAt(row, nc);
                if (!t || t->color != piece->color) moves.append({row, nc});
            }
        }
    }
    return moves;
}

// ═══════════════════════════════════════════════════════════════════════
//  Helpers
// ═══════════════════════════════════════════════════════════════════════

bool ChessBoard::isInsidePalace(int row, int col, PieceColor side) const {
    if (col < 3 || col > 5) return false;
    if (side == PieceColor::Red)  return row >= 7 && row <= 9;
    else                          return row >= 0 && row <= 2;
}

bool ChessBoard::hasCrossedRiver(int row, PieceColor side) const {
    if (side == PieceColor::Red)  return row <= 4;
    else                          return row >= 5;
}

int ChessBoard::piecesBetween(int r1, int c1, int r2, int c2) const {
    int count = 0;
    if (r1 == r2) {
        int step = (c2 > c1) ? 1 : -1;
        for (int c = c1 + step; c != c2; c += step) {
            if (pieceAt(r1, c)) count++;
        }
    } else if (c1 == c2) {
        int step = (r2 > r1) ? 1 : -1;
        for (int r = r1 + step; r != r2; r += step) {
            if (pieceAt(r, c1)) count++;
        }
    }
    return count;
}

bool ChessBoard::isKingFaceToFace() const {
    QPoint rk = findKing(PieceColor::Red);
    QPoint bk = findKing(PieceColor::Black);
    if (rk.x() < 0 || bk.x() < 0) return false;
    if (rk.y() != bk.y()) return false; // 不在同一列
    // 检查中间是否有棋子
    return piecesBetween(rk.x(), rk.y(), bk.x(), bk.y()) == 0;
}

bool ChessBoard::wouldBeInCheck(int fromRow, int fromCol, int toRow, int toCol) const {
    // 在副本上模拟走子，再检查是否被将军
    ChessBoard copy = *this;
    copy.movePiece(fromRow, fromCol, toRow, toCol);
    // 走完后轮到对方，检查对方是否将军了原走子方
    PieceColor mover = copy.m_currentPlayer; // 已切换，现在是对方
    PieceColor original = (mover == PieceColor::Red) ? PieceColor::Black : PieceColor::Red;
    return copy.isSquareAttacked(copy.findKing(original).x(), copy.findKing(original).y(), mover);
}

QPoint ChessBoard::findKing(PieceColor side) const {
    for (int r = 0; r < ROWS; ++r)
        for (int c = 0; c < COLS; ++c) {
            auto p = pieceAt(r, c);
            if (p && p->type == PieceType::King && p->color == side)
                return {r, c};
        }
    return {-1, -1};
}

bool ChessBoard::isSquareAttacked(int row, int col, PieceColor bySide) const {
    // 临时切换走子方，生成"对方"的原始走法，看是否包含目标格
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            auto p = pieceAt(r, c);
            if (p && p->color == bySide) {
                // rawMovesForPiece 不检查 currentPlayer，只驱逐目标为己方棋子的走法
                auto raw = rawMovesForPiece(r, c);
                for (const auto &m : raw) {
                    if (m.x() == row && m.y() == col) return true;
                }
            }
        }
    }
    // 还要检查将帅对面（走子后可能出现）
    // 但调用此函数时棋盘状态已定，对面检查只需直接判断
    QPoint rk = findKing(PieceColor::Red);
    QPoint bk = findKing(PieceColor::Black);
    if (rk.x() >= 0 && bk.x() >= 0 && rk.y() == bk.y()) {
        if (piecesBetween(rk.x(), rk.y(), bk.x(), bk.y()) == 0)
            return true; // 将帅对面，视为被攻击
    }
    return false;
}

// ═══════════════════════════════════════════════════════════════════════
//  FEN
// ═══════════════════════════════════════════════════════════════════════

QString ChessBoard::toFen() const {
    // FEN 标准顺序：黑方底线 → 红方底线（与国际象棋一致）
    QString fen;
    for (int r = 0; r < ROWS; ++r) {
        int empty = 0;
        for (int c = 0; c < COLS; ++c) {
            auto p = pieceAt(r, c);
            if (p) {
                if (empty > 0) { fen += QChar('0' + empty); empty = 0; }
                fen += p->fenChar();
            } else {
                empty++;
            }
        }
        if (empty > 0) fen += QChar('0' + empty);
        if (r < ROWS - 1) fen += '/';
    }
    fen += (m_currentPlayer == PieceColor::Red) ? " w" : " b";
    // 附加半回合计数（自然限着）和完整回合数
    fen += QStringLiteral(" - - %1 %2")
        .arg(m_halfMoves)
        .arg(m_fullMoveNumber);
    return fen;
}

bool ChessBoard::fromFen(const QString &fen) {
    // 格式: <布局> w|b [- - <halfMoves> <fullMoves>]
    QStringList fields = fen.split(' ', Qt::SkipEmptyParts);
    if (fields.size() < 1) return false;

    // 解析布局（10 行，可能由 '/' 分隔）
    QString placement = fields[0];
    // 如果包含 '/'，拆分为行
    QStringList rows;
    if (placement.contains('/')) {
        rows = placement.split('/');
    } else {
        // 可能是不带斜杠的格式，按 9 列合并成 10 行
        // 不支持，要求标准格式
        return false;
    }
    if (rows.size() != 10) return false;

    // 清空棋盘
    clear();

    // 轮走方
    if (fields.size() >= 2 && fields[1] == "b")
        m_currentPlayer = PieceColor::Black;
    else
        m_currentPlayer = PieceColor::Red;

    // 从第 0 行（黑方底线）开始放置
    for (int r = 0; r < 10; ++r) {
        int col = 0;
        for (const QChar &ch : rows[r]) {
            if (ch.isDigit()) {
                col += ch.digitValue();
            } else {
                PieceColor color = ch.isUpper() ? PieceColor::Red : PieceColor::Black;
                PieceType type;
                QChar lower = ch.toLower();
                if      (lower == 'k') type = PieceType::King;
                else if (lower == 'a') type = PieceType::Advisor;
                else if (lower == 'b') type = PieceType::Elephant;
                else if (lower == 'n') type = PieceType::Horse;
                else if (lower == 'r') type = PieceType::Rook;
                else if (lower == 'c') type = PieceType::Cannon;
                else if (lower == 'p') type = PieceType::Pawn;
                else return false;

                placePiece(r, col, ChessPiece{type, color, r, col});
                col++;
            }
        }
    }

    // 可选字段：半回合数 & 完整回合数
    if (fields.size() >= 5) {
        bool ok;
        int hm = fields[3].toInt(&ok);
        if (ok) m_halfMoves = hm;
        int fm = fields[4].toInt(&ok);
        if (ok) m_fullMoveNumber = fm;
    }

    return true;
}

bool ChessBoard::applyUcciMove(const QString &ucci) {
    if (ucci.length() < 4) return false;
    int fr, fc, tr, tc;
    if (!fromUcciCoord(ucci.mid(0, 2), fr, fc)) return false;
    if (!fromUcciCoord(ucci.mid(2, 2), tr, tc)) return false;
    if (!isValidMove(fr, fc, tr, tc)) return false;
    movePiece(fr, fc, tr, tc);
    return true;
}

QString ChessBoard::toUcciCoord(int row, int col) {
    // 我的内部 row 0 = 黑方底线，Pikafish row 0 = 红方底线
    // 转换: engineRow = 9 - myRow
    return QChar('a' + col) + QString::number(9 - row);
}

bool ChessBoard::fromUcciCoord(const QString &s, int &row, int &col) {
    if (s.length() < 2) return false;
    col = s[0].toLatin1() - 'a';
    if (col < 0 || col > 8) return false;
    bool ok;
    int engineRow = s.mid(1).toInt(&ok);
    if (!ok || engineRow < 0 || engineRow > 9) return false;
    // Pikafish: row 0 = 红方底线，我的内部: row 0 = 黑方底线
    row = 9 - engineRow;
    return true;
}

// ═══════════════════════════════════════════════════════════════════════
//  Zobrist Hashing
// ═══════════════════════════════════════════════════════════════════════

quint64 ChessBoard::zobristHash() const {
    if (!s_zobristInitialized) initZobrist();
    quint64 hash = 0;
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            auto p = pieceAt(r, c);
            if (p) {
                int t = static_cast<int>(p->type);
                int s = (p->color == PieceColor::Red) ? 0 : 1;
                hash ^= s_zobristTable[r][c][t][s];
            }
        }
    }
    if (m_currentPlayer == PieceColor::Red)
        hash ^= s_zobristSide;
    return hash;
}

int ChessBoard::halfMoveClock() const { return m_halfMoves; }

bool ChessBoard::lastMoveWasCapture() const { return m_lastCapture; }

} // namespace ZGXQ
