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

static QPushButton *makeToolBtn(const QString &text, QWidget *parent) {
    auto *b = new QPushButton(text, parent);
    b->setStyleSheet(TOOL_BTN);
    return b;
}

void MainWindow::setupGamePage() {
    m_gamePage = new QWidget(this);
    m_gamePage->setStyleSheet("background: #2a2018;");

    m_gameLayout = new QStackedLayout(m_gamePage);
    m_gameLayout->setStackingMode(QStackedLayout::StackAll); // will switch manually

    // ═══ 竖屏布局 ═══
    m_portraitRoot = new QWidget();
    m_portraitRoot->setStyleSheet("background: #2a2018;");
    auto *pl = new QVBoxLayout(m_portraitRoot);
    pl->setContentsMargins(0, 0, 0, 0); pl->setSpacing(0);

    auto *toolP = new QWidget(); toolP->setStyleSheet("background: #2a2018;");
    auto *tpl = new QHBoxLayout(toolP); tpl->setContentsMargins(8, 4, 8, 4);
    m_backBtn_p = makeToolBtn(QStringLiteral("← 返回"), toolP);
    m_statusLabel_p = new QLabel(QStringLiteral("🔴 红方走棋"));
    m_statusLabel_p->setStyleSheet("color:#e0d080; font-size:15px; font-weight:bold; background:transparent;");
    m_newGameBtn_p = makeToolBtn(QStringLiteral("新游戏"), toolP);
    m_undoBtn_p = makeToolBtn(QStringLiteral("悔棋"), toolP); m_undoBtn_p->setEnabled(false);
    m_resignBtn_p = makeToolBtn(QStringLiteral("认输"), toolP);
    m_resignBtn_p->setStyleSheet(QString(TOOL_BTN) + "QPushButton { color: #f08080; }");
    tpl->addWidget(m_backBtn_p); tpl->addWidget(m_statusLabel_p, 1);
    tpl->addWidget(m_newGameBtn_p); tpl->addWidget(m_undoBtn_p); tpl->addWidget(m_resignBtn_p);
    pl->addWidget(toolP);

    m_boardView_p = new BoardView(m_gameState);
    m_boardView_p->setStyleSheet("background: #2a2018;");
    pl->addWidget(m_boardView_p, 1);
    m_gameLayout->addWidget(m_portraitRoot);

    // ═══ 横屏布局 ═══
    m_landscapeRoot = new QWidget();
    m_landscapeRoot->setStyleSheet("background: #2a2018;");
    auto *ll = new QVBoxLayout(m_landscapeRoot);
    ll->setContentsMargins(0, 0, 0, 0); ll->setSpacing(0);

    auto *toolL = new QWidget(); toolL->setStyleSheet("background: #2a2018;");
    auto *tll = new QHBoxLayout(toolL); tll->setContentsMargins(8, 2, 8, 2);
    m_backBtn_l = makeToolBtn(QStringLiteral("← 返回"), toolL);
    tll->addWidget(m_backBtn_l); tll->addStretch();
    ll->addWidget(toolL);

    auto *body = new QHBoxLayout();
    m_boardView_l = new BoardView(m_gameState);
    m_boardView_l->setStyleSheet("background: #2a2018;");
    body->addWidget(m_boardView_l, 65);

    auto *side = new QWidget(); side->setStyleSheet("background: #2a2018;"); side->setMaximumWidth(280);
    auto *sp = new QVBoxLayout(side); sp->setContentsMargins(12, 16, 12, 16); sp->setSpacing(12);
    m_statusLabel_l = new QLabel(QStringLiteral("🔴 红方走棋"));
    m_statusLabel_l->setStyleSheet("color:#e0d080; font-size:15px; font-weight:bold; background:transparent;");
    sp->addWidget(m_statusLabel_l); sp->addSpacing(8);
    m_newGameBtn_l = makeToolBtn(QStringLiteral("新游戏"), side);
    m_undoBtn_l = makeToolBtn(QStringLiteral("悔棋"), side); m_undoBtn_l->setEnabled(false);
    m_resignBtn_l = makeToolBtn(QStringLiteral("认输"), side);
    m_resignBtn_l->setStyleSheet(QString(TOOL_BTN) + "QPushButton { color: #f08080; }");
    sp->addWidget(m_newGameBtn_l); sp->addWidget(m_undoBtn_l); sp->addWidget(m_resignBtn_l);
    sp->addStretch();
    body->addWidget(side, 35);
    ll->addLayout(body, 1);
    m_gameLayout->addWidget(m_landscapeRoot);

    // 初始设置活跃控件为竖屏
    selectActiveWidgets(false);
    m_gamePage->installEventFilter(this);
}

void MainWindow::selectActiveWidgets(bool landscape) {
    if (landscape) {
        m_boardView = m_boardView_l; m_statusLabel = m_statusLabel_l;
        m_backBtn = m_backBtn_l; m_newGameBtn = m_newGameBtn_l;
        m_undoBtn = m_undoBtn_l; m_resignBtn = m_resignBtn_l;
    } else {
        m_boardView = m_boardView_p; m_statusLabel = m_statusLabel_p;
        m_backBtn = m_backBtn_p; m_newGameBtn = m_newGameBtn_p;
        m_undoBtn = m_undoBtn_p; m_resignBtn = m_resignBtn_p;
    }
}

void MainWindow::applyGameLayout() {
    bool landscape = (width() > 0 && height() > 0 && width() / (double)height() > 1.2);
    if (landscape == m_lastLandscape) return;
    m_lastLandscape = landscape;
    selectActiveWidgets(landscape);
    m_gameLayout->setCurrentIndex(landscape ? 1 : 0);
    m_boardView->refreshBoard();
    updateGameUI();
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

    // 连接两组控件到相同槽
    connect(m_boardView_p, &BoardView::moveRequested, this, &MainWindow::onUserMove);
    connect(m_boardView_l, &BoardView::moveRequested, this, &MainWindow::onUserMove);
    connect(m_backBtn_p, &QPushButton::clicked, this, &MainWindow::onReturnHome);
    connect(m_backBtn_l, &QPushButton::clicked, this, &MainWindow::onReturnHome);
    connect(m_newGameBtn_p, &QPushButton::clicked, this, &MainWindow::onNewGame);
    connect(m_newGameBtn_l, &QPushButton::clicked, this, &MainWindow::onNewGame);
    connect(m_undoBtn_p, &QPushButton::clicked, this, &MainWindow::onUndo);
    connect(m_undoBtn_l, &QPushButton::clicked, this, &MainWindow::onUndo);
    connect(m_resignBtn_p, &QPushButton::clicked, this, &MainWindow::onResign);
    connect(m_resignBtn_l, &QPushButton::clicked, this, &MainWindow::onResign);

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

    QString text;
    if (m_gameState->result() != GameResult::None) {
        text = m_gameState->resultText();
    } else if (m_aiThinking) {
        text = QStringLiteral("⏳ AI 思考中…");
    } else {
        text = (m_gameState->board().currentPlayer() == PieceColor::Red)
            ? QStringLiteral("🔴 红方走棋") : QStringLiteral("⚫ 黑方走棋");
    }
    m_statusLabel_p->setText(text);
    m_statusLabel_l->setText(text);
    auto setBtn = [](QPushButton *b, bool en) { if (b) b->setEnabled(en); };
    setBtn(m_undoBtn_p, !m_aiThinking && m_gameState->result() == GameResult::None);
    setBtn(m_resignBtn_p, m_gameState->result() == GameResult::None);
    setBtn(m_undoBtn_l, !m_aiThinking && m_gameState->result() == GameResult::None);
    setBtn(m_resignBtn_l, m_gameState->result() == GameResult::None);
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    if (obj == m_gamePage && event->type() == QEvent::Resize)
        applyGameLayout();
    return QMainWindow::eventFilter(obj, event);
}

} // namespace ZGXQ
