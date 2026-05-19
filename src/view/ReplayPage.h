#ifndef REPLAYPAGE_H
#define REPLAYPAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QStringList>

namespace ZGXQ {

struct ParsedGame;
class BoardView;
class GameState;

/// 棋谱复盘页：原窗口展示，逐步回放
class ReplayPage : public QWidget {
    Q_OBJECT
public:
    explicit ReplayPage(QWidget *parent = nullptr);

    void loadFile(const QString &filePath);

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

    GameState *m_gameState;
    BoardView *m_boardView;
    QString m_initialFen;
    QStringList m_moves;
    QString m_resultText;
    int m_currentStep = 0;

    bool m_redFirst = true;
    QLabel *m_stepLabel;
    QLabel *m_resultLabel;
    QPushButton *m_prevBtn;
    QPushButton *m_nextBtn;
    QPushButton *m_firstBtn;
    QPushButton *m_lastBtn;
};

} // namespace ZGXQ

#endif // REPLAYPAGE_H
