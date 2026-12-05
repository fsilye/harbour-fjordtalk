// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include "auth/Session.h"
#include "core/EmojiData.h"
#include "core/RichTextHelper.h"
#include "models/AccountsModel.h"
#include "models/AttachmentQueue.h"
#include "models/ChannelInfo.h"
#include "models/ChannelsModel.h"
#include "models/EmojiModel.h"
#include "models/PostsModel.h"
#include "models/TeamsModel.h"
#include "models/UnifiedUnreadsModel.h"
#include "network/ApiClient.h"
#include "network/AuthorizedNetworkFactory.h"
#include "network/EmojiCache.h"
#include "network/UserDirectory.h"
#include "platform/AppSettings.h"
#include "platform/CameraLauncher.h"
#include "platform/UrlHandler.h"
#include "sync/ServerSync.h"
#include "sync/SyncService.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <qqml.h>
#include <QQuickView>
#include <QScopedPointer>
#include <QSortFilterProxyModel>
#include <QTimer>

#include <sailfishapp.h>

namespace {

QString activeServer(ApiClient *api)
{
    return api->server().isValid() ? api->server().toString(QUrl::FullyEncoded) : QString();
}

struct Backend
{
    AccountsModel *accounts;
    Session *session;
    TeamsModel *teams;
    ChannelsModel *channels;
    PostsModel *posts;
    AttachmentQueue *attachments;
    ChannelInfo *channelInfo;
    UserDirectory *users;
    UnifiedUnreadsModel *unifiedUnreads;
    AppSettings *settings;
    CameraLauncher *camera;
    EmojiModel *emoji;
    SyncService *sync;
    UrlHandler *urls;
};

// The live unread counts of the active server's chats go to the chat list.
void pushCounts(const Backend &backend)
{
    const ServerSync *server = backend.sync->server(backend.accounts->activeId());
    if (server)
        backend.channels->applyCounts(server->unreadByChannel(), server->mentionsByChannel());
}

// Live events of the active account go to the open chat and the chat list.
void routeEvent(const Backend &backend, const QString &type, const QJsonObject &data)
{
    const QJsonObject post = data.value(QStringLiteral("post")).toObject();
    const QJsonObject reaction = data.value(QStringLiteral("reaction")).toObject();
    if (type == QLatin1String("posted")) {
        backend.posts->applyPosted(post);
        backend.channels->notePosted(post.value(QStringLiteral("channel_id")).toString(),
                                     data.value(QStringLiteral("team_id")).toString(),
                                     qint64(post.value(QStringLiteral("create_at")).toDouble()));
    } else if (type == QLatin1String("post_edited")) {
        backend.posts->applyEdited(post);
    } else if (type == QLatin1String("post_deleted")) {
        backend.posts->applyDeleted(post);
    } else if (type == QLatin1String("typing")) {
        backend.posts->applyTyping(data.value(QStringLiteral("channel_id")).toString(),
                                   data.value(QStringLiteral("user_id")).toString());
    } else if (type == QLatin1String("reaction_added")
               || type == QLatin1String("reaction_removed")) {
        backend.posts->applyReaction(reaction, type == QLatin1String("reaction_added"));
    }
}

void connectSync(const Backend &backend)
{
    QObject::connect(backend.sync, &SyncService::eventReceived, backend.sync,
                     [backend](const QString &accountId, const QString &type,
                               const QJsonObject &data) {
                         if (accountId == backend.accounts->activeId())
                             routeEvent(backend, type, data);
                     });
    QObject::connect(backend.sync, &SyncService::serverCountsChanged, backend.sync,
                     [backend](const QString &accountId) {
                         if (accountId == backend.accounts->activeId())
                             pushCounts(backend);
                     });
    QObject::connect(backend.channels, &ChannelsModel::loaded, backend.sync,
                     [backend]() { pushCounts(backend); });
}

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
    backend.attachments->clear();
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

// Emoji pictures come from the active server (/static/emoji/...); the
// cache copies the missing ones to the phone and the picker then shows the
// local files.
void followServerForEmoji(ApiClient *api, Session *session, EmojiModel *emoji,
                          EmojiCache *cache)
{
    QObject::connect(session, &Session::accountChanged, emoji, [api, emoji, cache]() {
        const QString server = activeServer(api);
        EmojiData::instance().setServer(server);
        emoji->refreshImages();
        cache->start(server);
    });
    QObject::connect(cache, &EmojiCache::finished, emoji, &EmojiModel::refreshImages);
}

void connectBackend(const Backend &backend)
{
    QObject::connect(backend.session, &Session::accountChanged, backend.session,
                     [backend]() { resetForUser(backend); });
    QObject::connect(backend.urls, &UrlHandler::urlReceived, backend.session,
                     &Session::completeSso);
}

// The accounts with loggedIn == loggedIn, for one of the server lists.
QSortFilterProxyModel *accountsFilter(AccountsModel *accounts, bool loggedIn)
{
    auto *filter = new QSortFilterProxyModel(accounts);
    filter->setSourceModel(accounts);
    filter->setFilterRole(AccountsModel::LoggedInRole);
    filter->setFilterFixedString(loggedIn ? QStringLiteral("true") : QStringLiteral("false"));
    filter->setDynamicSortFilter(true);
    return filter;
}

void exposeToQml(QQmlContext *context, const Backend &backend)
{
    context->setContextProperty(QStringLiteral("accounts"), backend.accounts);
    context->setContextProperty(QStringLiteral("loggedInServers"),
                                accountsFilter(backend.accounts, true));
    context->setContextProperty(QStringLiteral("savedServers"),
                                accountsFilter(backend.accounts, false));
    context->setContextProperty(QStringLiteral("session"), backend.session);
    context->setContextProperty(QStringLiteral("teamsModel"), backend.teams);
    context->setContextProperty(QStringLiteral("channelsModel"), backend.channels);
    context->setContextProperty(QStringLiteral("postsModel"), backend.posts);
    context->setContextProperty(QStringLiteral("attachments"), backend.attachments);
    context->setContextProperty(QStringLiteral("channelInfo"), backend.channelInfo);
    context->setContextProperty(QStringLiteral("unifiedUnreads"), backend.unifiedUnreads);
    context->setContextProperty(QStringLiteral("settings"), backend.settings);
    context->setContextProperty(QStringLiteral("cameraLauncher"), backend.camera);
    context->setContextProperty(QStringLiteral("emojiModel"), backend.emoji);
    context->setContextProperty(QStringLiteral("syncService"), backend.sync);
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
    AccountsModel accounts;
    Session session(&api, &accounts);
    TeamsModel teams(&api);
    UserDirectory users(&api);
    ChannelsModel channels(&api, &users);
    PostsModel posts(&api, &users);
    AttachmentQueue attachments(&api);
    ChannelInfo channelInfo(&api, &users);
    UnifiedUnreadsModel unifiedUnreads(&accounts);
    AppSettings settings;
    CameraLauncher camera;
    EmojiData::instance().load(SailfishApp::pathTo(QStringLiteral("emoji/emoji.json")).toLocalFile());
    EmojiData::instance().setCacheFolder(EmojiCache::folder());
    EmojiModel emoji;
    EmojiCache emojiCache;
    followServerForEmoji(&api, &session, &emoji, &emojiCache);
    SyncService sync(&accounts);
    UrlHandler urls;
    const Backend backend{&accounts, &session, &teams, &channels, &posts, &attachments,
                          &channelInfo, &users, &unifiedUnreads, &settings, &camera, &emoji,
                          &sync, &urls};
    connectBackend(backend);
    connectSync(backend);
    // Connect to every logged-in server once the event loop runs.
    QTimer::singleShot(0, &sync, &SyncService::followAccounts);

    qmlRegisterType<RichTextHelper>("FjordTalk", 1, 0, "RichTextHelper");
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->engine()->setNetworkAccessManagerFactory(&networkFactory);
    exposeToQml(view->rootContext(), backend);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    urls.registerOnSessionBus();

    return app->exec();
}
