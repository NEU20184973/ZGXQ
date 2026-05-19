#ifndef BOARDSCENE_H
#define BOARDSCENE_H

#include <QGraphicsScene>
#include <QPoint>

namespace ZGXQ {

class GameState;

/// 棋盘场景：使用 SVG 矢量图绘制棋盘底纹和棋子
class BoardScene : public QGraphicsScene {
    Q_OBJECT
public:
    explicit BoardScene(QObject *parent = nullptr);

    /// 根据 GameState 重建整个场景
    void rebuildBoard(const GameState *state);

    /// 高亮选中的棋子
    void highlightPiece(int row, int col);

    /// 显示合法走位点
    void showLegalMoves(const QVector<QPoint> &moves);

    /// 清除所有高亮
    void clearHighlights();

    /// 设置上一步走子起止位置（用于走子高亮），(-1,-1) 清除
    void setLastMove(int fromRow, int fromCol, int toRow, int toCol);

    /// 显示/隐藏 AI 思考遮罩
    void showThinkingOverlay(bool show);

    /// 将场景坐标映射到棋盘行列
    bool posToBoard(const QPointF &pos, int &row, int &col) const;

private:
    void drawBoardBackground();
    void drawPieces(const GameState *state);

    /// 棋盘格子行列 → 场景坐标（交叉点中心）
    QPointF cellToScene(int row, int col) const;

    // ── 布局常量 ──
    static constexpr int COLS = 9;
    static constexpr int ROWS = 10;
    static constexpr double MARGIN = 50.0;       // 棋盘边距
    static constexpr double CELL   = 62.0;       // 格子大小
    static constexpr double PIECE_R = 28.0;      // 棋子半径

    double m_boardW = 0;
    double m_boardH = 0;

    // 当前高亮元素（避免重复添加）
    QGraphicsEllipseItem *m_selHighlight = nullptr;
    QVector<QGraphicsEllipseItem *> m_moveDots;
    QGraphicsRectItem *m_thinkingOverlay = nullptr;
    QGraphicsTextItem *m_thinkingText = nullptr;

    // 上一步走子高亮坐标（-1 = 无）
    int m_lastFromRow = -1, m_lastFromCol = -1;
    int m_lastToRow   = -1, m_lastToCol   = -1;
};

} // namespace ZGXQ

#endif // BOARDSCENE_H
