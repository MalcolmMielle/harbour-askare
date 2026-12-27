#include "daemonclient.h"

#include <QDebug>
#include <QJsonArray>

#include "config.h"
#include "daemonprotocol.h"

namespace {

QJsonObject makeMessage(const QString &type)
{
    QJsonObject out;
    out.insert(QStringLiteral("type"), type);
    return out;
}

}

DaemonClient::DaemonClient(Config *config, QObject *parent)
    : SyncBridge(parent)
    , m_config(config)
    , m_busy(false)
    , m_credentialsWritesPending(0)
    , m_applyingRemoteConfiguration(false)
{
    m_reconnect.setInterval(2000);
    connect(&m_reconnect, &QTimer::timeout, this, &DaemonClient::connectToDaemon);
    connect(&m_socket, &QLocalSocket::connected, this, [this]() {
        m_reconnect.stop();
        m_buffer.clear();
        sendReload();
        flushMessages();
    });
    connect(&m_socket, &QLocalSocket::disconnected, this, [this]() {
        setBusy(false);
        m_reconnect.start();
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &DaemonClient::readMessages);
    connect(m_config, &Config::serverUrlChanged, this, &DaemonClient::sendReload);
    connect(m_config, &Config::usernameChanged, this, &DaemonClient::sendReload);
    connect(m_config, &Config::ignoreSslErrorsChanged, this, &DaemonClient::sendReload);
    connect(m_config, &Config::syncOnStartChanged, this, &DaemonClient::sendReload);
    connect(m_config, &Config::syncIntervalChanged, this, &DaemonClient::sendReload);
    connect(m_config, &Config::syncAfterPushChanged, this, &DaemonClient::sendReload);
    connect(m_config, &Config::passwordSaveStarted, this, &DaemonClient::holdRequests);
    connect(m_config, &Config::credentialsStored, this, &DaemonClient::releaseRequests);
    connect(m_config, &Config::secretsErrorChanged, this, &DaemonClient::failRequests);
    connectToDaemon();
    m_reconnect.start();
}

void DaemonClient::connectToDaemon()
{
    if (m_socket.state() == QLocalSocket::UnconnectedState)
        m_socket.connectToServer(daemonSocketPath());
}

void DaemonClient::sendReload()
{
    if (!m_applyingRemoteConfiguration)
        sendMessage(makeMessage(QStringLiteral("reload")));
}

void DaemonClient::sendMessage(const QJsonObject &message)
{
    if (m_socket.state() != QLocalSocket::ConnectedState || m_credentialsWritesPending) {
        m_pending.append(message);
        return;
    }
    writeDaemonMessage(&m_socket, message);
}

void DaemonClient::flushMessages()
{
    if (m_credentialsWritesPending || m_socket.state() != QLocalSocket::ConnectedState)
        return;
    const QList<QJsonObject> pending = m_pending;
    m_pending.clear();
    for (const QJsonObject &message : pending)
        writeDaemonMessage(&m_socket, message);
}

void DaemonClient::sync()
{
    sendMessage(makeMessage(QStringLiteral("sync")));
}

void DaemonClient::push()
{
    sendMessage(makeMessage(QStringLiteral("push")));
}

void DaemonClient::logout()
{
    sendMessage(makeMessage(QStringLiteral("logout")));
}

void DaemonClient::resolveKeepMine(const QString &href)
{
    QJsonObject request = makeMessage(QStringLiteral("resolveKeepMine"));
    request.insert(QStringLiteral("href"), href);
    sendMessage(request);
}

void DaemonClient::resolveKeepTheirs(const QString &href)
{
    QJsonObject request = makeMessage(QStringLiteral("resolveKeepTheirs"));
    request.insert(QStringLiteral("href"), href);
    sendMessage(request);
}

void DaemonClient::holdRequests()
{
    ++m_credentialsWritesPending;
    setError(QString());
}

void DaemonClient::failRequests()
{
    if (m_credentialsWritesPending <= 0 || m_config->secretsError().isEmpty())
        return;
    m_credentialsWritesPending = 0;
    QJsonObject logout;
    for (const QJsonObject &message : m_pending) {
        const QString type = message.value(QStringLiteral("type")).toString();
        if (type == QLatin1String("logout"))
            logout = message;
        else
            qWarning() << "DaemonClient: dropping pending" << type
                       << "request due to secrets error:" << m_config->secretsError();
    }
    m_pending.clear();
    if (!logout.isEmpty())
        sendMessage(logout);
    setError(m_config->secretsError());
}

void DaemonClient::releaseRequests()
{
    if (m_credentialsWritesPending <= 0)
        return;
    --m_credentialsWritesPending;
    if (m_credentialsWritesPending == 0) {
        sendReload();
        flushMessages();
    }
}

void DaemonClient::readMessages()
{
    m_buffer.append(m_socket.readAll());
    const QList<QJsonObject> messages = takeDaemonMessages(&m_buffer);
    for (const QJsonObject &message : messages)
        applyMessage(message);
}

void DaemonClient::applyMessage(const QJsonObject &message)
{
    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("state")) {
        applyState(message);
    } else if (type == QLatin1String("changed")) {
        emit changed();
    } else if (type == QLatin1String("notice")) {
        emit notice(message.value(QStringLiteral("text")).toString());
    } else if (type == QLatin1String("taskMoved")) {
        emit taskMoved(message.value(QStringLiteral("oldHref")).toString(),
                       message.value(QStringLiteral("newHref")).toString());
    } else if (type == QLatin1String("loggedOut")) {
        m_applyingRemoteConfiguration = true;
        m_config->clearCredentials();
        m_applyingRemoteConfiguration = false;
        m_pending.clear();
        setConflicts(QVariantList());
        setError(QString());
        emit changed();
    }
}

void DaemonClient::applyState(const QJsonObject &message)
{
    setBusy(message.value(QStringLiteral("busy")).toBool());
    setError(message.value(QStringLiteral("error")).toString());
    setConflicts(message.value(QStringLiteral("conflicts")).toArray().toVariantList());
}

void DaemonClient::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged(m_busy);
}

void DaemonClient::setError(const QString &error)
{
    if (m_error == error)
        return;
    m_error = error;
    emit errorMessageChanged(m_error);
}

void DaemonClient::setConflicts(const QVariantList &conflicts)
{
    if (m_conflicts == conflicts)
        return;
    m_conflicts = conflicts;
    emit conflictsChanged();
}
