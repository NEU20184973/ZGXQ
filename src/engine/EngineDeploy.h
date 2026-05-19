#ifndef ENGINEDEPLOY_H
#define ENGINEDEPLOY_H

#include <QString>

namespace ZGXQ {

/// 跨平台引擎部署：检测、提取、设置权限，返回可执行路径
class EngineDeploy {
public:
    /// 为主平台选择最佳引擎二进制，必要时从 assets 提取，返回可执行路径
    /// 失败返回空字符串
    static QString deployEngine();

    /// 获取引擎可执行文件的期望路径（不执行提取）
    static QString enginePath();

    /// 当前平台标识
    static QString platformName();

private:
    static QString selectBestBinary();
    static QString windowsEnginePath();
    static QString androidEnginePath();
    static QString linuxEnginePath();
    static QString macosEnginePath();
    static bool extractFromAssets(const QString &assetName, const QString &destPath);
};

} // namespace ZGXQ

#endif // ENGINEDEPLOY_H
