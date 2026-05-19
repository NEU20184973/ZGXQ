#ifndef LOGGER_H
#define LOGGER_H

#include <QString>
#include <QMutex>
#include <QFile>
#include <QTextStream>

namespace ZGXQ {

/// 条件日志系统：仅当程序以 --debug 参数启动时写入文件
/// 线程安全，静态方法，单例管理文件句柄
class Logger {
public:
    /// 初始化日志系统（main 中调用，仅一次）
    static void init(bool enabled);

    /// 关闭日志（程序退出时调用）
    static void shutdown();

    /// 是否启用
    static bool isEnabled();

    // ── 日志级别 ──
    static void debug(const QString &msg);
    static void info(const QString &msg);
    static void warn(const QString &msg);
    static void error(const QString &msg);

    /// 格式化日志条目
    static QString formatLine(const QString &level, const QString &msg);

private:
    static void writeLine(const QString &level, const QString &msg);

    static bool s_enabled;
    static QFile s_file;
    static QTextStream s_stream;
    static QMutex s_mutex;

    Logger() = delete;
};

} // namespace ZGXQ

#endif // LOGGER_H
