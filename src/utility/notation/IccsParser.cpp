#include "IccsParser.h"

namespace ZGXQ {

ParsedGame IccsParser::parse(const QString &content) {
    ParsedGame game;
    game.initialFen = QStringLiteral(
        "rnbakabnr/9/1c5c1/p1p1p1p1p/9/9/P1P1P1P1P/1C5C1/9/RNBAKABNR w - - 0 1");

    QStringList lines = content.split('\n');
    for (const auto &raw : lines) {
        QString line = raw.trimmed();
        if (line.isEmpty()) continue;

        if (line.startsWith("[")) {
            if (line.contains("Title")) {
                int s = line.indexOf('"') + 1, e = line.lastIndexOf('"');
                game.title = line.mid(s, e - s);
            } else if (line.contains("Result")) {
                int s = line.indexOf('"') + 1, e = line.lastIndexOf('"');
                QString r = line.mid(s, e - s);
                if (r == "红胜") game.result = QStringLiteral("红方胜");
                else if (r == "黑胜") game.result = QStringLiteral("黑方胜");
                else game.result = QStringLiteral("和棋");
            } else if (line.contains("Time")) {
                int s = line.indexOf('"') + 1, e = line.lastIndexOf('"');
                game.dateTime = line.mid(s, e - s);
            }
        } else if (line.contains('.')) {
            // 走子行: "1. H2-E2 H9-G7"
            QStringList parts = line.split(' ');
            for (const auto &p : parts) {
                if (p.contains('-') && p.length() == 5) {
                    game.ucciMoves.append(iccsToUcci(p));
                }
            }
        }
    }

    game.valid = true;
    return game;
}

QString IccsParser::iccsToUcci(const QString &iccs) {
    // H2-E2 → h2e2
    return iccs.toLower().remove('-');
}

} // namespace ZGXQ
