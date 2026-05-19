#include "BoardScene.h"
#include "model/GameState.h"
#include "model/ChessPiece.h"

#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <cmath>

namespace ZGXQ {

BoardScene::BoardScene(QObject *parent) : QGraphicsScene(parent) {
    m_boardW = MARGIN * 2 + CELL * (COLS - 1);
    m_boardH = MARGIN * 2 + CELL * (ROWS - 1);
    setSceneRect(0, 0, m_boardW, m_boardH);
}

// ═══════════════════════════════════════════════════════════════════════
//  Public interface
// ═══════════════════════════════════════════════════════════════════════

void BoardScene::rebuildBoard(const GameState *state) {
    clear();
    m_selHighlight = nullptr;
    m_moveDots.clear();
    m_thinkingOverlay = nullptr;
    m_thinkingText = nullptr;

    drawBoardBackground();
    if (state) {
        drawPieces(state);
    }
}

void BoardScene::highlightPiece(int row, int col) {
    clearHighlights();
    QPointF center = cellToScene(row, col);
    m_selHighlight = addEllipse(
        center.x() - PIECE_R - 4, center.y() - PIECE_R - 4,
        (PIECE_R + 4) * 2, (PIECE_R + 4) * 2,
        QPen(QColor(255, 180, 0), 3.5),
        Qt::NoBrush);
    m_selHighlight->setZValue(20);
}

void BoardScene::showLegalMoves(const QVector<QPoint> &moves) {
    for (const auto &m : moves) {
        QPointF center = cellToScene(m.x(), m.y());
        double r = 7;
        auto *dot = addEllipse(center.x() - r, center.y() - r, r * 2, r * 2,
            Qt::NoPen, QBrush(QColor(0, 160, 0, 180)));
        dot->setZValue(15);
        m_moveDots.append(dot);
    }
}

void BoardScene::clearHighlights() {
    if (m_selHighlight) {
        removeItem(m_selHighlight);
        delete m_selHighlight;
        m_selHighlight = nullptr;
    }
    for (auto *dot : m_moveDots) {
        removeItem(dot);
        delete dot;
    }
    m_moveDots.clear();
}

void BoardScene::showThinkingOverlay(bool show) {
    if (show && !m_thinkingOverlay) {
        m_thinkingOverlay = addRect(sceneRect(), Qt::NoPen,
            QColor(0, 0, 0, 80));
        m_thinkingOverlay->setZValue(100);

        m_thinkingText = addText(QStringLiteral("AI 思考中…"));
        QFont f(QStringLiteral("Microsoft YaHei"), 20, QFont::Bold);
        m_thinkingText->setFont(f);
        m_thinkingText->setDefaultTextColor(QColor(255, 255, 255));
        QRectF tr = m_thinkingText->boundingRect();
        m_thinkingText->setPos(
            (m_boardW - tr.width()) / 2,
            m_boardH / 2 - tr.height());
        m_thinkingText->setZValue(101);
    } else if (!show && m_thinkingOverlay) {
        removeItem(m_thinkingOverlay);
        removeItem(m_thinkingText);
        delete m_thinkingOverlay;
        delete m_thinkingText;
        m_thinkingOverlay = nullptr;
        m_thinkingText = nullptr;
    }
}

void BoardScene::setLastMove(int fromRow, int fromCol, int toRow, int toCol) {
    m_lastFromRow = fromRow;
    m_lastFromCol = fromCol;
    m_lastToRow   = toRow;
    m_lastToCol   = toCol;
}

bool BoardScene::posToBoard(const QPointF &pos, int &row, int &col) const {
    double fx = (pos.x() - MARGIN) / CELL;
    double fy = (pos.y() - MARGIN) / CELL;
    col = static_cast<int>(std::round(fx));
    row = static_cast<int>(std::round(fy));

    if (row < 0 || row >= ROWS || col < 0 || col >= COLS)
        return false;

    // 检查点击处是否足够接近交叉点
    QPointF center = cellToScene(row, col);
    double dx = pos.x() - center.x();
    double dy = pos.y() - center.y();
    return (dx * dx + dy * dy) <= (PIECE_R * PIECE_R * 1.1);
}

// ═══════════════════════════════════════════════════════════════════════
//  Drawing
// ═══════════════════════════════════════════════════════════════════════

void BoardScene::drawBoardBackground() {
    // 底板颜色
    auto *bg = addRect(0, 0, m_boardW, m_boardH,
        Qt::NoPen, QColor(238, 207, 161));
    bg->setZValue(-20);

    QPen linePen(QColor(70, 40, 10), 1.8);
    QPen edgePen(QColor(70, 40, 10), 2.5);

    // ── 横线 ──
    for (int r = 0; r < ROWS; ++r) {
        double y = MARGIN + r * CELL;
        auto *line = addLine(MARGIN, y, MARGIN + CELL * (COLS - 1), y, linePen);
        line->setZValue(-10);
    }

    // ── 竖线 ──
    for (int c = 0; c < COLS; ++c) {
        double x = MARGIN + c * CELL;
        auto *l1 = addLine(x, MARGIN, x, MARGIN + CELL * 4,
            (c == 0 || c == COLS - 1) ? edgePen : linePen);
        l1->setZValue(-10);
        auto *l2 = addLine(x, MARGIN + CELL * 5, x, MARGIN + CELL * 9,
            (c == 0 || c == COLS - 1) ? edgePen : linePen);
        l2->setZValue(-10);
    }

    // ── 九宫格斜线 ──
    QPen diagPen(QColor(70, 40, 10), 1.2, Qt::DashLine);
    for (int side = 0; side < 2; ++side) {
        int base = side * 7;
        double yT = MARGIN + base * CELL;
        double yB = MARGIN + (base + 2) * CELL;
        double xL = MARGIN + 3 * CELL;
        double xR = MARGIN + 5 * CELL;
        auto *d1 = addLine(xL, yT, xR, yB, diagPen); d1->setZValue(-10);
        auto *d2 = addLine(xR, yT, xL, yB, diagPen); d2->setZValue(-10);
    }

    // ── 楚河汉界 ──
    auto *river = addText(QStringLiteral("楚  河           汉  界"));
    QFont rf(QStringLiteral("KaiTi"), 22, QFont::Bold);
    river->setFont(rf);
    river->setDefaultTextColor(QColor(70, 40, 10));
    river->setPos(MARGIN + CELL * 1.4, MARGIN + CELL * 4.3);
    river->setZValue(-5);
}

void BoardScene::drawPieces(const GameState *state) {
    const auto &board = state->board();
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            auto piece = board.pieceAt(r, c);
            if (!piece) continue;

            QPointF center = cellToScene(r, c);

            // ── 矢量绘制棋子：外圈 + 底色 + 居中中文 ──
            auto *circle = addEllipse(
                center.x() - PIECE_R, center.y() - PIECE_R,
                PIECE_R * 2, PIECE_R * 2,
                QPen(QColor(100, 60, 20), 2.2),
                QBrush(QColor(250, 240, 215)));
            circle->setZValue(10);

            auto *text = addText(piece->symbol());
            QFont f(QStringLiteral("KaiTi"), 26, QFont::Bold);
            text->setFont(f);
            text->setDefaultTextColor(
                piece->color == PieceColor::Red
                    ? QColor(190, 30, 30)
                    : QColor(20, 20, 20));
            QRectF tr = text->boundingRect();
            text->setPos(center.x() - tr.width() / 2,
                         center.y() - tr.height() / 2);
            text->setZValue(11);
        }
    }

    // ── 上一步走子高亮：四角括号标记 ──
    if (m_lastFromRow >= 0 && m_lastToRow >= 0) {
        QPen pen(QColor(220, 30, 30), 3.0); // 红色不透明
        double r = PIECE_R + 4;  // 括号半径
        double len = 10.0;       // 括号臂长

        auto drawBrackets = [&](int row, int col) {
            QPointF c = cellToScene(row, col);
            double x = c.x(), y = c.y();
            // 左上 ┌
            addLine(x - r, y - r + len, x - r, y - r, pen)->setZValue(12);
            addLine(x - r, y - r, x - r + len, y - r, pen)->setZValue(12);
            // 右上 ┐
            addLine(x + r - len, y - r, x + r, y - r, pen)->setZValue(12);
            addLine(x + r, y - r, x + r, y - r + len, pen)->setZValue(12);
            // 左下 └
            addLine(x - r, y + r - len, x - r, y + r, pen)->setZValue(12);
            addLine(x - r, y + r, x - r + len, y + r, pen)->setZValue(12);
            // 右下 ┘
            addLine(x + r - len, y + r, x + r, y + r, pen)->setZValue(12);
            addLine(x + r, y + r, x + r, y + r - len, pen)->setZValue(12);
        };

        drawBrackets(m_lastFromRow, m_lastFromCol);
        drawBrackets(m_lastToRow, m_lastToCol);
    }
}

QPointF BoardScene::cellToScene(int row, int col) const {
    return QPointF(MARGIN + col * CELL, MARGIN + row * CELL);
}

} // namespace ZGXQ
