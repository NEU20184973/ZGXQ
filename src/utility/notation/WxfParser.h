#ifndef WXFPARSER_H
#define WXFPARSER_H

#include "NotationParser.h"

namespace ZGXQ {

class ChessBoard;

/// 解析 WXF (World Xiangqi Federation) 格式 (.pgn)
/// 格式: C2.5 (炮二平五)  N8+7 (马8进7)
class WxfParser : public NotationParser {
public:
    ParsedGame parse(const QString &content) override;
    QString name() const override { return QStringLiteral("WXF"); }

private:
    QString resolveMove(const QString &notation, ChessBoard &board);
    int wxfToPieceType(QChar ch) const;
    int wxfColToUcciCol(QChar ch, bool isRed) const;
};

} // namespace ZGXQ

#endif
