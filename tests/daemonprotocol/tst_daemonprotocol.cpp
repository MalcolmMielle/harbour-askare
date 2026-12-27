#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTemporaryDir>
#include <QtTest>

#include "daemonprotocol.h"

class TestDaemonProtocol : public QObject
{
    Q_OBJECT

private slots:
    void buffersPartialAndMultipleMessages();
    void writesCompactJsonLines();
};

void TestDaemonProtocol::buffersPartialAndMultipleMessages()
{
    QJsonObject firstMessage;
    firstMessage.insert(QStringLiteral("type"), QStringLiteral("sync"));
    QJsonObject secondMessage;
    secondMessage.insert(QStringLiteral("type"), QStringLiteral("push"));
    const QByteArray first = QJsonDocument(firstMessage).toJson(QJsonDocument::Compact);
    const QByteArray second = QJsonDocument(secondMessage).toJson(QJsonDocument::Compact);
    QByteArray buffer = first.left(3);
    QVERIFY(takeDaemonMessages(&buffer).isEmpty());

    buffer.append(first.mid(3) + '\n' + "not-json\n" + second + '\n');
    const QList<QJsonObject> messages = takeDaemonMessages(&buffer);
    QCOMPARE(messages.size(), 2);
    QCOMPARE(messages.at(0).value(QStringLiteral("type")).toString(), QStringLiteral("sync"));
    QCOMPARE(messages.at(1).value(QStringLiteral("type")).toString(), QStringLiteral("push"));
    QVERIFY(buffer.isEmpty());
}

void TestDaemonProtocol::writesCompactJsonLines()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.path() + QStringLiteral("/daemon.sock");
    QLocalServer server;
    QVERIFY(server.listen(path));
    QLocalSocket client;
    client.connectToServer(path);
    QVERIFY(client.waitForConnected());
    QVERIFY(server.waitForNewConnection());
    QLocalSocket *peer = server.nextPendingConnection();
    QVERIFY(peer);

    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("sync"));
    const QByteArray expected = QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
    writeDaemonMessage(&client, message);
    QVERIFY(client.waitForBytesWritten());
    QTRY_VERIFY(peer->bytesAvailable() >= expected.size());
    QCOMPARE(peer->readAll(), expected);

    delete peer;
}

QTEST_GUILESS_MAIN(TestDaemonProtocol)

#include "tst_daemonprotocol.moc"
