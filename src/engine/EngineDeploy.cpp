#include "EngineDeploy.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

namespace ZGXQ {

QString EngineDeploy::platformName() {
#ifdef Q_OS_WIN
    return QStringLiteral("Windows");
#elif defined(Q_OS_ANDROID)
    return QStringLiteral("Android");
#elif defined(Q_OS_LINUX)
    return QStringLiteral("Linux");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("MacOS");
#else
    return QStringLiteral("Unknown");
#endif
}

QString EngineDeploy::selectBestBinary() {
    // 根据 CPU 特性选择最优引擎
    // 简化：在 Windows 上用 sse41-popcnt 作为最兼容版本
    // 也可以用 CPUID 检测 AVX2 等
#ifdef Q_OS_WIN
    return QStringLiteral("Windows/pikafish-sse41-popcnt.exe");
#elif defined(Q_OS_ANDROID)
    return QStringLiteral("Android/pikafish-armv8");
#elif defined(Q_OS_LINUX)
    return QStringLiteral("Linux/pikafish-sse41-popcnt");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("MacOS/pikafish-apple-silicon");
#else
    return QString();
#endif
}

QString EngineDeploy::windowsEnginePath() {
    // Windows: exe 所在目录下的 resource/pikafish/
    QString appDir = QCoreApplication::applicationDirPath();
    QString bestBin = selectBestBinary();
    if (bestBin.isEmpty()) return QString();

    // 尝试第一个路径：与 exe 同级
    QString path = QDir(appDir).filePath(QStringLiteral("resource/pikafish/") + bestBin);
    if (QFileInfo::exists(path)) return QFileInfo(path).absoluteFilePath();

    // 尝试第二个路径：项目根（开发时）
    path = QDir(appDir).filePath(QStringLiteral("../../resource/pikafish/") + bestBin);
    if (QFileInfo::exists(path)) return QFileInfo(path).absoluteFilePath();

    return QString();
}

QString EngineDeploy::androidEnginePath() {
    // Android: 从 assets 解压到应用私有目录
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir dir(dataDir);
    if (!dir.exists()) dir.mkpath(".");

    QString enginesDir = dir.filePath(QStringLiteral("engines"));
    QDir().mkpath(enginesDir);

    QString bestBin = selectBestBinary();
    QString destPath = QDir(enginesDir).filePath(bestBin);

    if (!QFileInfo::exists(destPath)) {
        // 从 assets 中提取
        if (!extractFromAssets(bestBin, destPath)) {
            return QString();
        }
    }

    // 设置可执行权限
    QFile::setPermissions(destPath,
        QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
        QFileDevice::ReadGroup | QFileDevice::ExeGroup |
        QFileDevice::ReadOther | QFileDevice::ExeOther);

    return destPath;
}

QString EngineDeploy::linuxEnginePath() {
    QString appDir = QCoreApplication::applicationDirPath();
    QString bestBin = selectBestBinary();
    QString path = QDir(appDir).filePath(QStringLiteral("resource/pikafish/") + bestBin);
    if (QFileInfo::exists(path)) return QFileInfo(path).absoluteFilePath();

    path = QDir(appDir).filePath(QStringLiteral("../../resource/pikafish/") + bestBin);
    if (QFileInfo::exists(path)) return QFileInfo(path).absoluteFilePath();

    return QString();
}

QString EngineDeploy::macosEnginePath() {
    QString appDir = QCoreApplication::applicationDirPath();
    QString bestBin = selectBestBinary();
    // macOS .app bundle: Contents/MacOS/
    QString path = QDir(appDir).filePath(QStringLiteral("../Resources/pikafish/") + bestBin);
    if (QFileInfo::exists(path)) return QFileInfo(path).absoluteFilePath();

    path = QDir(appDir).filePath(QStringLiteral("../../resource/pikafish/") + bestBin);
    if (QFileInfo::exists(path)) return QFileInfo(path).absoluteFilePath();

    return QString();
}

QString EngineDeploy::enginePath() {
#ifdef Q_OS_WIN
    return windowsEnginePath();
#elif defined(Q_OS_ANDROID)
    return androidEnginePath();
#elif defined(Q_OS_LINUX)
    return linuxEnginePath();
#elif defined(Q_OS_MACOS)
    return macosEnginePath();
#else
    return QString();
#endif
}

QString EngineDeploy::deployFromQrc() {
    // 从 qrc 资源提取引擎到临时目录
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString engineDir = QDir(tempDir).filePath("zgxq_engine");
    QDir().mkpath(engineDir);

    QString exePath = QDir(engineDir).filePath("pikafish.exe");
    QString nnuePath = QDir(engineDir).filePath("pikafish.nnue");

    // 如果已存在，直接返回
    if (QFileInfo::exists(exePath) && QFileInfo::exists(nnuePath)) {
        QFile::setPermissions(exePath,
            QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
            QFileDevice::ReadGroup | QFileDevice::ExeGroup |
            QFileDevice::ReadOther | QFileDevice::ExeOther);
        return QFileInfo(exePath).absoluteFilePath();
    }

    // 从 qrc 复制
    if (!QFile::copy(":/engine/pikafish.exe", exePath)) return QString();
    if (!QFile::copy(":/engine/pikafish.nnue", nnuePath)) return QString();

    QFile::setPermissions(exePath,
        QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
        QFileDevice::ReadGroup | QFileDevice::ExeGroup |
        QFileDevice::ReadOther | QFileDevice::ExeOther);

    return QFileInfo(exePath).absoluteFilePath();
}

QString EngineDeploy::deployEngine() {
    QString path = enginePath();
    if (path.isEmpty()) return QString();

    // Windows 不需要额外设置权限（.exe 天然可执行）
    // Android 已在 enginePath() 中设置
#ifndef Q_OS_WIN
    QFileInfo fi(path);
    if (fi.exists() && !fi.isExecutable()) {
        QFile::setPermissions(path,
            QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
            QFileDevice::ReadGroup | QFileDevice::ExeGroup |
            QFileDevice::ReadOther | QFileDevice::ExeOther);
    }
#endif

    return QFileInfo(path).absoluteFilePath();
}

bool EngineDeploy::extractFromAssets(const QString &assetName, const QString &destPath) {
#ifdef Q_OS_ANDROID
    // Android: 从 assets 复制到私有目录
    QFile assetFile(QStringLiteral("assets:/engines/") + assetName);
    if (!assetFile.exists()) {
        // 也尝试直接从 APK assets 路径
        assetFile.setFileName(QStringLiteral("assets:/") + assetName);
    }
    if (!assetFile.exists()) {
        return false;
    }
    return assetFile.copy(destPath);
#else
    Q_UNUSED(assetName)
    Q_UNUSED(destPath)
    return false;
#endif
}

} // namespace ZGXQ
