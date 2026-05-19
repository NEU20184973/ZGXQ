#include "Logger.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QStandardPaths>
#include <QThread>
#include <cstdio>

namespace ZGXQ {

// ── 静态成员 ──────────────────────────────────────────────────────────
bool          Logger::s_enabled = false;
QFile         Logger::s_file;
QTextStream   Logger::s_stream;
QMutex        Logger::s_mutex;

void Logger::init(bool enabled) {
    s_enabled = enabled;
    if (!s_enabled) return;

    // ── 确定日志路径 ──
    QString logDir;
#ifdef Q_OS_WIN
    logDir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
#else
    logDir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
#endif
    // AppLocalDataLocation 在不同平台的值：
    // Windows: C:/Users/<user>/AppData/Local/<AppName>
    // 但规范要求 %APPDATA%，所以 Windows 下使用 AppDataLocation
#ifdef Q_OS_WIN
    logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    // → C:/Users/<user>/AppData/Roaming/<AppName>
#endif

    QDir().mkpath(logDir);
    QString logPath = QDir(logDir).filePath("debuglog.txt");

    s_file.setFileName(logPath);
    if (!s_file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        fprintf(stderr, "[Logger] 无法创建日志文件: %s\n", qPrintable(logPath));
        s_enabled = false;
        return;
    }

    s_stream.setDevice(&s_file);
    info(QStringLiteral("══════ ZGXQ 调试日志启动 ══════"));
    info(QStringLiteral("日志路径: %1").arg(logPath));
    info(QStringLiteral("平台: %1").arg(
#ifdef Q_OS_WIN
        "Windows"
#elif defined(Q_OS_ANDROID)
        "Android"
#elif defined(Q_OS_LINUX)
        "Linux"
#elif defined(Q_OS_MACOS)
        "macOS"
#else
        "Unknown"
#endif
    ));
}

void Logger::shutdown() {
    if (!s_enabled) return;
    info(QStringLiteral("══════ ZGXQ 调试日志关闭 ══════"));
    s_stream.flush();
    s_file.close();
    s_enabled = false;
}

bool Logger::isEnabled() {
    return s_enabled;
}

// ── 格式化 ────────────────────────────────────────────────────────────

QString Logger::formatLine(const QString &level, const QString &msg) {
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    QString threadId = QStringLiteral("0x%1").arg(
        reinterpret_cast<quintptr>(QThread::currentThreadId()), 0, 16);
    return QStringLiteral("[%1] [%2] [%3] %4")
        .arg(timestamp, threadId, level, msg);
}

// ── 写入 ──────────────────────────────────────────────────────────────

void Logger::writeLine(const QString &level, const QString &msg) {
    if (!s_enabled) return;
    QMutexLocker locker(&s_mutex);
    QString line = formatLine(level, msg);
    s_stream << line << "\n";
    s_stream.flush();  // 每次写入后刷新，确保崩溃时日志不丢失
}

// ── 公开方法 ──────────────────────────────────────────────────────────

void Logger::debug(const QString &msg) { writeLine("DEBUG", msg); }
void Logger::info(const QString &msg)  { writeLine("INFO",  msg); }
void Logger::warn(const QString &msg)  { writeLine("WARN",  msg); }
void Logger::error(const QString &msg) { writeLine("ERROR", msg); }

} // namespace ZGXQ
