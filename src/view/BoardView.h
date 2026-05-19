#ifndef BOARDVIEW_H
#define BOARDVIEW_H

#include <QGraphicsView>
#include "model/GameState.h"

namespace ZGXQ {

class BoardScene;

/// 棋盘视图：封装 QGraphicsView，处理缩放和用户输入（鼠标/触摸）
class BoardView : public QGraphicsView {
    Q_OBJECT
public:
    explicit BoardView(GameState *state, QWidget *parent = nullptr);

    void refreshBoard();
    void setLastMove(int fromRow, int fromCol, int toRow, int toCol);
    void setAiThinking(bool thinking);

signals:
    void moveRequested(int fromRow, int fromCol, int toRow, int toCol);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    BoardScene *m_scene;
    GameState *m_gameState;
    bool m_aiThinking = false;
    int m_selectedRow = -1;
    int m_selectedCol = -1;
};

} // namespace ZGXQ

#endif // BOARDVIEW_H
