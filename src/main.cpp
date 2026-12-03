// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include "auth/Session.h"
#include "models/ChannelInfo.h"
#include "models/ChannelsModel.h"
#include "models/PostsModel.h"
#include "models/TeamsModel.h"
#include "network/ApiClient.h"
#include "network/AuthorizedNetworkFactory.h"
#include "network/UserDirectory.h"
#include "platform/UrlHandler.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QScopedPointer>

#include <sailfishapp.h>

namespace {

struct Backend
{
    Session *session;
    TeamsModel *teams;
    ChannelsModel *channels;
    PostsModel *posts;
    ChannelInfo *channelInfo;
    UserDirectory *users;
    UrlHandler *urls;
};

// A new login (or a logout) starts everything afresh for the new user.
void resetForUser(const Backend &backend)
{
    const QString userId = backend.session->userId();
    backend.users->clear();
    backend.teams->clear();
    backend.channels->clear();
    backend.channels->setUserId(userId);
    backend.posts->clear();
    backend.posts->setUserId(userId);
    backend.channelInfo->clear();
    backend.channelInfo->setUserId(userId);
}

// QML loads profile pictures with the session token, see AuthorizedNetworkFactory.
void shareCredentials(ApiClient *api, AuthorizedNetworkFactory *factory)
{
    QObject::connect(api, &ApiClient::credentialsChanged, api, [api, factory]() {
        factory->setCredentials(api->server(), api->token());
    });
}

void connectBackend(const Backend &backend)
{
    QObject::connect(backend.session, &Session::loggedInChanged, backend.session,
                     [backend]() { resetForUser(backend); });
    QObject::connect(backend.urls, &UrlHandler::urlReceived, backend.session,
                     &Session::completeSso);
}

void exposeToQml(QQmlContext *context, const Backend &backend)
{
    context->setContextProperty(QStringLiteral("session"), backend.session);
    context->setContextProperty(QStringLiteral("teamsModel"), backend.teams);
    context->setContextProperty(QStringLiteral("channelsModel"), backend.channels);
    context->setContextProperty(QStringLiteral("postsModel"), backend.posts);
    context->setContextProperty(QStringLiteral("channelInfo"), backend.channelInfo);
    context->setContextProperty(QStringLiteral("urlHandler"), backend.urls);
    context->setContextProperty(QStringLiteral("appVersion"),
                                QCoreApplication::applicationVersion());
}

} // namespace

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    app->setOrganizationName(QStringLiteral("io.github.fsilye"));
    app->setApplicationName(QStringLiteral("harbour-fjordtalk"));
    app->setApplicationVersion(QStringLiteral(APP_VERSION));

    ApiClient api;
    AuthorizedNetworkFactory networkFactory; // must outlive the view's engine
    shareCredentials(&api, &networkFactory);
    Session session(&api);
    TeamsModel teams(&api);
    UserDirectory users(&api);
    ChannelsModel channels(&api, &users);
    PostsModel posts(&api, &users);
    ChannelInfo channelInfo(&api, &users);
    UrlHandler urls;
    const Backend backend{&session, &teams, &channels, &posts, &channelInfo, &users, &urls};
    connectBackend(backend);

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->engine()->setNetworkAccessManagerFactory(&networkFactory);
    exposeToQml(view->rootContext(), backend);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    urls.registerOnSessionBus();

    return app->exec();
}
