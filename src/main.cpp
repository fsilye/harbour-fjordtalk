// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include "auth/Session.h"
#include "models/ChannelsModel.h"
#include "models/TeamsModel.h"
#include "network/ApiClient.h"
#include "platform/UrlHandler.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>

#include <sailfishapp.h>

namespace {

struct Backend
{
    Session *session;
    TeamsModel *teams;
    ChannelsModel *channels;
    UrlHandler *urls;
};

// A new login (or a logout) starts the lists afresh.
void connectBackend(const Backend &backend)
{
    Session *session = backend.session;
    ChannelsModel *channels = backend.channels;
    QObject::connect(session, &Session::loggedInChanged, backend.teams, &TeamsModel::clear);
    QObject::connect(session, &Session::loggedInChanged, channels, [session, channels]() {
        channels->clear();
        channels->setUserId(session->userId());
    });
    QObject::connect(backend.urls, &UrlHandler::urlReceived, session, &Session::completeSso);
}

void exposeToQml(QQmlContext *context, const Backend &backend)
{
    context->setContextProperty(QStringLiteral("session"), backend.session);
    context->setContextProperty(QStringLiteral("teamsModel"), backend.teams);
    context->setContextProperty(QStringLiteral("channelsModel"), backend.channels);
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
    Session session(&api);
    TeamsModel teams(&api);
    ChannelsModel channels(&api);
    UrlHandler urls;
    const Backend backend{&session, &teams, &channels, &urls};
    connectBackend(backend);

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    exposeToQml(view->rootContext(), backend);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    urls.registerOnSessionBus();

    return app->exec();
}
