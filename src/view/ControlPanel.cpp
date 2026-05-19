#include "ControlPanel.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QGroupBox>
#include <QFrame>

namespace ZGXQ {

ControlPanel::ControlPanel(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(8);
    layout->setContentsMargins(8, 8, 8, 8);

    // ── 标题 ──
    auto *title = new QLabel(QStringLiteral("♟ 中国象棋"), this);
    QFont titleFont;
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    // ── 状态 ──
    m_statusLabel = new QLabel(QStringLiteral("红方走棋"), this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet(
        "font-size: 13px; color: #333; padding: 4px;"
        "background: #f0e6d2; border-radius: 4px;");
    layout->addWidget(m_statusLabel);

    // ── 模式选择 ──
    auto *modeGroup = new QGroupBox(QStringLiteral("游戏模式"), this);
    auto *modeLayout = new QVBoxLayout(modeGroup);
    m_modeCombo = new QComboBox(this);
    m_modeCombo->addItem(QStringLiteral("🆚 人人对战"), static_cast<int>(GameMode::PvP));
    m_modeCombo->addItem(QStringLiteral("🤖 人机对战"), static_cast<int>(GameMode::PvAI));
    modeLayout->addWidget(m_modeCombo);
    layout->addWidget(modeGroup);

    // ── 难度选择 ──
    auto *diffGroup = new QGroupBox(QStringLiteral("AI 难度"), this);
    auto *diffLayout = new QVBoxLayout(diffGroup);
    m_difficultyCombo = new QComboBox(this);
    for (const auto &level : DIFFICULTY_LEVELS) {
        m_difficultyCombo->addItem(level.name, level.elo);
    }
    m_difficultyCombo->setCurrentIndex(4); // 业余1段=400
    diffLayout->addWidget(m_difficultyCombo);
    layout->addWidget(diffGroup);

    // ── AI 行棋方式 ──
    auto *timeGroup = new QGroupBox(QStringLiteral("AI 行棋方式"), this);
    auto *timeLayout = new QVBoxLayout(timeGroup);
    m_aiTimeCombo = new QComboBox(this);
    m_aiTimeCombo->addItem(QStringLiteral("⚡ 立刻执行"), 0);
    m_aiTimeCombo->addItem(QStringLiteral("🧑 模拟人类棋手"), 1);
    timeLayout->addWidget(m_aiTimeCombo);
    layout->addWidget(timeGroup);

    layout->addSpacing(5);

    // ── 按钮区 ──
    m_newGameBtn = new QPushButton(QStringLiteral("♟ 新游戏"), this);
    m_newGameBtn->setMinimumHeight(38);
    m_newGameBtn->setStyleSheet(
        "QPushButton { font-size: 14px; background: #4a7c59; color: white; "
        "border-radius: 6px; padding: 6px; }"
        "QPushButton:hover { background: #5a8c69; }");
    layout->addWidget(m_newGameBtn);

    m_undoBtn = new QPushButton(QStringLiteral("↩ 悔棋"), this);
    m_undoBtn->setMinimumHeight(34);
    m_undoBtn->setEnabled(false);
    m_undoBtn->setStyleSheet(
        "QPushButton { font-size: 13px; background: #c9a94e; color: white; "
        "border-radius: 6px; padding: 5px; }"
        "QPushButton:hover { background: #d9b95e; }"
        "QPushButton:disabled { background: #ccc; color: #888; }");
    layout->addWidget(m_undoBtn);

    m_resignBtn = new QPushButton(QStringLiteral("🏳 认输"), this);
    m_resignBtn->setMinimumHeight(34);
    m_resignBtn->setStyleSheet(
        "QPushButton { font-size: 13px; background: #c44; color: white; "
        "border-radius: 6px; padding: 5px; }"
        "QPushButton:hover { background: #d55; }");
    layout->addWidget(m_resignBtn);

    layout->addStretch();

    // ── 版本 ──
    auto *ver = new QLabel(QStringLiteral("v1.0 — Powered by 皮卡鱼"), this);
    ver->setAlignment(Qt::AlignCenter);
    ver->setStyleSheet("font-size: 10px; color: #999;");
    layout->addWidget(ver);

    // ── 信号连接 ──
    connect(m_newGameBtn, &QPushButton::clicked, this, &ControlPanel::newGameClicked);
    connect(m_resignBtn, &QPushButton::clicked, this, &ControlPanel::resignClicked);
    connect(m_undoBtn, &QPushButton::clicked, this, &ControlPanel::undoClicked);

    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        emit modeChanged(static_cast<GameMode>(m_modeCombo->currentData().toInt()));
    });

    connect(m_difficultyCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        emit difficultyChanged(m_difficultyCombo->currentData().toInt());
    });

    connect(m_aiTimeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        emit aiTimeModeChanged(m_aiTimeCombo->currentData().toInt());
    });

    setFixedWidth(190);
}

void ControlPanel::setAiAvailable(bool available) {
    m_aiAvailable = available;
    m_difficultyCombo->setEnabled(available);
    m_aiTimeCombo->setEnabled(available);
    if (!available) {
        int idx = m_modeCombo->findData(static_cast<int>(GameMode::PvAI));
        if (idx >= 0 && m_modeCombo->currentIndex() == idx) {
            m_modeCombo->setCurrentIndex(0); // 切回人人对战
        }
    }
}

void ControlPanel::setStatusText(const QString &text) {
    m_statusLabel->setText(text);
}

void ControlPanel::setUndoEnabled(bool enabled) {
    m_undoBtn->setEnabled(enabled);
}

} // namespace ZGXQ
