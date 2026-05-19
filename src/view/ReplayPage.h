#ifndef REPLAYPAGE_H
#define REPLAYPAGE_H

#include <QWidget>
#include <QStackedLayout>
#include <QLabel>
#include <QPushButton>
#include <QStringList>

namespace ZGXQ {

struct ParsedGame;
class BoardView;
class GameState;

class ReplayPage : public QWidget {
    Q_OBJECT
public:
    explicit ReplayPage(QWidget *parent = nullptr);
    void loadFile(const QString &filePath);

protected:
    void resizeEvent(QResizeEvent *event) override;

signals:
    void backClicked();

private slots:
    void onPrev();
    void onNext();
    void onFirst();
    void onLast();

private:
    void loadGame(const ParsedGame &game);
    void showStep(int index);
    void updateUI();
    void applyLayout();
    void selectActive(bool landscape);

    GameState *m_gameState;

    // 竖屏控件
    BoardView *m_boardView_p; QLabel *m_stepLabel_p, *m_resultLabel_p;
    QPushButton *m_backBtn_p, *m_firstBtn_p, *m_prevBtn_p, *m_nextBtn_p, *m_lastBtn_p;

    // 横屏控件
    BoardView *m_boardView_l; QLabel *m_stepLabel_l, *m_resultLabel_l;
    QPushButton *m_backBtn_l, *m_firstBtn_l, *m_prevBtn_l, *m_nextBtn_l, *m_lastBtn_l;

    // 当前活跃
    BoardView *m_boardView; QLabel *m_stepLabel, *m_resultLabel;
    QPushButton *m_backBtn, *m_firstBtn, *m_prevBtn, *m_nextBtn, *m_lastBtn;

    QStackedLayout *m_layout;
    bool m_lastLandscape = false;

    QString m_initialFen; QStringList m_moves;
    QString m_resultText; int m_currentStep = 0;
    bool m_redFirst = true;
};

} // namespace ZGXQ
#endif
