#ifndef ASKARE_DAEMONPROTOCOL_H
#define ASKARE_DAEMONPROTOCOL_H

#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QLocalSocket>
#include <QStandardPaths>
#include <QString>

inline QString daemonSocketPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
            + QStringLiteral("/daemon.sock");
}

inline void writeDaemonMessage(QLocalSocket *socket, const QJsonObject &message)
{
    socket->write(QJsonDocument(message).toJson(QJsonDocument::Compact));
    socket->write("\n");
}

inline QList<QJsonObject> takeDaemonMessages(QByteArray *buffer)
{
    QList<QJsonObject> messages;
    int end = buffer->indexOf('\n');
    while (end >= 0) {
        const QJsonDocument document = QJsonDocument::fromJson(buffer->left(end));
        buffer->remove(0, end + 1);
        if (document.isObject())
            messages.append(document.object());
        end = buffer->indexOf('\n');
    }
    return messages;
}

#endif
