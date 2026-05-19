#include "ReplayDialog.h"
#include "utility/notation/NotationParser.h"
#include "model/GameState.h"
#include "model/ChessBoard.h"
#include "view/BoardView.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFileInfo>
#include <QMessageBox>

namespace ZGXQ {

ReplayDialog::ReplayDialog(const QString &filePath, QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("棋谱复盘 — %1").arg(QFileInfo(filePath).fileName()));
    setMinimumSize(700, 600);
    resize(800, 680);

    m_gameState = new GameState(this);
    m_gameState->newGame();

    auto *layout = new QVBoxLayout(this);

    m_stepLabel = new QLabel(this);
    m_stepLabel->setAlignment(Qt::AlignCenter);
    m_stepLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #d0c090; padding: 4px;");
    layout->addWidget(m_stepLabel);

    m_resultLabel = new QLabel(this);
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setStyleSheet("font-size: 12px; color: #a09070;");
    layout->addWidget(m_resultLabel);

    m_boardView = new BoardView(m_gameState, this);
    m_boardView->setEnabled(false);
    layout->addWidget(m_boardView, 1);

    auto *ctlLayout = new QHBoxLayout();
    ctlLayout->setSpacing(10);

    auto btnStyle = QStringLiteral(
        "QPushButton { font-size: 13px; padding: 6px 16px; background: #4a3a2a; "
        "color: #f0e0c0; border: 1px solid #6a5a40; border-radius: 6px; }"
        "QPushButton:hover { background: #5a4a3a; }");

    m_firstBtn = new QPushButton(QStringLiteral("⏮ 开始"), this);
    m_prevBtn  = new QPushButton(QStringLiteral("◀ 上一步"), this);
    m_nextBtn  = new QPushButton(QStringLiteral("下一步 ▶"), this);
    m_lastBtn  = new QPushButton(QStringLiteral("结束 ⏭"), this);

    for (auto *btn : {m_firstBtn, m_prevBtn, m_nextBtn, m_lastBtn})
        btn->setStyleSheet(btnStyle);

    ctlLayout->addWidget(m_firstBtn);
    ctlLayout->addWidget(m_prevBtn);
    ctlLayout->addWidget(m_nextBtn);
    ctlLayout->addWidget(m_lastBtn);
    layout->addLayout(ctlLayout);

    auto *closeBtn = new QPushButton(QStringLiteral("关闭"), this);
    closeBtn->setStyleSheet(btnStyle);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::close);
    layout->addWidget(closeBtn, 0, Qt::AlignCenter);

    connect(m_prevBtn, &QPushButton::clicked, this, &ReplayDialog::onPrev);
    connect(m_nextBtn, &QPushButton::clicked, this, &ReplayDialog::onNext);
    connect(m_firstBtn, &QPushButton::clicked, this, &ReplayDialog::onFirst);
    connect(m_lastBtn, &QPushButton::clicked, this, &ReplayDialog::onLast);

    // 使用策略模式解析
    auto parser = NotationFactory::createFor(filePath);
    if (!parser) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无法识别棋谱格式"));
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无法打开棋谱文件"));
        return;
    }
    ParsedGame game = parser->parse(QString::fromUtf8(file.readAll()));
    file.close();

    if (!game.valid) {
        QMessageBox::warning(this, QStringLiteral("错误"),
            QStringLiteral("棋谱解析失败 (%1)").arg(parser->name()));
        return;
    }

    loadGame(game);
}

ReplayDialog::~ReplayDialog() {}

void ReplayDialog::loadGame(const ParsedGame &game) {
    m_initialFen = game.initialFen;
    m_moves = game.ucciMoves;
    m_resultText = game.result;

    if (m_initialFen.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("棋谱缺少初始 FEN"));
        return;
    }

    showStep(0);
}

void ReplayDialog::showStep(int index) {
    if (index < 0) index = 0;
    if (index > m_moves.size()) index = m_moves.size();
    m_currentStep = index;

    ChessBoard &board = m_gameState->board();

    if (!board.fromFen(m_initialFen)) {
        QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无法解析初始 FEN"));
        return;
    }

    for (int i = 0; i < index; ++i) {
        const QString &mv = m_moves[i];
        if (mv.length() == 4) {
            board.applyUcciMove(mv);           // UCCI 走子串
        } else {
            board.fromFen(mv);                 // 旧格式：完整 FEN 快照
        }
    }

    m_boardView->refreshBoard();
    updateUI();
}

void ReplayDialog::updateUI() {
    m_stepLabel->setText(QStringLiteral("第 %1 / %2 步")
        .arg(m_currentStep).arg(m_moves.size()));

    if (!m_resultText.isEmpty()) {
        m_resultLabel->setText(QStringLiteral("结果: %1").arg(m_resultText));
    }

    m_firstBtn->setEnabled(m_currentStep > 0);
    m_prevBtn->setEnabled(m_currentStep > 0);
    m_nextBtn->setEnabled(m_currentStep < m_moves.size());
    m_lastBtn->setEnabled(m_currentStep < m_moves.size());
}

void ReplayDialog::onPrev()  { showStep(m_currentStep - 1); }
void ReplayDialog::onNext()  { showStep(m_currentStep + 1); }
void ReplayDialog::onFirst() { showStep(0); }
void ReplayDialog::onLast()  { showStep(m_moves.size()); }

} // namespace ZGXQ
