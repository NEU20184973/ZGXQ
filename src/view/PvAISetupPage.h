#ifndef PVAISETUPPAGE_H
#define PVAISETUPPAGE_H

#include <QWidget>
#include <QComboBox>
#include "model/GameState.h"

namespace ZGXQ {

/// 人机对战中间页：难度选择 + 执色选择 + 开始按钮
class PvAISetupPage : public QWidget {
    Q_OBJECT
public:
    explicit PvAISetupPage(QWidget *parent = nullptr);

    int selectedElo() const;
    PlayerSide selectedSide() const;

signals:
    void startClicked();
    void backClicked();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void setupUi();
    QComboBox *m_difficultyCombo;
    QComboBox *m_sideCombo;
};

} // namespace ZGXQ

#endif // PVAISETUPPAGE_H
