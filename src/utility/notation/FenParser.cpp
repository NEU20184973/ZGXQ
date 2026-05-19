#include "FenParser.h"
#include "model/ChessBoard.h"

namespace ZGXQ {

ParsedGame FenParser::parse(const QString &content) {
    ParsedGame game;
    QStringList lines = content.split('\n');

    bool inMoves = false;
    for (const auto &raw : lines) {
        QString line = raw.trimmed();
        if (line.isEmpty()) continue;

        if (line.startsWith("# 标题:")) {
            game.title = line.mid(line.indexOf(':') + 1).trimmed();
        } else if (line.startsWith("# 时间:")) {
            game.dateTime = line.mid(line.indexOf(':') + 1).trimmed();
        } else if (line.startsWith("# 结果:")) {
            game.result = line.mid(line.indexOf(':') + 1).trimmed();
        } else if (line.startsWith("# 初始 FEN:") || line.startsWith("# 走子序列:")) {
            // skip metadata markers
        } else if (!line.startsWith("#")) {
            // 第一个非注释行 = 初始 FEN
            if (game.initialFen.isEmpty()) {
                game.initialFen = line;
            } else {
                // 后续行：UCCI 走子串 或 完整 FEN 快照
                if (line.length() == 4) {
                    // UCCI 走子串 (如 "b2e2")
                    game.ucciMoves.append(line);
                } else {
                    // 完整 FEN 快照 — 通过比较前后 FEN 提取 UCCI 走子
                    // 简化：用 ChessBoard 的 toUcciCoord 反向推导
                    // 此处保留 FEN 行，由调用方处理
                    // 实际使用中，新旧格式均兼容
                    game.ucciMoves.append(line);
                }
            }
        }
    }

    game.valid = !game.initialFen.isEmpty();
    return game;
}

} // namespace ZGXQ
