#ifndef CONTROLPANEL_H
#define CONTROLPANEL_H

#include <QWidget>
#include "model/GameState.h"
#include "engine/PikafishEngine.h"

class QPushButton;
class QComboBox;
class QLabel;

namespace ZGXQ {

class ControlPanel : public QWidget {
    Q_OBJECT
public:
    explicit ControlPanel(QWidget *parent = nullptr);

    void setAiAvailable(bool available);
    void setStatusText(const QString &text);
    void setUndoEnabled(bool enabled);

signals:
    void newGameClicked();
    void resignClicked();
    void undoClicked();
    void modeChanged(GameMode mode);
    void difficultyChanged(int elo);
    void aiTimeModeChanged(int mode); // 0: Instant, 1: SimulateHuman

private:
    QLabel *m_statusLabel;
    QComboBox *m_modeCombo;
    QComboBox *m_difficultyCombo;
    QComboBox *m_aiTimeCombo;
    QPushButton *m_newGameBtn;
    QPushButton *m_undoBtn;
    QPushButton *m_resignBtn;
    bool m_aiAvailable = true;
};

} // namespace ZGXQ

#endif // CONTROLPANEL_H
