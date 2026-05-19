#include "SetupDialog.h"
#include "engine/PikafishEngine.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QGroupBox>

namespace ZGXQ {

SetupDialog::SetupDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("人机对战 — 设置"));
    setMinimumWidth(320);
    setupUi();
}

void SetupDialog::setupUi() {
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(16);

    // ── 难度选择 ──
    auto *diffGroup = new QGroupBox(QStringLiteral("AI 难度等级"), this);
    auto *diffLayout = new QVBoxLayout(diffGroup);
    m_difficultyCombo = new QComboBox(this);
    for (const auto &level : DIFFICULTY_LEVELS) {
        m_difficultyCombo->addItem(
            QStringLiteral("%1 (ELO %2)").arg(level.name).arg(level.elo),
            level.elo);
    }
    m_difficultyCombo->setCurrentIndex(3); // 业余1段=400
    diffLayout->addWidget(m_difficultyCombo);
    layout->addWidget(diffGroup);

    // ── 玩家执色 ──
    auto *sideGroup = new QGroupBox(QStringLiteral("玩家执色"), this);
    auto *sideLayout = new QVBoxLayout(sideGroup);
    m_sideCombo = new QComboBox(this);
    m_sideCombo->addItem(QStringLiteral("🔴 执红（先手）"), static_cast<int>(PlayerSide::Red));
    m_sideCombo->addItem(QStringLiteral("⚫ 执黑（后手）"), static_cast<int>(PlayerSide::Black));
    m_sideCombo->addItem(QStringLiteral("🎲 随机"), static_cast<int>(PlayerSide::Random));
    sideLayout->addWidget(m_sideCombo);
    layout->addWidget(sideGroup);

    // ── 按钮 ──
    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("开始对战"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

int SetupDialog::selectedElo() const {
    return m_difficultyCombo->currentData().toInt();
}

PlayerSide SetupDialog::selectedSide() const {
    return static_cast<PlayerSide>(m_sideCombo->currentData().toInt());
}

} // namespace ZGXQ
