#include "ReplayPage.h"
#include "utility/notation/NotationParser.h"
#include "model/GameState.h"
#include "model/ChessBoard.h"
#include "view/BoardView.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>

namespace ZGXQ {

static QPushButton *mkBtn(const QString &text, QWidget *p) {
    auto *b = new QPushButton(text, p);
    b->setStyleSheet(R"(
        QPushButton { font-size:13px; padding:6px 16px; background:#4a3a2a;
            color:#f0e0c0; border:1px solid #6a5a40; border-radius:6px; }
        QPushButton:hover { background:#5a4a3a; }
    )");
    return b;
}

static QLabel *mkLabel(const QString &style, QWidget *p) {
    auto *l = new QLabel(p); l->setStyleSheet(style); return l;
}

ReplayPage::ReplayPage(QWidget *parent) : QWidget(parent) {
    m_gameState = new GameState(this);
    m_gameState->newGame();
    setStyleSheet("background: #2a2018;");

    auto backStyle = R"(
        QPushButton { font-size:13px; font-weight:bold; color:#f0e0c0; background:#4a3a2a;
            border:1px solid #6a5a40; border-radius:8px; padding:6px 14px; }
        QPushButton:hover { background:#5a4a3a; }
    )";
    auto stepStyle = "color:#e0d080; font-size:14px; font-weight:bold; background:transparent;";
    auto resStyle  = "color:#a09070; font-size:12px; background:transparent;";

    m_layout = new QStackedLayout(this);
    m_layout->setContentsMargins(0,0,0,0);

    // ═══ 竖屏 ═══
    {
        auto *root = new QWidget(); root->setStyleSheet("background:#2a2018;");
        m_layout->addWidget(root);
        auto *pl = new QVBoxLayout(root); pl->setContentsMargins(0,0,0,0); pl->setSpacing(0);

        auto *top = new QWidget(); top->setStyleSheet("background:#2a2018;");
        auto *tl = new QHBoxLayout(top); tl->setContentsMargins(8,4,8,4);
        m_backBtn_p = new QPushButton(QStringLiteral("← 返回")); m_backBtn_p->setStyleSheet(backStyle);
        m_stepLabel_p = mkLabel(stepStyle, top); m_resultLabel_p = mkLabel(resStyle, top);
        tl->addWidget(m_backBtn_p); tl->addWidget(m_stepLabel_p,1); tl->addWidget(m_resultLabel_p);
        pl->addWidget(top);

        m_boardView_p = new BoardView(m_gameState); m_boardView_p->setEnabled(false);
        m_boardView_p->setStyleSheet("background:#2a2018;"); pl->addWidget(m_boardView_p,1);

        auto *ctl = new QWidget(); ctl->setStyleSheet("background:#2a2018;");
        auto *cl = new QHBoxLayout(ctl); cl->setContentsMargins(8,4,8,4);
        m_firstBtn_p = mkBtn(QStringLiteral("⏮ 开始"),ctl); m_prevBtn_p = mkBtn(QStringLiteral("◀ 上一步"),ctl);
        m_nextBtn_p = mkBtn(QStringLiteral("下一步 ▶"),ctl); m_lastBtn_p = mkBtn(QStringLiteral("结束 ⏭"),ctl);
        cl->addWidget(m_firstBtn_p); cl->addWidget(m_prevBtn_p); cl->addWidget(m_nextBtn_p); cl->addWidget(m_lastBtn_p);
        pl->addWidget(ctl);

        connect(m_backBtn_p, &QPushButton::clicked, this, &ReplayPage::backClicked);
        connect(m_prevBtn_p, &QPushButton::clicked, this, &ReplayPage::onPrev);
        connect(m_nextBtn_p, &QPushButton::clicked, this, &ReplayPage::onNext);
        connect(m_firstBtn_p, &QPushButton::clicked, this, &ReplayPage::onFirst);
        connect(m_lastBtn_p, &QPushButton::clicked, this, &ReplayPage::onLast);
    }

    // ═══ 横屏 ═══
    {
        auto *root = new QWidget(); root->setStyleSheet("background:#2a2018;");
        m_layout->addWidget(root);
        auto *ll = new QVBoxLayout(root); ll->setContentsMargins(0,0,0,0); ll->setSpacing(0);

        auto *top = new QWidget(); top->setStyleSheet("background:#2a2018;");
        auto *tl = new QHBoxLayout(top); tl->setContentsMargins(8,2,8,2);
        m_backBtn_l = new QPushButton(QStringLiteral("← 返回")); m_backBtn_l->setStyleSheet(backStyle);
        tl->addWidget(m_backBtn_l); tl->addStretch();
        ll->addWidget(top);

        auto *body = new QHBoxLayout();
        m_boardView_l = new BoardView(m_gameState); m_boardView_l->setEnabled(false);
        m_boardView_l->setStyleSheet("background:#2a2018;"); body->addWidget(m_boardView_l,65);

        auto *side = new QWidget(); side->setStyleSheet("background:#2a2018;"); side->setMaximumWidth(250);
        auto *sp = new QVBoxLayout(side); sp->setContentsMargins(12,16,12,16); sp->setSpacing(8);
        m_stepLabel_l = mkLabel(stepStyle,side); m_resultLabel_l = mkLabel(resStyle,side);
        sp->addWidget(m_stepLabel_l); sp->addWidget(m_resultLabel_l); sp->addSpacing(12);
        m_firstBtn_l = mkBtn(QStringLiteral("⏮ 开始"),side); m_prevBtn_l = mkBtn(QStringLiteral("◀ 上一步"),side);
        m_nextBtn_l = mkBtn(QStringLiteral("下一步 ▶"),side); m_lastBtn_l = mkBtn(QStringLiteral("结束 ⏭"),side);
        sp->addWidget(m_firstBtn_l); sp->addWidget(m_prevBtn_l); sp->addWidget(m_nextBtn_l); sp->addWidget(m_lastBtn_l);
        sp->addStretch(); body->addWidget(side,35); ll->addLayout(body,1);

        connect(m_backBtn_l, &QPushButton::clicked, this, &ReplayPage::backClicked);
        connect(m_prevBtn_l, &QPushButton::clicked, this, &ReplayPage::onPrev);
        connect(m_nextBtn_l, &QPushButton::clicked, this, &ReplayPage::onNext);
        connect(m_firstBtn_l, &QPushButton::clicked, this, &ReplayPage::onFirst);
        connect(m_lastBtn_l, &QPushButton::clicked, this, &ReplayPage::onLast);
    }

    selectActive(false);
    applyLayout();
}

void ReplayPage::selectActive(bool landscape) {
    if (landscape) {
        m_boardView=m_boardView_l; m_stepLabel=m_stepLabel_l; m_resultLabel=m_resultLabel_l;
        m_backBtn=m_backBtn_l; m_firstBtn=m_firstBtn_l; m_prevBtn=m_prevBtn_l;
        m_nextBtn=m_nextBtn_l; m_lastBtn=m_lastBtn_l;
    } else {
        m_boardView=m_boardView_p; m_stepLabel=m_stepLabel_p; m_resultLabel=m_resultLabel_p;
        m_backBtn=m_backBtn_p; m_firstBtn=m_firstBtn_p; m_prevBtn=m_prevBtn_p;
        m_nextBtn=m_nextBtn_p; m_lastBtn=m_lastBtn_p;
    }
}

void ReplayPage::applyLayout() {
    bool landscape = (width()>0 && height()>0 && width()/(double)height() > 1.2);
    if (landscape == m_lastLandscape) return;
    m_lastLandscape = landscape;
    selectActive(landscape);
    m_layout->setCurrentIndex(landscape ? 1 : 0);
    showStep(m_currentStep);
}

void ReplayPage::resizeEvent(QResizeEvent *event) { QWidget::resizeEvent(event); applyLayout(); }

void ReplayPage::loadFile(const QString &filePath) {
    auto parser = NotationFactory::createFor(filePath);
    if (!parser) { QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无法识别棋谱格式")); return; }
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly|QIODevice::Text)) { QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("无法打开棋谱文件")); return; }
    ParsedGame game = parser->parse(QString::fromUtf8(f.readAll()));
    if (!game.valid) { QMessageBox::warning(this, QStringLiteral("错误"), QStringLiteral("棋谱解析失败")); return; }
    loadGame(game);
}

void ReplayPage::loadGame(const ParsedGame &game) {
    m_initialFen=game.initialFen; m_moves=game.ucciMoves; m_resultText=game.result;
    QStringList fp=m_initialFen.split(' '); m_redFirst=(fp.size()>=2 && fp[1]!="b");
    showStep(0);
}

void ReplayPage::showStep(int index) {
    if (index<0)index=0; if (index>m_moves.size())index=m_moves.size();
    m_currentStep=index;
    ChessBoard &board=m_gameState->board();
    if(!board.fromFen(m_initialFen))return;
    int lfr=-1,lfc=-1,ltr=-1,ltc=-1;
    for(int i=0;i<index;++i){const QString &mv=m_moves[i];
        if(mv.length()==4){int fr,fc,tr,tc;
            if(ChessBoard::fromUcciCoord(mv.mid(0,2),fr,fc)&&ChessBoard::fromUcciCoord(mv.mid(2,2),tr,tc)){lfr=fr;lfc=fc;ltr=tr;ltc=tc;}
            board.applyUcciMove(mv);}else board.fromFen(mv);}
    m_boardView->setLastMove(lfr,lfc,ltr,ltc);
    m_boardView->refreshBoard(); updateUI();
}

void ReplayPage::updateUI() {
    if(m_currentStep==0){m_stepLabel->setText(QStringLiteral("初始局面"));}
    else{bool isRed=m_redFirst?(m_currentStep%2==1):(m_currentStep%2==0);
        m_stepLabel->setText(QStringLiteral("第 %1 / %2 步  %3").arg(m_currentStep).arg(m_moves.size()).arg(isRed?QStringLiteral("🔴 红方"):QStringLiteral("⚫ 黑方")));}
    if(!m_resultText.isEmpty())m_resultLabel->setText(QStringLiteral("结果: %1").arg(m_resultText));
    m_firstBtn->setEnabled(m_currentStep>0); m_prevBtn->setEnabled(m_currentStep>0);
    m_nextBtn->setEnabled(m_currentStep<m_moves.size()); m_lastBtn->setEnabled(m_currentStep<m_moves.size());
}

void ReplayPage::onPrev(){showStep(m_currentStep-1);} void ReplayPage::onNext(){showStep(m_currentStep+1);}
void ReplayPage::onFirst(){showStep(0);} void ReplayPage::onLast(){showStep(m_moves.size());}

} // namespace ZGXQ
