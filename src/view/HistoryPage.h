#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>
#include <QScrollArea>
#include <QVector>
#include <QString>

namespace ZGXQ {

struct GameMeta {
    QString filePath;
    QString dateTime;
    QString result;
    QString formatName;
    int moveCount = 0;
};

/// 历史棋谱中间页：卡片列表，滑动浏览
class HistoryPage : public QWidget {
    Q_OBJECT
public:
    explicit HistoryPage(QWidget *parent = nullptr);

signals:
    void backClicked();
    void gameSelected(const QString &filePath);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void setupUi();
    void refreshList();
    QVector<GameMeta> loadGameList();
    QWidget *createGameCard(const GameMeta &meta);

    class QScrollArea *m_scroll;
    class QWidget *m_cardContainer;
};

} // namespace ZGXQ

#endif // HISTORYPAGE_H
