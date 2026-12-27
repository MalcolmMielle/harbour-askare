#include "daemonserver.h"

#include <QFile>
#include <QJsonValue>
#include <QLocalSocket>

#include "askare/daemonprotocol.h"

namespace {

QJsonObject makeMessage(const QString &type)
{
    QJsonObject out;
    out.insert(QStringLiteral("type"), type);
    return out;
}

}

DaemonServer::DaemonServer(QObject *parent)
    : QObject(parent)
    , m_pendingAction(NoAction)
    , m_pushAlsoRequested(false)
    , m_reloading(false)
    , m_reloadAgain(false)
    , m_reloadCancelled(false)
{
    Session *session = m_engine.session();
    Config *config = m_engine.config();
    connect(&m_server, &QLocalServer::newConnection, this, &DaemonServer::acceptConnections);
    connect(config, &Config::reloadFinished, this, &DaemonServer::finishReload);
    connect(session, &Session::busyChanged, this, [this]() { sendState(); });
    connect(session, &Session::errorMessageChanged, this, [this]() { sendState(); });
    connect(session, &Session::conflictsChanged, this, [this]() { sendState(); });
    connect(session, &Session::tasksChanged, this, [this]() { broadcast(makeMessage(QStringLiteral("changed"))); });
    connect(session, &Session::notice, this, [this](const QString &text) {
        QJsonObject notice = makeMessage(QStringLiteral("notice"));
        notice.insert(QStringLiteral("text"), text);
        broadcast(notice);
    });
    connect(session, &Session::taskMoved, this, [this](const QString &oldHref, const QString &newHref) {
        QJsonObject moved = makeMessage(QStringLiteral("taskMoved"));
        moved.insert(QStringLiteral("oldHref"), oldHref);
        moved.insert(QStringLiteral("newHref"), newHref);
        broadcast(moved);
    });
}

DaemonServer::~DaemonServer()
{
    m_server.close();
    QLocalServer::removeServer(daemonSocketPath());
}

bool DaemonServer::listen()
{
    QLocalServer::removeServer(daemonSocketPath());
    if (!m_server.listen(daemonSocketPath()))
        return false;
    if (QFile::setPermissions(daemonSocketPath(), QFile::ReadOwner | QFile::WriteOwner))
        return true;
    m_server.close();
    QLocalServer::removeServer(daemonSocketPath());
    return false;
}

void DaemonServer::acceptConnections()
{
    while (QLocalSocket *socket = m_server.nextPendingConnection()) {
        m_buffers.insert(socket, QByteArray());
        connect(socket, &QLocalSocket::readyRead, this, [this, socket]() { readMessages(socket); });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket]() { removeSocket(socket); });
        sendState(socket);
    }
}

void DaemonServer::readMessages(QLocalSocket *socket)
{
    auto it = m_buffers.find(socket);
    if (it == m_buffers.end())
        return;
    it->append(socket->readAll());
    const QList<QJsonObject> messages = takeDaemonMessages(&it.value());
    for (const QJsonObject &message : messages)
        applyMessage(message);
}

void DaemonServer::applyMessage(const QJsonObject &message)
{
    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("reload")) {
        requestReload(NoAction);
    } else if (type == QLatin1String("sync")) {
        requestReload(SyncAction);
    } else if (type == QLatin1String("push")) {
        requestReload(PushAction);
    } else if (type == QLatin1String("logout")) {
        logout();
    } else if (type == QLatin1String("resolveKeepMine")) {
        m_engine.session()->resolveKeepMine(message.value(QStringLiteral("href")).toString());
    } else if (type == QLatin1String("resolveKeepTheirs")) {
        m_engine.session()->resolveKeepTheirs(message.value(QStringLiteral("href")).toString());
    }
}

void DaemonServer::requestReload(PendingAction action)
{
    if (action == SyncAction) {
        m_pendingAction = SyncAction;
    } else if (action == PushAction) {
        if (m_pendingAction == NoAction)
            m_pendingAction = PushAction;
        else if (m_pendingAction == SyncAction)
            m_pushAlsoRequested = true;
    }
    if (action == NoAction)
        m_reloadAgain = true;
    if (!m_reloading)
        startReload();
}

void DaemonServer::startReload()
{
    m_reloading = true;
    m_reloadAgain = false;
    m_reloadCancelled = false;
    m_engine.config()->reload();
}

void DaemonServer::finishReload()
{
    if (!m_reloading)
        return;
    m_reloading = false;
    if (m_reloadCancelled) {
        finishCancelledReload();
    } else if (m_reloadAgain) {
        startReload();
    } else {
        runPendingAction();
    }
}

void DaemonServer::finishCancelledReload()
{
    m_reloadCancelled = false;
    if (m_reloadAgain || m_pendingAction != NoAction)
        startReload();
    else
        sendState();
}

void DaemonServer::runPendingAction()
{
    const PendingAction action = m_pendingAction;
    const bool pushAlso = m_pushAlsoRequested;
    m_pendingAction = NoAction;
    m_pushAlsoRequested = false;
    if (!m_engine.config()->secretsError().isEmpty()) {
        sendState();
        return;
    }
    m_engine.session()->refreshCredentials();
    if (action == SyncAction) {
        m_engine.session()->sync();
        // sync() sets busy synchronously, so a push requested alongside it
        // defers through m_pushDeferred and is honored by finishSync() on
        // success or onDavFailed() on failure.
        if (pushAlso)
            m_engine.session()->push();
    } else if (action == PushAction) {
        m_engine.session()->push();
    }
    sendState();
}

void DaemonServer::logout()
{
    m_pendingAction = NoAction;
    m_pushAlsoRequested = false;
    m_reloadAgain = false;
    if (m_reloading) {
        m_reloadCancelled = true;
        m_engine.config()->cancelReload();
    } else if (!m_engine.config()->isReady()) {
        m_engine.config()->cancelReload();
    }
    m_engine.session()->logout();
    broadcast(makeMessage(QStringLiteral("loggedOut")));
    sendState();
}

void DaemonServer::sendState(QLocalSocket *socket)
{
    Session *session = m_engine.session();
    QJsonObject state = makeMessage(QStringLiteral("state"));
    state.insert(QStringLiteral("busy"), session->isBusy());
    const QString error = session->errorMessage().isEmpty() ? m_engine.config()->secretsError()
                                                            : session->errorMessage();
    state.insert(QStringLiteral("error"), error);
    state.insert(QStringLiteral("conflicts"), QJsonValue::fromVariant(session->conflicts()));
    if (socket)
        send(socket, state);
    else
        broadcast(state);
}

void DaemonServer::broadcast(const QJsonObject &message)
{
    for (QLocalSocket *socket : m_buffers.keys())
        send(socket, message);
}

void DaemonServer::send(QLocalSocket *socket, const QJsonObject &message)
{
    if (socket->state() == QLocalSocket::ConnectedState)
        writeDaemonMessage(socket, message);
}

void DaemonServer::removeSocket(QLocalSocket *socket)
{
    m_buffers.remove(socket);
    socket->deleteLater();
}
