// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include "auth/Session.h"
#include "models/TeamsModel.h"
#include "network/ApiClient.h"
#include "platform/UrlHandler.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>

#include <sailfishapp.h>

namespace {

void exposeToQml(QQmlContext *context, Session *session, TeamsModel *teams, UrlHandler *urls)
{
    context->setContextProperty(QStringLiteral("session"), session);
    context->setContextProperty(QStringLiteral("teamsModel"), teams);
    context->setContextProperty(QStringLiteral("urlHandler"), urls);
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
    UrlHandler urls;
    QObject::connect(&session, &Session::loggedInChanged, &teams, &TeamsModel::clear);
    QObject::connect(&urls, &UrlHandler::urlReceived, &session, &Session::completeSso);

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    exposeToQml(view->rootContext(), &session, &teams, &urls);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    urls.registerOnSessionBus();

    return app->exec();
}
