#include "HomePage.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPainter>
#include <QResizeEvent>
#include <QLinearGradient>

namespace ZGXQ {

static const char *BTN_STYLE = R"(
    QPushButton {
        font-size: 22px;
        font-weight: bold;
        color: #ffffff;
        background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
            stop:0 #5a3e2b, stop:1 #8b6914);
        border: 2px solid #a08050;
        border-radius: 16px;
        padding: 18px 60px;
        min-width: 220px;
    }
    QPushButton:hover {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
            stop:0 #7a5e3b, stop:1 #ab8934);
        border: 2px solid #c0a060;
        transform: scale(1.03);
    }
    QPushButton:pressed {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
            stop:0 #4a2e1b, stop:1 #7a5904);
    }
)";

HomePage::HomePage(QWidget *parent) : QWidget(parent) {
    setupUi();
}

void HomePage::setupUi() {
    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(28);

    // ── 标题 ──
    auto *title = new QLabel(QStringLiteral("中 国 象 棋"), this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(R"(
        QLabel {
            font-size: 42px;
            font-weight: bold;
            color: #e0d080;
            background: transparent;
            letter-spacing: 10px;
            margin-bottom: 20px;
        }
    )");
    layout->addWidget(title);

    layout->addSpacing(20);

    // ── 人机对战按钮 ──
    m_pvaiBtn = new QPushButton(QStringLiteral("🤖  人 机 对 战"), this);
    m_pvaiBtn->setCursor(Qt::PointingHandCursor);
    m_pvaiBtn->setStyleSheet(BTN_STYLE);
    m_pvaiBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    layout->addWidget(m_pvaiBtn, 0, Qt::AlignCenter);

    // ── 人人对战按钮 ──
    m_pvpBtn = new QPushButton(QStringLiteral("👥  人 人 对 战"), this);
    m_pvpBtn->setCursor(Qt::PointingHandCursor);
    m_pvpBtn->setStyleSheet(BTN_STYLE);
    m_pvpBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    layout->addWidget(m_pvpBtn, 0, Qt::AlignCenter);

    layout->addSpacing(20);

    // ── 历史棋谱按钮 ──
    m_historyBtn = new QPushButton(QStringLiteral("📜  历 史 棋 谱"), this);
    m_historyBtn->setCursor(Qt::PointingHandCursor);
    m_historyBtn->setStyleSheet(BTN_STYLE);
    m_historyBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    layout->addWidget(m_historyBtn, 0, Qt::AlignCenter);

    // ── 信号 ──
    connect(m_pvpBtn, &QPushButton::clicked, this, &HomePage::pvpClicked);
    connect(m_pvaiBtn, &QPushButton::clicked, this, &HomePage::pvaiSetupClicked);
    connect(m_historyBtn, &QPushButton::clicked, this, &HomePage::historyClicked);

    // 自动调整按钮大小以适应文字
    setMinimumSize(400, 500);
}

void HomePage::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    // 深色柔和渐变背景
    QLinearGradient bg(0, 0, 0, height());
    bg.setColorAt(0.0, QColor(30, 25, 40));
    bg.setColorAt(0.4, QColor(45, 35, 55));
    bg.setColorAt(1.0, QColor(25, 20, 35));
    painter.fillRect(rect(), bg);
}

void HomePage::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    // 触发重绘以更新渐变
    update();
}

} // namespace ZGXQ
