#ifndef ICCSPARSER_H
#define ICCSPARSER_H

#include "NotationParser.h"

namespace ZGXQ {

/// 解析 ICCS 坐标格式 (.pgn)
/// 格式: H2-E2  列 a-i, 行 0-9 (无需棋盘上下文)
class IccsParser : public NotationParser {
public:
    ParsedGame parse(const QString &content) override;
    QString name() const override { return QStringLiteral("ICCS"); }

    /// ICCS 走子 → UCCI 走子 (H2-E2 → h2e2)
    static QString iccsToUcci(const QString &iccs);
};

} // namespace ZGXQ

#endif
