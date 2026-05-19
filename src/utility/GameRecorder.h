#ifndef GAMERECORDER_H
#define GAMERECORDER_H

#include <QObject>
#include <QString>
#include <QStringList>

namespace ZGXQ {

class GameState;

/// 棋谱记录器：记录初始 FEN + 每步 UCCI 走子，存入 fen/ 目录
class GameRecorder : public QObject {
    Q_OBJECT
public:
    explicit GameRecorder(GameState *state, QObject *parent = nullptr);

    void newGame();
    void saveToFile();
    static QString recordDir();
    static QStringList savedGames();  // 返回已保存棋谱文件列表

signals:
    void moveRecorded(const QString &ucci);

private:
    void recordMove();
    void onGameOver();

    GameState *m_state;
    QString m_initialFen;
    QStringList m_moves;
    bool m_recording = false;
};

} // namespace ZGXQ

#endif // GAMERECORDER_H
