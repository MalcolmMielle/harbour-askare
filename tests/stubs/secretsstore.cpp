#include "secretsstore.h"

namespace SecretsStoreStub {
bool deferLoads = false;
}

// A desktop build has no Sailfish Secrets. The credentials a test sets through
// Config are the ones the APIs use, and no password is read back from a store,
// so nothing here has to keep one. `load()` answers with no password at all,
// which is what a device whose secure storage has lost the entry gives: the
// app comes up at the sign-in page with its copy of the lists still on disk.
SecretsStore::SecretsStore(QObject *parent)
    : QObject(parent)
    , m_collectionExists(false)
{
}

void SecretsStore::load()
{
    if (!SecretsStoreStub::deferLoads)
        emit loaded(QString());
}

void SecretsStore::save(const QString &)
{
    emit stored();
}

void SecretsStore::remove()
{
}
