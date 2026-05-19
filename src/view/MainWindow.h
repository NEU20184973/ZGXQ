#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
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

/// 主窗口：管理入口页 → 中间页 → 游戏页的导航
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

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
    void requestAiMove();
    void updateGameUI();

    QStackedWidget *m_stack;
    HomePage *m_homePage;
    PvAISetupPage *m_setupPage;
    HistoryPage *m_historyPage;
    ReplayPage *m_replayPage;
    QWidget *m_gamePage;

    GameState *m_gameState;
    PikafishEngine *m_engine;
    GameRecorder *m_recorder;
    BoardView *m_boardView;
    QLabel *m_statusLabel;
    QPushButton *m_newGameBtn;
    QPushButton *m_undoBtn;
    QPushButton *m_resignBtn;
    QPushButton *m_backBtn;

    bool m_aiThinking = false;
    int m_currentElo = 400;
};

} // namespace ZGXQ

#endif // MAINWINDOW_H
