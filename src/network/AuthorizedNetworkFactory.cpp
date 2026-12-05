// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AuthorizedNetworkFactory.h"

#include <QCoreApplication>
#include <QMutexLocker>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QThread>

namespace {

const qint64 CacheBytes = 100 * 1024 * 1024;

// Emoji pictures never change for a name: always take them from the cache
// when they are there, whatever the server's cache headers say.
bool alwaysFromCache(const QUrl &url)
{
    return url.path().contains(QLatin1String("/static/emoji/"));
}

// One cache folder per thread: QML loads images on its own thread, and two
// QNetworkDiskCache objects must not share a folder.
QNetworkDiskCache *diskCache(QObject *parent)
{
    const bool mainThread = QThread::currentThread() == QCoreApplication::instance()->thread();
    auto *cache = new QNetworkDiskCache(parent);
    cache->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
                             + (mainThread ? QStringLiteral("/network-main")
                                           : QStringLiteral("/network-images")));
    cache->setMaximumCacheSize(CacheBytes);
    return cache;
}

class AuthorizingManager : public QNetworkAccessManager
{
public:
    AuthorizingManager(const AuthorizedNetworkFactory *factory, QObject *parent)
        : QNetworkAccessManager(parent)
        , m_factory(factory)
    {
    }

protected:
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &original,
                                 QIODevice *data) override
    {
        QNetworkRequest request(original);
        const QByteArray authorization = m_factory->authorizationFor(request.url());
        if (!authorization.isEmpty())
            request.setRawHeader("Authorization", authorization);
        if (alwaysFromCache(request.url()))
            request.setAttribute(QNetworkRequest::CacheLoadControlAttribute,
                                 QNetworkRequest::PreferCache);
        return QNetworkAccessManager::createRequest(op, request, data);
    }

private:
    const AuthorizedNetworkFactory *m_factory;
};

} // namespace

QNetworkAccessManager *AuthorizedNetworkFactory::create(QObject *parent)
{
    auto *manager = new AuthorizingManager(this, parent);
    manager->setCache(diskCache(manager));
    return manager;
}

void AuthorizedNetworkFactory::setCredentials(const QUrl &server, const QString &token)
{
    QMutexLocker locker(&m_mutex);
    m_serverPrefix = server.isValid()
        ? server.toString(QUrl::FullyEncoded) + QLatin1Char('/')
        : QString();
    m_token = token;
}

QByteArray AuthorizedNetworkFactory::authorizationFor(const QUrl &url) const
{
    QMutexLocker locker(&m_mutex);
    if (m_token.isEmpty() || m_serverPrefix.isEmpty()
        || !url.toString(QUrl::FullyEncoded).startsWith(m_serverPrefix))
        return QByteArray();
    return "Bearer " + m_token.toUtf8();
}
