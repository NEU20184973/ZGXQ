#include "NotationParser.h"
#include "FenParser.h"
#include "IccsParser.h"
#include "ChinesePgnParser.h"
#include "WxfParser.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

namespace ZGXQ {

ParserPtr NotationFactory::createFor(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return nullptr;

    QString content = QString::fromUtf8(file.readAll());
    file.close();

    // ── 自动检测格式 ──

    // 1. .fen 文件 → FEN 格式
    if (filePath.endsWith(".fen", Qt::CaseInsensitive))
        return std::make_unique<FenParser>();

    // 2. 检查 PGN 头部的 Format 标签
    if (content.contains("[Format \"ICCS\"]"))
        return std::make_unique<IccsParser>();

    if (content.contains("[Format \"WXF\"]"))
        return std::make_unique<WxfParser>();

    // 3. 默认 PGN → 检测内容特征
    // ICCS: 行如 "1. H2-E2 H9-G7" (含 '-' 的 5 字符 token)
    if (content.contains("-") && content.contains(QRegularExpression("[A-I][0-9]-[A-I][0-9]")))
        return std::make_unique<IccsParser>();

    // WXF: 行如 "1. C2.5 N8+7" (含 '.' 或 '+' 或 '-' 的简短 token)
    if (content.contains(QRegularExpression("[KABNRC]\\d[.+\\-]")))
        return std::make_unique<WxfParser>();

    // 中文: 含中文棋子字符
    if (content.contains(QRegularExpression("[帅将仕士相象馬马车車炮砲兵卒]")))
        return std::make_unique<ChinesePgnParser>();

    // 默认 fallback
    return std::make_unique<FenParser>();
}

QStringList NotationFactory::supportedExtensions() {
    return { "*.fen", "*.pgn" };
}

} // namespace ZGXQ
