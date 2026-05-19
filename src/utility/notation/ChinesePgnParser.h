#ifndef CHINESEPGNPARSER_H
#define CHINESEPGNPARSER_H

#include "NotationParser.h"

namespace ZGXQ {

class ChessBoard;

/// 解析中文描述棋谱 (.pgn)
/// 格式: 炮二平五  马8进7
/// 需要棋盘上下文来解析（依赖当前局面找到对应棋子）
class ChinesePgnParser : public NotationParser {
public:
    ParsedGame parse(const QString &content) override;
    QString name() const override { return QStringLiteral("ChinesePGN"); }

private:
    /// 从中文走子符号解析为 UCCI（需要当前 board 上下文）
    QString resolveMove(const QString &chineseNotation, ChessBoard &board);
    int chineseColToUcciCol(QChar ch, bool isRed) const;
    int chinesePieceToType(QChar ch) const;
};

} // namespace ZGXQ

#endif
