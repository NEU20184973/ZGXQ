#ifndef FENPARSER_H
#define FENPARSER_H

#include "NotationParser.h"

namespace ZGXQ {

/// 解析 .fen 格式（初始 FEN + UCCI 走子或 FEN 快照）
class FenParser : public NotationParser {
public:
    ParsedGame parse(const QString &content) override;
    QString name() const override { return QStringLiteral("FEN"); }
};

} // namespace ZGXQ

#endif
