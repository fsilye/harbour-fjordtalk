// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AuthorizedNetworkFactory.h"

#include <QMutexLocker>
#include <QNetworkAccessManager>
#include <QNetworkRequest>

namespace {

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
        return QNetworkAccessManager::createRequest(op, request, data);
    }

private:
    const AuthorizedNetworkFactory *m_factory;
};

} // namespace

QNetworkAccessManager *AuthorizedNetworkFactory::create(QObject *parent)
{
    return new AuthorizingManager(this, parent);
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
