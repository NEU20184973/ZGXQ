#include "BoardView.h"
#include "BoardScene.h"
#include "model/GameState.h"

#include <QMouseEvent>
#include <QResizeEvent>
#include <QScrollBar>

namespace ZGXQ {

BoardView::BoardView(GameState *state, QWidget *parent)
    : QGraphicsView(parent), m_gameState(state) {
    m_scene = new BoardScene(this);
    setScene(m_scene);
    setRenderHint(QPainter::Antialiasing);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setFrameStyle(QFrame::NoFrame);
    setMouseTracking(true);
    setDragMode(QGraphicsView::NoDrag);

    refreshBoard();
}

void BoardView::refreshBoard() {
    m_scene->rebuildBoard(m_gameState);
    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
}

void BoardView::setLastMove(int fromRow, int fromCol, int toRow, int toCol) {
    m_scene->setLastMove(fromRow, fromCol, toRow, toCol);
}

void BoardView::setAiThinking(bool thinking) {
    m_aiThinking = thinking;
    m_scene->showThinkingOverlay(thinking);
    if (thinking) {
        m_selectedRow = m_selectedCol = -1;
        m_scene->clearHighlights();
    }
}

void BoardView::resizeEvent(QResizeEvent *event) {
    QGraphicsView::resizeEvent(event);
    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
}

void BoardView::mousePressEvent(QMouseEvent *event) {
    if (m_aiThinking) return;

    // 支持触摸和鼠标
    QPointF scenePos = mapToScene(event->pos());
    int row, col;
    if (!m_scene->posToBoard(scenePos, row, col)) {
        // 点击了棋盘外部，取消选择
        m_selectedRow = m_selectedCol = -1;
        m_scene->clearHighlights();
        return;
    }

    if (m_gameState->result() != GameResult::None) {
        // 游戏已结束，不接受走子
        return;
    }

    if (m_selectedRow < 0) {
        // ── 选择棋子 ──
        auto piece = m_gameState->board().pieceAt(row, col);
        if (piece && piece->color == m_gameState->board().currentPlayer()) {
            m_selectedRow = row;
            m_selectedCol = col;
            m_scene->highlightPiece(row, col);
            m_scene->showLegalMoves(m_gameState->board().legalMoves(row, col));
        }
    } else {
        // ── 尝试走子 ──
        int fr = m_selectedRow, fc = m_selectedCol;
        m_selectedRow = m_selectedCol = -1;
        m_scene->clearHighlights();

        // 如果点击了同一个棋子，取消选择
        if (fr == row && fc == col) return;

        emit moveRequested(fr, fc, row, col);
    }
}

void BoardView::mouseReleaseEvent(QMouseEvent *event) {
    QGraphicsView::mouseReleaseEvent(event);
}

} // namespace ZGXQ
