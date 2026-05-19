#ifndef NOTATIONPARSER_H
#define NOTATIONPARSER_H

#include <QString>
#include <QStringList>
#include <memory>

namespace ZGXQ {

/// 统一解析结果
struct ParsedGame {
    QString initialFen;      // 初始局面 FEN
    QStringList ucciMoves;   // UCCI 走子序列 (如 "b2e2")
    QString result;          // "红方胜" / "黑方胜" / "和棋"
    QString title;           // 棋谱标题（可选）
    QString dateTime;        // 时间
    bool valid = false;
};

/// 抽象解析器（策略模式）
class NotationParser {
public:
    virtual ~NotationParser() = default;

    /// 从文件内容解析
    virtual ParsedGame parse(const QString &content) = 0;

    /// 解析器名称
    virtual QString name() const = 0;
};

using ParserPtr = std::unique_ptr<NotationParser>;

/// 工厂：根据文件内容自动选择解析器
class NotationFactory {
public:
    /// 检测并创建合适的解析器
    static ParserPtr createFor(const QString &filePath);

    /// 支持的扩展名列表
    static QStringList supportedExtensions();
};

} // namespace ZGXQ

#endif // NOTATIONPARSER_H
