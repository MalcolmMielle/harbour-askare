#ifndef ASKARE_DAEMONPROTOCOL_H
#define ASKARE_DAEMONPROTOCOL_H

#include <QDebug>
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
        const QByteArray line = buffer->left(end);
        const QJsonDocument document = QJsonDocument::fromJson(line);
        buffer->remove(0, end + 1);
        if (document.isObject()) {
            messages.append(document.object());
        } else if (!line.trimmed().isEmpty()) {
            qWarning() << "takeDaemonMessages: dropping malformed JSON line:"
                       << line.left(80);
        }
        end = buffer->indexOf('\n');
    }
    return messages;
}

#endif
