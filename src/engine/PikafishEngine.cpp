#include "PikafishEngine.h"
#include "utility/Logger.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRandomGenerator>

namespace ZGXQ {

const QVector<DifficultyLevel> DIFFICULTY_LEVELS = {
    { QStringLiteral("学徒1级"),   100  },
    { QStringLiteral("学徒2级"),   200  },
    { QStringLiteral("学徒3级"),   300  },
    { QStringLiteral("业余1段"),   400  },
    { QStringLiteral("业余2段"),   600  },
    { QStringLiteral("业余3段"),   800  },
    { QStringLiteral("业余4段"),  1000  },
    { QStringLiteral("业余5段"),  1200  },
    { QStringLiteral("业余6段"),  1400  },
    { QStringLiteral("业余7段"),  1600  },
    { QStringLiteral("业余8段"),  1800  },
    { QStringLiteral("业余9段"),  2000  },
    { QStringLiteral("普通职业"),  2300  },
    { QStringLiteral("一线职业"),  2600  },
    { QStringLiteral("世界冠军"),  3000  },
};

PikafishEngine::PikafishEngine(QObject *parent) : QObject(parent) {
    m_simulateTimer.setSingleShot(true);
    connect(&m_simulateTimer, &QTimer::timeout, this, [this]() {
        emit bestMove(m_pendingBestMove, QString());
        m_pendingBestMove.clear();
    });

    // 握手超时：10 秒内未收到 readyok 则报错
    m_handshakeTimer.setSingleShot(true);
    connect(&m_handshakeTimer, &QTimer::timeout, this, [this]() {
        if (!m_ready) {
            emit engineError(QStringLiteral("UCCI 握手超时 (10s): 引擎未响应 readyok"));
            stop();
        }
    });
}

PikafishEngine::~PikafishEngine() { stop(); }

bool PikafishEngine::start(const QString &enginePath) {
    if (m_process) stop();

    QFileInfo fi(enginePath);
    if (!fi.exists() || !fi.isExecutable()) {
        emit engineError(QStringLiteral("引擎文件不存在或不可执行: %1").arg(enginePath));
        return false;
    }

    m_process = new QProcess(this);
    m_process->setProgram(enginePath);
    // 设置工作目录为引擎所在目录，确保 pikafish.nnue 等文件能被引擎找到
    QString engineDir = QFileInfo(enginePath).absolutePath();
    m_process->setWorkingDirectory(engineDir);
    // 分离 stdout / stderr 通道
    m_process->setProcessChannelMode(QProcess::SeparateChannels);

    connect(m_process, &QProcess::readyReadStandardOutput, this, &PikafishEngine::onReadyReadStdout);
    connect(m_process, &QProcess::readyReadStandardError,  this, &PikafishEngine::onReadyReadStderr);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &PikafishEngine::onEngineFinished);

    m_stderrLines.clear();
    m_pendingElo = -1;
    // 记录 NNUE 权重路径以备发送 setoption
    m_pendingEvalFile = QDir(engineDir).filePath("pikafish.nnue");

    Logger::info(QStringLiteral("引擎启动: %1").arg(enginePath));
    m_process->start();
    if (!m_process->waitForStarted(3000)) {
        emit engineError(QStringLiteral("引擎启动失败: %1").arg(m_process->errorString()));
        stop();
        return false;
    }

    // 启动 UCCI 握手超时检测（10 秒内必须收到 readyok）
    m_handshakeTimer.start(10000);

    sendInit();
    Logger::info(QStringLiteral("引擎进程已启动, 等待 UCI 握手…"));
    return true;
}

void PikafishEngine::stop() {
    Logger::info(QStringLiteral("引擎停止"));
    m_handshakeTimer.stop();
    if (m_process && m_process->state() != QProcess::NotRunning) {
        sendCommand("quit");
        if (!m_process->waitForFinished(3000)) {
            m_process->kill();
            m_process->waitForFinished(2000);
        }
    }
    delete m_process;
    m_process = nullptr;
    m_initialized = false;
    m_ready = false;
    m_simulateTimer.stop();
    m_pendingBestMove.clear();
    m_stderrLines.clear();
    m_pendingElo = -1;
    emit engineStopped();
}

bool PikafishEngine::isRunning() const {
    return m_process && m_process->state() == QProcess::Running;
}

bool PikafishEngine::isReady() const {
    return isRunning() && m_ready;
}

void PikafishEngine::sendInit() {
    // Pikafish 使用标准 UCI 协议（非 UCCI）
    sendCommand("uci");
}

void PikafishEngine::setOption(const QString &name, const QString &value) {
    sendCommand(QStringLiteral("setoption name %1 value %2").arg(name, value));
}

void PikafishEngine::setElo(int elo) {
    // Pikafish 使用 UCI 协议，选项名为 UCI_Elo，需先开启 UCI_LimitStrength
    if (m_initialized) {
        setOption(QStringLiteral("UCI_LimitStrength"), QStringLiteral("true"));
        setOption(QStringLiteral("UCI_Elo"), QString::number(elo));
    } else {
        m_pendingElo = elo;
    }
}

void PikafishEngine::setReady() {
    sendCommand("isready");
}

void PikafishEngine::positionFen(const QString &fen) {
    sendCommand(QStringLiteral("position fen %1").arg(fen));
}

void PikafishEngine::goMovetime(int ms) {
    sendCommand(QStringLiteral("go movetime %1").arg(ms));
}

void PikafishEngine::goDepth(int depth) {
    sendCommand(QStringLiteral("go depth %1").arg(depth));
}

void PikafishEngine::stopThinking() {
    sendCommand("stop");
}

void PikafishEngine::setAiTimeMode(AiTimeMode mode) {
    m_timeMode = mode;
}

void PikafishEngine::setSimulateDelay(int minMs, int maxMs) {
    m_simulateDelayMin = minMs;
    m_simulateDelayMax = maxMs;
}

void PikafishEngine::onReadyReadStdout() {
    while (m_process->canReadLine()) {
        QByteArray line = m_process->readLine().trimmed();
        if (!line.isEmpty()) {
            parseLine(QString::fromUtf8(line));
        }
    }
}

void PikafishEngine::onReadyReadStderr() {
    while (m_process->canReadLine()) {
        QByteArray line = m_process->readLine().trimmed();
        if (!line.isEmpty()) {
            m_stderrLines.append(QString::fromUtf8(line));
            // 保留最近 20 行用于诊断
            if (m_stderrLines.size() > 20)
                m_stderrLines.removeFirst();
        }
    }
}

void PikafishEngine::onEngineFinished(int exitCode, QProcess::ExitStatus status) {
    Logger::warn(QStringLiteral("引擎进程退出 (exit: %1, status: %2)").arg(exitCode).arg(status));
    m_handshakeTimer.stop();
    if (status == QProcess::CrashExit) {
        emit engineError(QStringLiteral("引擎异常退出 (exit code: %1)").arg(exitCode));
    } else if (!m_ready) {
        QString detail;
        if (!m_stderrLines.isEmpty()) {
            detail = QStringLiteral(" | stderr: ") + m_stderrLines.join(" | ").left(200);
        }
        emit engineError(QStringLiteral("引擎在握手完成前退出 (exit: %1)%2")
            .arg(exitCode).arg(detail));
    }
    m_initialized = false;
    m_ready = false;
    emit engineStopped();
}

void PikafishEngine::parseLine(const QString &line) {
    if (line.startsWith("ucciok") || line.startsWith("uciok")) {
        Logger::info(QStringLiteral("收到 uciok, 引擎初始化完成"));
        m_initialized = true;
        // 发送排队中的 setoption 命令（必须在 isready 之前）
        if (m_pendingElo >= 0) {
            int elo = m_pendingElo;
            m_pendingElo = -1;
            setElo(elo);  // setElo 内部会发送 UCI_LimitStrength + UCI_Elo
        }
        if (!m_pendingEvalFile.isEmpty() && QFileInfo::exists(m_pendingEvalFile)) {
            // 部分引擎需要显式指定 EvalFile
            // sendCommand(QStringLiteral("setoption name EvalFile value %1").arg(m_pendingEvalFile));
        }
        setReady();   // → 发送 isready，引擎将回复 readyok
    } else if (line.startsWith("readyok")) {
        Logger::info(QStringLiteral("收到 readyok, 引擎就绪"));
        m_ready = true;
        m_handshakeTimer.stop();
        emit engineStarted();   // 引擎真正就绪，可以接受 position / go
    } else if (line.startsWith("bestmove")) {
        // 格式: bestmove <move> [ponder <move>]
        QStringList parts = line.split(' ', Qt::SkipEmptyParts);
        if (parts.size() >= 2) {
            QString best = parts[1];
            QString ponder;
            if (parts.size() >= 4 && parts[2] == "ponder") {
                ponder = parts[3];
            }

            if (m_timeMode == AiTimeMode::SimulateHuman) {
                m_pendingBestMove = best;
                int delay = QRandomGenerator::global()->bounded(m_simulateDelayMin, m_simulateDelayMax + 1);
                m_simulateTimer.start(delay);
            } else {
                Logger::info(QStringLiteral("<<< bestmove %1").arg(best));
                emit bestMove(best, ponder);
            }
        }
    } else if (line.startsWith("info")) {
        emit thinkingOutput(line);
    }
}

void PikafishEngine::sendCommand(const QString &cmd) {
    Logger::debug(QStringLiteral(">>> %1").arg(cmd));
    if (!m_process || m_process->state() != QProcess::Running) return;
    QByteArray data = (cmd + "\n").toUtf8();
    qint64 written = m_process->write(data);
    if (written != data.size()) {
        emit engineError(QStringLiteral("引擎写入失败: 预期 %1 字节, 实际 %2 字节")
            .arg(data.size()).arg(written));
    }
    // 等待数据刷新到管道，避免缓冲
    m_process->waitForBytesWritten(100);
}

} // namespace ZGXQ
