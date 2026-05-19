#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include <QWidget>
#include <QPushButton>

namespace ZGXQ {

/// 应用入口页：深色背景 + 两个对战模式按钮
class HomePage : public QWidget {
    Q_OBJECT
public:
    explicit HomePage(QWidget *parent = nullptr);

signals:
    void pvpClicked();
    void pvaiSetupClicked();
    void historyClicked();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void setupUi();
    QPushButton *m_pvpBtn;
    QPushButton *m_pvaiBtn;
    QPushButton *m_historyBtn;
};

} // namespace ZGXQ

#endif // HOMEPAGE_H
