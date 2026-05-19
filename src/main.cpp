#include <QApplication>
#include <QCommandLineParser>
#include "utility/Logger.h"
#include "view/MainWindow.h"

using namespace ZGXQ;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("ZGXQ");
    app.setApplicationVersion("1.0.0");

    // ── 解析 --debug 参数 ──
    QCommandLineParser parser;
    QCommandLineOption debugOption("debug", QStringLiteral("启用调试日志"));
    parser.addOption(debugOption);
    parser.process(app);

    Logger::init(parser.isSet(debugOption));

    Logger::info(QStringLiteral("程序启动 v%1").arg(app.applicationVersion()));

    MainWindow window;
    window.show();

    int ret = app.exec();

    Logger::shutdown();
    return ret;
}
