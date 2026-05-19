#include "HistoryPage.h"
#include "utility/GameRecorder.h"
#include "utility/notation/NotationParser.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QPainter>
#include <QLinearGradient>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

namespace ZGXQ {

static QVector<GameMeta> parseMeta(const QStringList &filePaths) {
    QVector<GameMeta> result;
    for (const auto &path : filePaths) {
        GameMeta m;
        m.filePath = path;

        // 检测格式并解析获取准确步数
        auto parser = NotationFactory::createFor(path);
        m.formatName = parser ? parser->name() : QStringLiteral("未知");

        if (parser) {
            QFile f(path);
            if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                ParsedGame game = parser->parse(QString::fromUtf8(f.readAll()));
                m.moveCount = game.ucciMoves.size();
                m.result = game.result;
                m.dateTime = game.dateTime;
            }
        }
        result.append(m);
    }
    return result;
}

HistoryPage::HistoryPage(QWidget *parent) : QWidget(parent) {
    setupUi();
}

void HistoryPage::setupUi() {
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // ── 顶部返回栏 ──
    auto *topBar = new QWidget(this);
    topBar->setStyleSheet("background: transparent;");
    topBar->setMinimumHeight(32);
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
    layout->setContentsMargins(30, 12, 30, 20);
    layout->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("历 史 棋 谱"), this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size:34px; font-weight:bold; color:#e0d080; background:transparent; letter-spacing:8px;");
    layout->addWidget(title);

    // 滚动区域
    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setStyleSheet(R"(
        QScrollArea { background:transparent; border:none; }
        QScrollBar:vertical { background:#2a1f18; width:8px; border-radius:4px; }
        QScrollBar::handle:vertical { background:#6a5a40; border-radius:4px; min-height:30px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    )");

    m_cardContainer = new QWidget(this);
    m_cardContainer->setStyleSheet("background:transparent;");
    auto *cardLayout = new QVBoxLayout(m_cardContainer);
    cardLayout->setContentsMargins(0, 0, 0, 0);
    cardLayout->setSpacing(10);

    m_scroll->setWidget(m_cardContainer);
    layout->addWidget(m_scroll, 1);

    outer->addLayout(layout, 1);
    connect(backBtn, &QPushButton::clicked, this, &HistoryPage::backClicked);

    setMinimumSize(400, 500);
    refreshList();
}

void HistoryPage::refreshList() {
    // 清空旧卡片
    auto *cardLayout = qobject_cast<QVBoxLayout *>(m_cardContainer->layout());
    QLayoutItem *child;
    while ((child = cardLayout->takeAt(0)) != nullptr) {
        if (child->widget()) child->widget()->deleteLater();
    }

    QStringList files = GameRecorder::savedGames();
    auto metas = parseMeta(files);

    if (metas.isEmpty()) {
        auto *emptyLabel = new QLabel(QStringLiteral("暂无棋谱记录\n\n完成一局对战后自动保存"), m_cardContainer);
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet("color:#806040; font-size:16px; padding:40px;");
        cardLayout->addWidget(emptyLabel);
    } else {
        for (const auto &meta : metas) {
            cardLayout->addWidget(createGameCard(meta));
        }
    }
    cardLayout->addStretch();
}

QWidget *HistoryPage::createGameCard(const GameMeta &meta) {
    auto *btn = new QPushButton(m_cardContainer);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(70);
    btn->setStyleSheet(R"(
        QPushButton { background:rgba(50,40,30,0.8); border:1px solid #5a4a3a; border-radius:10px; text-align:left; }
        QPushButton:hover { background:rgba(70,55,40,0.8); border-color:#a08050; }
    )");

    auto *layout = new QHBoxLayout(btn);
    layout->setContentsMargins(16, 10, 16, 10);
    layout->setSpacing(16);

    auto *infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(4);

    auto *dateLabel = new QLabel(meta.dateTime.isEmpty() ? QFileInfo(meta.filePath).fileName() : meta.dateTime);
    dateLabel->setStyleSheet("color:#e0d090; font-size:15px; font-weight:bold; background:transparent; border:none;");

    auto *resultLabel = new QLabel(meta.result.isEmpty() ? QStringLiteral("进行中") : meta.result);
    resultLabel->setStyleSheet(QString("color:%1; font-size:13px; background:transparent; border:none;")
        .arg(meta.result.contains("红方胜") ? "#f08080" : meta.result.contains("黑方胜") ? "#8080f0" : "#a0a080"));

    auto *countLabel = new QLabel(QStringLiteral("共 %1 步").arg(meta.moveCount));
    countLabel->setStyleSheet("color:#806040; font-size:12px; background:transparent; border:none;");

    auto *formatLabel = new QLabel(meta.formatName);
    formatLabel->setStyleSheet("color:#5a4a30; font-size:10px; background:transparent; border:none;");

    infoLayout->addWidget(dateLabel);
    infoLayout->addWidget(resultLabel);
    infoLayout->addWidget(countLabel);
    infoLayout->addWidget(formatLabel);
    layout->addLayout(infoLayout, 1);

    auto *arrow = new QLabel(QStringLiteral("▸"));
    arrow->setStyleSheet("color:#a08050; font-size:24px; background:transparent;");
    layout->addWidget(arrow, 0, Qt::AlignCenter);

    QString path = meta.filePath;
    connect(btn, &QPushButton::clicked, this, [this, path]() { emit gameSelected(path); });

    return btn;
}

void HistoryPage::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    QLinearGradient bg(0, 0, 0, height());
    bg.setColorAt(0.0, QColor(30, 25, 40));
    bg.setColorAt(0.4, QColor(45, 35, 55));
    bg.setColorAt(1.0, QColor(25, 20, 35));
    painter.fillRect(rect(), bg);
}

} // namespace ZGXQ
