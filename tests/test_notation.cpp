#include <QTest>
#include <QFile>
#include <QDebug>

#include "utility/notation/IccsParser.h"
#include "utility/notation/ChinesePgnParser.h"
#include "utility/notation/WxfParser.h"

using namespace ZGXQ;

class NotationTest : public QObject {
    Q_OBJECT

private:
    QString readFile(const QString &path) {
        QFile f(path);
        f.open(QIODevice::ReadOnly | QIODevice::Text);
        return QString::fromUtf8(f.readAll());
    }
    QStringList movesFromIccs(const QString &path) {
        return IccsParser().parse(readFile(path)).ucciMoves;
    }
    QStringList movesFromChinese(const QString &path) {
        return ChinesePgnParser().parse(readFile(path)).ucciMoves;
    }
    QStringList movesFromWxf(const QString &path) {
        auto result = WxfParser().parse(readFile(path)).ucciMoves;
        return result;
    }
    QStringList movesFromWxfDebug(const QString &path) {
        auto game = WxfParser().parse(readFile(path));
        return game.ucciMoves;
    }
    QString basePath(const QString &suffix) {
        return QStringLiteral("G:/Agent-Study/ZGXQ/resource/") + suffix;
    }

    void verify(const QString &label, const QStringList &iccs, const QStringList &other) {
        int minSize = qMin(iccs.size(), other.size());
        for (int i = 0; i < minSize; ++i) {
            if (iccs[i] != other[i]) {
                qDebug() << "FAIL at move" << (i+1) << "ICCS:" << iccs[i] << "other:" << other[i];
                if (i > 0) qDebug() << "  prev ICCS:" << iccs[i-1] << "prev other:" << other[i-1];
            }
            QVERIFY2(iccs[i] == other[i],
                qPrintable(QString("%1 move %2: ICCS[%3] vs other[%4]")
                    .arg(label).arg(i+1).arg(iccs[i]).arg(other[i])));
        }
        QVERIFY2(iccs.size() == other.size(),
            qPrintable(QString("%1 size after %2 ok: ICCS=%3 other=%4")
                .arg(label).arg(minSize).arg(iccs.size()).arg(other.size())));
    }

private slots:
    void testGame1_Chinese() {
        verify("G1 CN", movesFromIccs(basePath("PGN棋谱样例（ICCS）.pgn")),
                        movesFromChinese(basePath("PGN棋谱样例（中文）.pgn"))); }
    void testGame1_WXF() {
        auto iccs = movesFromIccs(basePath("PGN棋谱样例（ICCS）.pgn"));
        auto wxf  = movesFromWxf(basePath("PGN棋谱样例（WXF）.pgn"));
        int bad = 0;
        for (int i = 0; i < qMin(iccs.size(), wxf.size()) && bad < 3; ++i) {
            if (iccs[i] != wxf[i]) {
                qDebug() << "MISMATCH at move" << (i+1) << "ICCS:" << iccs[i] << "WXF:" << wxf[i];
                if (i>=2) qDebug() << "  -2 ICCS:" << iccs[i-2] << "WXF:" << wxf[i-2];
                if (i>=1) qDebug() << "  -1 ICCS:" << iccs[i-1] << "WXF:" << wxf[i-1];
                bad++;
            }
        }
        verify("G1 WXF", iccs, wxf);
    }
    void testGame2_Chinese() {
        verify("G2 CN", movesFromIccs(basePath("PGN棋谱样例2 （ICCS）.pgn")),
                        movesFromChinese(basePath("PGN棋谱样例2 （中文）.pgn"))); }
    void testGame2_WXF() {
        verify("G2 WXF", movesFromIccs(basePath("PGN棋谱样例2 （ICCS）.pgn")),
                          movesFromWxf(basePath("PGN棋谱样例2 （WXF）.pgn"))); }
};

QTEST_MAIN(NotationTest)
#include "test_notation.moc"
