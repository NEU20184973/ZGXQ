#ifndef SETUPDIALOG_H
#define SETUPDIALOG_H

#include <QDialog>
#include <QComboBox>
#include "model/GameState.h"

namespace ZGXQ {

/// 人机对战设置对话框：选择难度 + 玩家执色
class SetupDialog : public QDialog {
    Q_OBJECT
public:
    explicit SetupDialog(QWidget *parent = nullptr);

    int selectedElo() const;
    PlayerSide selectedSide() const;

private:
    void setupUi();
    QComboBox *m_difficultyCombo;
    QComboBox *m_sideCombo;
};

} // namespace ZGXQ

#endif // SETUPDIALOG_H
