#include "PvAISetupPage.h"
#include "engine/PikafishEngine.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPainter>
#include <QLinearGradient>

namespace ZGXQ {

static const char *PG_BTN = R"(
    QPushButton {
        font-size: 20px; font-weight: bold; color: #ffffff;
        background: qlineargradient(x1:0,y1:0,x2:1,y2:1,
            stop:0 #5a3e2b, stop:1 #8b6914);
        border: 2px solid #a08050; border-radius: 14px;
        padding: 12px 50px; min-width: 200px;
    }
    QPushButton:hover {
        background: qlineargradient(x1:0,y1:0,x2:1,y2:1,
            stop:0 #7a5e3b, stop:1 #ab8934);
    }
)";

PvAISetupPage::PvAISetupPage(QWidget *parent) : QWidget(parent) {
    setupUi();
}

void PvAISetupPage::setupUi() {
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // ── 顶部返回栏 ──
    auto *topBar = new QWidget(this);
    topBar->setStyleSheet("background: transparent;");
    auto *tbLayout = new QHBoxLayout(topBar);
    tbLayout->setContentsMargins(8, 4, 8, 4);
    auto *backBtn = new QPushButton(QStringLiteral("← 返回"), topBar);
    backBtn->setStyleSheet(R"(
        QPushButton { font-size:13px; font-weight:bold; color:#f0e0c0; background:#4a3a2a;
            border:1px solid #6a5a40; border-radius:8px; padding:6px 14px; }
        QPushButton:hover { background:#5a4a3a; }
    )");
    tbLayout->addWidget(backBtn);
    tbLayout->addStretch();
    outer->addWidget(topBar);

    // ── 内容区 ──
    auto *layout = new QVBoxLayout();
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(20);
    layout->setContentsMargins(40, 20, 40, 20);

    auto *title = new QLabel(QStringLiteral("人 机 对 战"), this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size:36px; font-weight:bold; color:#e0d080; background:transparent; letter-spacing:8px;");
    layout->addWidget(title);
    layout->addSpacing(10);

    // 难度选择
    m_difficultyCombo = new QComboBox(this);
    m_difficultyCombo->setStyleSheet(R"(
        QComboBox { font-size:16px; padding:8px 12px; color:#e0d090;
            background:#3a2a1a; border:2px solid #6a5a40; border-radius:8px; }
        QComboBox:hover { border-color:#a08050; }
        QComboBox::drop-down { border:none; width:24px; }
        QComboBox::down-arrow { image:none; border-left:6px solid transparent; border-right:6px solid transparent; border-top:8px solid #a08050; margin-right:8px; }
        QComboBox QAbstractItemView { background:#3a2a1a; color:#e0d090; selection-background-color:#6a5a40; border:1px solid #5a4a3a; }
    )");
    for (const auto &level : DIFFICULTY_LEVELS)
        m_difficultyCombo->addItem(QStringLiteral("%1 (ELO %2)").arg(level.name).arg(level.elo), level.elo);
    m_difficultyCombo->setCurrentIndex(4);
    layout->addWidget(m_difficultyCombo);

    // 执色选择
    m_sideCombo = new QComboBox(this);
    m_sideCombo->setStyleSheet(R"(
        QComboBox { font-size:16px; padding:8px 12px; color:#e0d090;
            background:#3a2a1a; border:2px solid #6a5a40; border-radius:8px; }
        QComboBox:hover { border-color:#a08050; }
        QComboBox::drop-down { border:none; width:24px; }
        QComboBox::down-arrow { image:none; border-left:6px solid transparent; border-right:6px solid transparent; border-top:8px solid #a08050; margin-right:8px; }
        QComboBox QAbstractItemView { background:#3a2a1a; color:#e0d090; selection-background-color:#6a5a40; border:1px solid #5a4a3a; }
    )");
    m_sideCombo->addItem(QStringLiteral("🔴 执红（先手）"), static_cast<int>(PlayerSide::Red));
    m_sideCombo->addItem(QStringLiteral("⚫ 执黑（后手）"), static_cast<int>(PlayerSide::Black));
    m_sideCombo->addItem(QStringLiteral("🎲 随机"), static_cast<int>(PlayerSide::Random));
    layout->addWidget(m_sideCombo);

    // 开始按钮
    auto *startBtn = new QPushButton(QStringLiteral("开始对战"), this);
    startBtn->setCursor(Qt::PointingHandCursor);
    startBtn->setStyleSheet(PG_BTN);
    layout->addWidget(startBtn, 0, Qt::AlignCenter);

    outer->addLayout(layout, 1);

    connect(backBtn, &QPushButton::clicked, this, &PvAISetupPage::backClicked);
    connect(startBtn, &QPushButton::clicked, this, &PvAISetupPage::startClicked);

    setMinimumSize(400, 500);
}

int PvAISetupPage::selectedElo() const {
    return m_difficultyCombo->currentData().toInt();
}
PlayerSide PvAISetupPage::selectedSide() const {
    return static_cast<PlayerSide>(m_sideCombo->currentData().toInt());
}

void PvAISetupPage::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    QLinearGradient bg(0, 0, 0, height());
    bg.setColorAt(0.0, QColor(30, 25, 40));
    bg.setColorAt(0.4, QColor(45, 35, 55));
    bg.setColorAt(1.0, QColor(25, 20, 35));
    painter.fillRect(rect(), bg);
}

} // namespace ZGXQ
