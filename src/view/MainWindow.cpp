#include "MainWindow.h"
#include "utility/Logger.h"
#include "utility/GameRecorder.h"
#include "HomePage.h"
#include "PvAISetupPage.h"
#include "HistoryPage.h"
#include "ReplayPage.h"
#include "BoardView.h"
#include "engine/PikafishEngine.h"
#include "engine/EngineDeploy.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QApplication>
#include <QDateTime>
#include <QMessageBox>

namespace ZGXQ {

static const char *TOOL_BTN = R"(
    QPushButton {
        font-size: 13px;
        font-weight: bold;
        color: #f0e0c0;
        background: #4a3a2a;
        border: 1px solid #6a5a40;
        border-radius: 8px;
        padding: 6px 14px;
    }
    QPushButton:hover {
        background: #5a4a3a;
        border-color: #8a7a50;
    }
    QPushButton:pressed {
        background: #3a2a1a;
    }
)";

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("中国象棋 — ZGXQ"));
    setMinimumSize(640, 480);
    resize(900, 700);

    m_gameState = new GameState(this);
    m_engine = new PikafishEngine(this);
    m_recorder = new GameRecorder(m_gameState, this);

    m_stack = new QStackedWidget(this);
    m_stack->setStyleSheet("background: #1e1928;");  // 统一深色基底
    setCentralWidget(m_stack);

    m_homePage = new HomePage(this);
    m_stack->addWidget(m_homePage);          // index 0

    setupMiddlePages();                       // index 1, 2

    setupGamePage();
    m_stack->addWidget(m_gamePage);          // index 3

    m_replayPage = new ReplayPage(this);
    m_stack->addWidget(m_replayPage);         // index 4

    m_stack->setCurrentIndex(0);

    setupConnections();
    initEngine();
}

MainWindow::~MainWindow() {
    m_engine->stop();
}

void MainWindow::initEngine() {
    // 优先从 qrc 提取（静态打包），fallback 到文件部署
    QString enginePath = EngineDeploy::deployFromQrc();
    if (enginePath.isEmpty())
        enginePath = EngineDeploy::deployEngine();

    if (!enginePath.isEmpty() && m_engine->start(enginePath)) {
        Logger::info(QStringLiteral("引擎部署成功: %1").arg(enginePath));
        m_engine->setElo(m_currentElo);
    } else {
        Logger::warn(QStringLiteral("引擎不可用"));
    }
}

void MainWindow::setupMiddlePages() {
    m_setupPage = new PvAISetupPage(this);
    m_stack->addWidget(m_setupPage);          // index 1

    m_historyPage = new HistoryPage(this);
    m_stack->addWidget(m_historyPage);         // index 2
}

void MainWindow::setupGamePage() {
    m_gamePage = new QWidget(this);
    m_gamePage->setStyleSheet("background: #2a2018;");

    auto *layout = new QVBoxLayout(m_gamePage);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *toolbar = new QWidget(m_gamePage);
    toolbar->setStyleSheet("background: #2a2018;");
    auto *tbLayout = new QHBoxLayout(toolbar);
    tbLayout->setContentsMargins(8, 4, 8, 4);
    tbLayout->setSpacing(8);

    m_backBtn = new QPushButton(QStringLiteral("← 返回"), toolbar);
    m_backBtn->setStyleSheet(TOOL_BTN);
    tbLayout->addWidget(m_backBtn);

    m_statusLabel = new QLabel(QStringLiteral("🔴 红方走棋"), toolbar);
    m_statusLabel->setStyleSheet("color: #e0d080; font-size:15px; font-weight:bold; background:transparent;");
    tbLayout->addWidget(m_statusLabel, 1);

    m_newGameBtn = new QPushButton(QStringLiteral("新游戏"), toolbar);
    m_newGameBtn->setStyleSheet(TOOL_BTN);
    tbLayout->addWidget(m_newGameBtn);

    m_undoBtn = new QPushButton(QStringLiteral("悔棋"), toolbar);
    m_undoBtn->setStyleSheet(TOOL_BTN);
    m_undoBtn->setEnabled(false);
    tbLayout->addWidget(m_undoBtn);

    m_resignBtn = new QPushButton(QStringLiteral("认输"), toolbar);
    m_resignBtn->setStyleSheet(QString(TOOL_BTN) + "QPushButton { color: #f08080; }");
    tbLayout->addWidget(m_resignBtn);

    layout->addWidget(toolbar);

    m_boardView = new BoardView(m_gameState, m_gamePage);
    m_boardView->setStyleSheet("background: #2a2018;");
    layout->addWidget(m_boardView, 1);
}

void MainWindow::setupConnections() {
    connect(m_homePage, &HomePage::pvpClicked, this, &MainWindow::onPvP);
    connect(m_homePage, &HomePage::pvaiSetupClicked, this, &MainWindow::onPvAiSetup);
    connect(m_homePage, &HomePage::historyClicked, this, &MainWindow::onHistory);

    connect(m_setupPage, &PvAISetupPage::startClicked, this, &MainWindow::onPvAiStart);
    connect(m_setupPage, &PvAISetupPage::backClicked, this, [this]() { m_stack->setCurrentIndex(0); });

    connect(m_historyPage, &HistoryPage::backClicked, this, [this]() { m_stack->setCurrentIndex(0); });
    connect(m_historyPage, &HistoryPage::gameSelected, this, &MainWindow::onHistorySelected);
    connect(m_replayPage, &ReplayPage::backClicked, this, [this]() { m_stack->setCurrentIndex(2); });

    connect(m_newGameBtn, &QPushButton::clicked, this, &MainWindow::onNewGame);
    connect(m_resignBtn, &QPushButton::clicked, this, &MainWindow::onResign);
    connect(m_undoBtn, &QPushButton::clicked, this, &MainWindow::onUndo);
    connect(m_backBtn, &QPushButton::clicked, this, &MainWindow::onReturnHome);

    connect(m_boardView, &BoardView::moveRequested, this, &MainWindow::onUserMove);

    connect(m_engine, &PikafishEngine::bestMove, this, &MainWindow::onAiBestMove);
    connect(m_engine, &PikafishEngine::engineError, this, &MainWindow::onEngineError);
    connect(m_engine, &PikafishEngine::engineStopped, this, [this]() {
        if (m_aiThinking) {
            Logger::warn(QStringLiteral("引擎退出时仍在思考，重置状态"));
            m_aiThinking = false;
            m_boardView->setAiThinking(false);
            updateGameUI();
        }
    });
    connect(m_engine, &PikafishEngine::engineStarted, this, [this]() {
        if (m_gameState->mode() == GameMode::PvAI &&
            m_gameState->result() == GameResult::None &&
            m_gameState->board().currentPlayer() == m_gameState->aiColor()) {
            requestAiMove();
        }
    });

    connect(m_gameState, &GameState::gameOver, this, [this](GameResult) {
        m_aiThinking = false;
        m_boardView->setAiThinking(false);
        updateGameUI();
    });
}

void MainWindow::onPvP() {
    Logger::info(QStringLiteral("入口 → 人人对战"));
    startGame(GameMode::PvP, PlayerSide::Red, m_currentElo);
}

void MainWindow::onPvAiSetup() {
    m_stack->setCurrentIndex(1);   // → PvAISetupPage
}

void MainWindow::onPvAiStart() {
    int elo = m_setupPage->selectedElo();
    PlayerSide side = m_setupPage->selectedSide();
    Logger::info(QStringLiteral("人机对战开始 (ELO=%1, 玩家=%2)")
        .arg(elo).arg(static_cast<int>(side)));
    startGame(GameMode::PvAI, side, elo);
}

void MainWindow::startGame(GameMode mode, PlayerSide side, int elo) {
    m_aiThinking = false;
    m_engine->stopThinking();

    m_gameState->setMode(mode);
    m_gameState->setPlayerSide(side);

    if (mode == GameMode::PvAI) {
        m_currentElo = elo;
        m_engine->setElo(elo);
        if (!m_engine->isRunning()) {
            initEngine();
        }
    }

    updateGameUI();
    m_boardView->refreshBoard();
    m_stack->setCurrentIndex(3);
    m_recorder->newGame();

    if (mode == GameMode::PvAI &&
        m_gameState->board().currentPlayer() == m_gameState->aiColor()) {
        requestAiMove();
    }
}

void MainWindow::onReturnHome() {
    Logger::info(QStringLiteral("返回入口页"));
    m_aiThinking = false;
    m_engine->stopThinking();
    m_gameState->newGame();
    m_boardView->setLastMove(-1, -1, -1, -1);
    m_boardView->refreshBoard();
    m_stack->setCurrentIndex(0);
}

void MainWindow::onHistory() {
    m_stack->setCurrentIndex(2);   // → HistoryPage
}

void MainWindow::onHistorySelected(const QString &filePath) {
    m_replayPage->loadFile(filePath);
    m_stack->setCurrentIndex(4);
}

void MainWindow::onNewGame() {
    Logger::info(QStringLiteral("新游戏"));
    m_aiThinking = false;
    m_engine->stopThinking();
    m_gameState->newGame();
    m_recorder->newGame();
    updateGameUI();
    m_boardView->refreshBoard();

    if (m_gameState->mode() == GameMode::PvAI &&
        m_gameState->board().currentPlayer() == m_gameState->aiColor()) {
        requestAiMove();
    }
}

void MainWindow::onResign() {
    if (m_gameState->result() != GameResult::None) return;
    Logger::info(QStringLiteral("认输"));
    m_gameState->resign();
    m_aiThinking = false;
    m_engine->stopThinking();
    m_boardView->setAiThinking(false);
    updateGameUI();
    m_boardView->refreshBoard();
}

void MainWindow::onUndo() {
    if (m_aiThinking) return;
    if (m_gameState->result() != GameResult::None) return;
    Logger::info(QStringLiteral("悔棋"));

    if (m_gameState->mode() == GameMode::PvAI) {
        m_engine->stopThinking();
        m_gameState->undoMove();
        if (m_gameState->board().currentPlayer() != m_gameState->playerColor()) {
            m_gameState->undoMove();
        }
    } else {
        m_gameState->undoMove();
    }
    updateGameUI();
    m_boardView->refreshBoard();
}

void MainWindow::onUserMove(int fromRow, int fromCol, int toRow, int toCol) {
    if (m_aiThinking) return;
    if (m_gameState->result() != GameResult::None) return;

    if (!m_gameState->makeMove(fromRow, fromCol, toRow, toCol)) {
        m_boardView->refreshBoard();
        return;
    }

    updateGameUI();
    m_boardView->refreshBoard();

    if (m_gameState->mode() == GameMode::PvAI &&
        m_gameState->result() == GameResult::None &&
        m_gameState->board().currentPlayer() == m_gameState->aiColor()) {
        requestAiMove();
    }
}

void MainWindow::onAiBestMove(const QString &moveStr, const QString &ponderStr) {
    Logger::info(QStringLiteral("AI 走子: %1").arg(moveStr));
    Q_UNUSED(ponderStr)
    m_aiThinking = false;
    m_boardView->setAiThinking(false);

    if (!m_gameState->applyUcciMove(moveStr)) {
        m_statusLabel->setText(QStringLiteral("AI 返回非法走子: %1").arg(moveStr));
        return;
    }

    updateGameUI();
    m_boardView->refreshBoard();
}

void MainWindow::onEngineError(const QString &msg) {
    Logger::error(QStringLiteral("引擎错误: %1").arg(msg));
    m_statusLabel->setText(QStringLiteral("⚠ %1").arg(msg));
    m_aiThinking = false;
    m_boardView->setAiThinking(false);
}

void MainWindow::requestAiMove() {
    Logger::info(QStringLiteral("请求 AI 走子"));
    if (m_aiThinking) return;
    if (m_gameState->result() != GameResult::None) return;
    if (!m_engine->isReady()) {
        m_statusLabel->setText(QStringLiteral("⏳ 引擎初始化中…"));
        return;
    }

    m_aiThinking = true;
    m_boardView->setAiThinking(true);

    QString fen = m_gameState->board().toFen();
    Logger::debug(QStringLiteral("发送 FEN: %1").arg(fen));
    m_engine->positionFen(fen);
    m_engine->goMovetime(1000);
    updateGameUI();
}

void MainWindow::updateGameUI() {
    // 上一步走子高亮
    auto last = m_gameState->lastMove();
    if (last) {
        m_boardView->setLastMove(last->fromRow, last->fromCol, last->toRow, last->toCol);
    }

    if (m_gameState->result() != GameResult::None) {
        m_statusLabel->setText(m_gameState->resultText());
    } else if (m_aiThinking) {
        m_statusLabel->setText(QStringLiteral("⏳ AI 思考中…"));
    } else {
        QString side = (m_gameState->board().currentPlayer() == PieceColor::Red)
            ? QStringLiteral("🔴 红方走棋") : QStringLiteral("⚫ 黑方走棋");
        m_statusLabel->setText(side);
    }
    m_undoBtn->setEnabled(!m_aiThinking && m_gameState->result() == GameResult::None);
    m_resignBtn->setEnabled(m_gameState->result() == GameResult::None);
}

} // namespace ZGXQ
