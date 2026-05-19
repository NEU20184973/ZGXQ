#ifndef PIKAFISHENGINE_H
#define PIKAFISHENGINE_H

#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>

namespace ZGXQ {

/// ELO 等级映射（15级）
struct DifficultyLevel {
    QString name;
    int elo;
};

extern const QVector<DifficultyLevel> DIFFICULTY_LEVELS;

/// UCCI 协议 — 皮卡鱼引擎通信封装
class PikafishEngine : public QObject {
    Q_OBJECT
public:
    explicit PikafishEngine(QObject *parent = nullptr);
    ~PikafishEngine();

    bool start(const QString &enginePath);
    void stop();
    bool isRunning() const;
    bool isReady() const;                  // 引擎完成 ucci → readyok 握手

    // 协议命令
    void sendInit();                       // ucci / uci 初始化
    void setOption(const QString &name, const QString &value);
    void setElo(int elo);
    void setReady();
    void positionFen(const QString &fen);
    void goMovetime(int ms);               // go movetime <ms>
    void goDepth(int depth);               // go depth <n>
    void stopThinking();                   // stop

    // 配置
    enum class AiTimeMode {
        Instant,         // 立刻执行
        SimulateHuman    // 模拟人类（计算完后延迟1-10s）
    };
    void setAiTimeMode(AiTimeMode mode);
    void setSimulateDelay(int minMs, int maxMs);

signals:
    void engineStarted();
    void engineStopped();
    void engineError(const QString &message);
    void bestMove(const QString &moveStr, const QString &ponderStr);
    void thinkingOutput(const QString &info);

private slots:
    void onReadyReadStdout();
    void onReadyReadStderr();
    void onEngineFinished(int exitCode, QProcess::ExitStatus status);

private:
    void parseLine(const QString &line);
    void sendCommand(const QString &cmd);

    QProcess *m_process = nullptr;
    bool m_initialized = false;
    bool m_ready = false;                  // readyok 已收到
    AiTimeMode m_timeMode = AiTimeMode::Instant;
    int m_simulateDelayMin = 1000;
    int m_simulateDelayMax = 10000;
    QTimer m_simulateTimer;
    QTimer m_handshakeTimer;   // UCCI 握手超时检测
    QString m_pendingBestMove;
    QStringList m_stderrLines;     // 引擎 stderr 输出（诊断用）
    int m_pendingElo = -1;         // 待发送的 ELO 值（-1 = 无）
    QString m_pendingEvalFile;     // 待发送的 NNUE 权重路径
};

} // namespace ZGXQ

#endif // PIKAFISHENGINE_H
