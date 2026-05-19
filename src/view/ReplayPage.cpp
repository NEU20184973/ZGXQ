#include "ReplayPage.h"
#include "utility/notation/NotationParser.h"
#include "model/GameState.h"
#include "model/ChessBoard.h"
#include "view/BoardView.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>

namespace ZGXQ {

ReplayPage::ReplayPage(QWidget *parent) : QWidget(parent) {
    m_gameState = new GameState(this);
    m_gameState->newGame();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // 整页背景 = 棋盘底色
    setStyleSheet("background: #2a2018;");

    // ── 顶部栏 ──
    auto *topBar = new QWidget(this);
    topBar->setStyleSheet("background: #2a2018;");
    auto *tbLayout = new QHBoxLayout(topBar);
    tbLayout->setContentsMargins(8, 4, 8, 4);

    auto *backBtn = new QPushButton(QStringLiteral("← 返回"), topBar);
    backBtn->setStyleSheet(R"(
        QPushButton { font-size:13px; font-weight:bold; color:#f0e0c0; background:#4a3a2a;
            border:1px solid #6a5a40; border-radius:8px; padding:6px 14px; }
        QPushButton:hover { background:#5a4a3a; }
    )");
    tbLayout->addWidget(backBtn);

    m_stepLabel = new QLabel(topBar);
    m_stepLabel->setStyleSheet("color:#e0d080; font-size:14px; font-weight:bold; background:transparent;");
    tbLayout->addWidget(m_stepLabel, 1);

    m_resultLabel = new QLabel(topBar);
    m_resultLabel->setStyleSheet("color:#a09070; font-size:12px; background:transparent;");
    tbLayout->addWidget(m_resultLabel);

    layout->addWidget(topBar);

    // ── 棋盘 ──
    m_boardView = new BoardView(m_gameState, this);
    m_boardView->setEnabled(false);
    m_boardView->setStyleSheet("background: #2a2018;");
    layout->addWidget(m_boardView, 1);

    // ── 底部控制栏 ──
    auto *ctlBar = new QWidget(this);
    ctlBar->setStyleSheet("background: #2a2018;");
    auto *ctlLayout = new QHBoxLayout(ctlBar);
    ctlLayout->setContentsMargins(8, 4, 8, 4);
    ctlLayout->setSpacing(8);

    auto btnStyle = QStringLiteral(R"(
        QPushButton { font-size:13px; padding:6px 16px; background:#4a3a2a;
            color:#f0e0c0; border:1px solid #6a5a40; border-radius:6px; }
        QPushButton:hover { background:#5a4a3a; }
    )");

    m_firstBtn = new QPushButton(QStringLiteral("⏮ 开始"), ctlBar);
    m_prevBtn  = new QPushButton(QStringLiteral("◀ 上一步"), ctlBar);
    m_nextBtn  = new QPushButton(QStringLiteral("下一步 ▶"), ctlBar);
    m_lastBtn  = new QPushButton(QStringLiteral("结束 ⏭"), ctlBar);
    for (auto *b : {m_firstBtn, m_prevBtn, m_nextBtn, m_lastBtn})
        b->setStyleSheet(btnStyle);

    ctlLayout->addWidget(m_firstBtn);
    ctlLayout->addWidget(m_prevBtn);
    ctlLayout->addWidget(m_nextBtn);
    ctlLayout->addWidget(m_lastBtn);
    layout->addWidget(ctlBar);

    connect(backBtn, &QPushButton::clicked, this, &ReplayPage::backClicked);
    connect(m_prevBtn, &QPushButton::clicked, this, &ReplayPage::onPrev);
    connect(m_nextBtn, &QPushButton::clicked, this, &ReplayPage::onNext);
    connect(m_firstBtn, &QPushButton::clicked, this, &ReplayPage::onFirst);
    connect(m_lastBtn, &QPushButton::clicked, this, &ReplayPage::onLast);
}

void ReplayPage::loadFile(const QString &filePath) {
    auto parser = NotationFactory::createFor(filePath);
    if (!parser) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无法识别棋谱格式"));
        return;
    }
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无法打开棋谱文件"));
        return;
    }
    ParsedGame game = parser->parse(QString::fromUtf8(f.readAll()));
    f.close();
    if (!game.valid) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("棋谱解析失败"));
        return;
    }
    loadGame(game);
}

void ReplayPage::loadGame(const ParsedGame &game) {
    m_initialFen = game.initialFen;
    m_moves = game.ucciMoves;
    m_resultText = game.result;

    // 确定初始走子方
    QStringList fenParts = m_initialFen.split(' ');
    m_redFirst = (fenParts.size() >= 2 && fenParts[1] != "b");

    showStep(0);
}

void ReplayPage::showStep(int index) {
    if (index < 0) index = 0;
    if (index > m_moves.size()) index = m_moves.size();
    m_currentStep = index;

    ChessBoard &board = m_gameState->board();
    if (!board.fromFen(m_initialFen)) return;

    // 依次执行走子，记录最后一步的起止位置
    int lastFromRow = -1, lastFromCol = -1, lastToRow = -1, lastToCol = -1;
    for (int i = 0; i < index; ++i) {
        const QString &mv = m_moves[i];
        if (mv.length() == 4) {
            int fr, fc, tr, tc;
            if (ChessBoard::fromUcciCoord(mv.mid(0,2), fr, fc) &&
                ChessBoard::fromUcciCoord(mv.mid(2,2), tr, tc)) {
                lastFromRow = fr; lastFromCol = fc;
                lastToRow   = tr; lastToCol   = tc;
            }
            board.applyUcciMove(mv);
        } else {
            board.fromFen(mv);
        }
    }

    // 标亮最后一步走子（原位置亮块 + 目标位置亮框）
    m_boardView->setLastMove(lastFromRow, lastFromCol, lastToRow, lastToCol);

    m_boardView->refreshBoard();
    updateUI();
}

void ReplayPage::updateUI() {
    if (m_currentStep == 0) {
        m_stepLabel->setText(QStringLiteral("初始局面"));
    } else {
        bool isRed = m_redFirst ? (m_currentStep % 2 == 1) : (m_currentStep % 2 == 0);
        QString side = isRed ? QStringLiteral("🔴 红方") : QStringLiteral("⚫ 黑方");
        m_stepLabel->setText(QStringLiteral("第 %1 / %2 步  %3")
            .arg(m_currentStep).arg(m_moves.size()).arg(side));
    }
    if (!m_resultText.isEmpty())
        m_resultLabel->setText(QStringLiteral("结果: %1").arg(m_resultText));
    m_firstBtn->setEnabled(m_currentStep > 0);
    m_prevBtn->setEnabled(m_currentStep > 0);
    m_nextBtn->setEnabled(m_currentStep < m_moves.size());
    m_lastBtn->setEnabled(m_currentStep < m_moves.size());
}

void ReplayPage::onPrev()  { showStep(m_currentStep - 1); }
void ReplayPage::onNext()  { showStep(m_currentStep + 1); }
void ReplayPage::onFirst() { showStep(0); }
void ReplayPage::onLast()  { showStep(m_moves.size()); }

} // namespace ZGXQ
