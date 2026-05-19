#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QStackedLayout>
#include <QLabel>
#include <QPushButton>
#include "model/GameState.h"

namespace ZGXQ {

class PikafishEngine;
class BoardView;
class HomePage;
class PvAISetupPage;
class HistoryPage;
class ReplayPage;
class GameRecorder;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onPvP();
    void onPvAiSetup();
    void onPvAiStart();
    void onHistory();
    void onHistorySelected(const QString &filePath);
    void startGame(GameMode mode, PlayerSide side, int elo);
    void onNewGame();
    void onResign();
    void onUndo();
    void onReturnHome();
    void onUserMove(int fromRow, int fromCol, int toRow, int toCol);
    void onAiBestMove(const QString &moveStr, const QString &ponderStr);
    void onEngineError(const QString &msg);

private:
    void initEngine();
    void setupGamePage();
    void setupMiddlePages();
    void setupConnections();
    void applyGameLayout();
    void selectActiveWidgets(bool landscape);
    void requestAiMove();
    void updateGameUI();

    QStackedWidget *m_stack;
    HomePage *m_homePage;
    PvAISetupPage *m_setupPage;
    HistoryPage *m_historyPage;
    ReplayPage *m_replayPage;
    QWidget *m_gamePage;

    // 游戏页双布局
    QStackedLayout *m_gameLayout;
    QWidget *m_portraitRoot;
    QWidget *m_landscapeRoot;
    bool m_lastLandscape = false;

    GameState *m_gameState;
    PikafishEngine *m_engine;
    GameRecorder *m_recorder;

    // 竖屏控件
    BoardView *m_boardView_p;
    QLabel *m_statusLabel_p;
    QPushButton *m_backBtn_p, *m_newGameBtn_p, *m_undoBtn_p, *m_resignBtn_p;

    // 横屏控件
    BoardView *m_boardView_l;
    QLabel *m_statusLabel_l;
    QPushButton *m_backBtn_l, *m_newGameBtn_l, *m_undoBtn_l, *m_resignBtn_l;

    // 当前活跃的控件集（根据布局）
    BoardView *m_boardView = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_backBtn = nullptr, *m_newGameBtn = nullptr;
    QPushButton *m_undoBtn = nullptr, *m_resignBtn = nullptr;

    bool m_aiThinking = false;
    int m_currentElo = 400;
};

} // namespace ZGXQ
#endif
