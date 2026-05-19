#ifndef REPLAYDIALOG_H
#define REPLAYDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QStringList>

namespace ZGXQ {

struct ParsedGame;
class BoardView;
class GameState;

/// 棋谱复盘对话框：自动检测格式，逐步回放
class ReplayDialog : public QDialog {
    Q_OBJECT
public:
    explicit ReplayDialog(const QString &filePath, QWidget *parent = nullptr);
    ~ReplayDialog();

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

    QLabel *m_stepLabel;
    QLabel *m_resultLabel;
    QPushButton *m_prevBtn;
    QPushButton *m_nextBtn;
    QPushButton *m_firstBtn;
    QPushButton *m_lastBtn;
};

} // namespace ZGXQ

#endif // REPLAYDIALOG_H
