#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QLockFile>
#include <QStandardPaths>
#include <QTranslator>

#include "daemonserver.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("org.frapps"));
    app.setOrganizationDomain(QStringLiteral("frapps.org"));
    app.setApplicationName(QStringLiteral("harbour-askare"));
    app.setApplicationVersion(QStringLiteral(APP_VERSION));

    QTranslator translator;
    if (translator.load(QLocale(), QStringLiteral("harbour-askare"), QStringLiteral("-"),
                        QStringLiteral("/usr/share/harbour-askare/translations")))
        app.installTranslator(&translator);

    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    QLockFile instanceLock(configDir + QStringLiteral("/daemon.lock"));
    if (!instanceLock.tryLock(0))
        return 0;
    DaemonServer server;
    if (!server.listen())
        return 1;
    return app.exec();
}
