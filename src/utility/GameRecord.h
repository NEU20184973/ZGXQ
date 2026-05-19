#ifndef GAMERECORD_H
#define GAMERECORD_H

#include <QString>
#include <QStringList>
#include <QVector>
#include "model/ChessBoard.h"

namespace ZGXQ {

/// 一局棋谱的完整数据
struct GameData {
    QString dateTime;        // 对局日期时间
    QString mode;            // "人人对战" / "人机对战"
    QString playerSide;      // "红方" / "黑方" / "随机"
    QString difficulty;      // ELO 难度（人机时）
    QString result;          // "红方胜" / "黑方胜" / "和棋"
    QString initialFen;      // 初始 FEN
    QStringList moves;       // UCCI 走法序列
};

/// 棋谱文件读写工具（纯静态方法，低侵入）
class GameRecord {
public:
    /// 获取棋谱目录路径（日志同级 fen/ 文件夹）
    static QString recordDir();

    /// 保存一局棋谱到 fen/ 目录
    static bool save(const GameData &data);

    /// 列出所有棋谱文件（按修改时间倒序）
    static QStringList listFiles();

    /// 从文件加载一局棋谱
    static GameData load(const QString &filePath);

    /// 删除棋谱文件
    static bool remove(const QString &filePath);

    /// 文件扩展名
    static constexpr const char *EXT = ".chess";

private:
    static GameData parse(const QString &content);
    static QString serialize(const GameData &data);
};

} // namespace ZGXQ

#endif // GAMERECORD_H
