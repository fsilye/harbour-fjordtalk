// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include "auth/NextcloudAccount.h"
#include "auth/Session.h"
#include "core/EmojiData.h"
#include "core/RichTextHelper.h"
#include "models/AccountsModel.h"
#include "models/AttachmentQueue.h"
#include "models/ChannelConversion.h"
#include "models/ChannelFilesModel.h"
#include "models/ChannelInfo.h"
#include "models/CustomStatus.h"
#include "models/ChannelMembersModel.h"
#include "models/ChannelsModel.h"
#include "models/EmojiModel.h"
#include "models/LatestMention.h"
#include "models/MyProfile.h"
#include "models/NextcloudCalendars.h"
#include "models/PostsModel.h"
#include "models/TeamsModel.h"
#include "models/UnifiedUnreadsModel.h"
#include "network/ApiClient.h"
#include "network/AuthorizedNetworkFactory.h"
#include "network/EmojiCache.h"
#include "network/NextcloudClient.h"
#include "network/UserDirectory.h"
#include "platform/AppSettings.h"
#include "platform/CameraLauncher.h"
#include "platform/GeoFence.h"
#include "platform/UrlHandler.h"
#include "sync/MeetingStatus.h"
#include "sync/NextcloudStatus.h"
#include "sync/TypingWatcher.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <qqml.h>
#include <QQuickView>
#include <QScopedPointer>
#include <QSortFilterProxyModel>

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
    ChannelMembersModel *members;
    ChannelFilesModel *files;
    ChannelConversion *conversion;
    MyProfile *profile;
    CustomStatus *customStatus;
    GeoFence *geoFence;
    UserDirectory *users;
    UnifiedUnreadsModel *unifiedUnreads;
    LatestMention *mention;
    LatestMention *allMention;
    LatestMention *keywordMention;
    AppSettings *settings;
    CameraLauncher *camera;
    EmojiModel *emoji;
    TypingWatcher *typing;
    UrlHandler *urls;
    NextcloudAccount *nextcloud;
    NextcloudStatus *nextcloudStatus;
    NextcloudCalendars *calendars;
    MeetingStatus *meetingStatus;
};

// Logging out of a server can take away what the cover shows; the next
// reload fills it again from the servers still logged in to.
void forgetCoverOnLogout(const Backend &backend)
{
    QObject::connect(backend.session, &Session::accountChanged, backend.mention, [backend]() {
        backend.mention->clear();
        backend.allMention->clear();
        backend.keywordMention->clear();
    });
}

// Custom status by location (Settings): the work place is linked to In
// office, home to Home Office; elsewhere those are cleared. Turning it off
// clears them too.
void followLocation(const Backend &backend)
{
    QObject::connect(backend.geoFence, &GeoFence::located, backend.customStatus,
                     [backend](const QString &place) {
                         if (backend.settings->geoStatus() && backend.session->loggedIn())
                             backend.customStatus->applyLocation(place);
                     });
    // A place just pinned counts at once.
    QObject::connect(backend.geoFence, &GeoFence::placeSaved, backend.geoFence, [backend]() {
        if (backend.settings->geoStatus() && backend.session->loggedIn())
            backend.geoFence->check();
    });
    QObject::connect(backend.settings, &AppSettings::geoStatusChanged, backend.customStatus,
                     [backend]() {
                         if (!backend.settings->geoStatus() && backend.session->loggedIn())
                             backend.customStatus->applyLocation(QString());
                     });
}

// Logging out of Nextcloud turns off what is set from it (Settings turns it
// on after a login).
void followNextcloudLogin(const Backend &backend)
{
    QObject::connect(backend.nextcloud, &NextcloudAccount::loginFinished, backend.nextcloud,
                     [backend]() {
                         backend.nextcloudStatus->forget();
                         backend.meetingStatus->forget();
                     });
    QObject::connect(backend.nextcloud, &NextcloudAccount::loggedOut, backend.nextcloud,
                     [backend]() {
                         backend.nextcloudStatus->forget();
                         backend.meetingStatus->forget();
                         backend.settings->setNextcloudStatus(false);
                         backend.settings->setMeetingStatus(false);
                         backend.calendars->clear();
                     });
}

void checkNextcloud(const Backend &backend)
{
    if (!backend.session->loggedIn())
        return;
    if (backend.settings->nextcloudStatus())
        backend.nextcloudStatus->check();
    if (backend.settings->meetingStatus())
        backend.meetingStatus->check();
}

// Status from Nextcloud and In a meeting (Settings): turning one off takes
// back what it set.
void followNextcloud(const Backend &backend)
{
    followNextcloudLogin(backend);
    QObject::connect(backend.settings, &AppSettings::nextcloudStatusChanged,
                     backend.nextcloudStatus, [backend]() {
                         if (!backend.settings->nextcloudStatus())
                             backend.nextcloudStatus->release();
                     });
    QObject::connect(backend.settings, &AppSettings::meetingStatusChanged, backend.meetingStatus,
                     [backend]() {
                         if (!backend.settings->meetingStatus())
                             backend.meetingStatus->release();
                     });
    QObject::connect(backend.calendars, &NextcloudCalendars::chosenChanged, backend.meetingStatus,
                     [backend]() {
                         if (backend.settings->meetingStatus())
                             backend.meetingStatus->recheck();
                     });
    QObject::connect(backend.session, &Session::accountChanged, backend.nextcloud, [backend]() {
        backend.nextcloudStatus->setUserId(backend.session->userId());
        backend.meetingStatus->setUserId(backend.session->userId());
        checkNextcloud(backend);
    });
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
    backend.members->clear();
    backend.files->clear();
    backend.conversion->clear();
    backend.typing->stop();
    backend.typing->setUserId(userId);
    backend.channelInfo->setUserId(userId);
    backend.profile->clear();
    backend.profile->setUserId(userId);
    backend.customStatus->reset();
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
    forgetCoverOnLogout(backend);
    followLocation(backend);
    followNextcloud(backend);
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
    context->setContextProperty(QStringLiteral("channelMembers"), backend.members);
    context->setContextProperty(QStringLiteral("channelFiles"), backend.files);
    context->setContextProperty(QStringLiteral("channelConversion"), backend.conversion);
    context->setContextProperty(QStringLiteral("myProfile"), backend.profile);
    context->setContextProperty(QStringLiteral("customStatus"), backend.customStatus);
    context->setContextProperty(QStringLiteral("geoFence"), backend.geoFence);
    context->setContextProperty(QStringLiteral("nextcloud"), backend.nextcloud);
    context->setContextProperty(QStringLiteral("nextcloudStatus"), backend.nextcloudStatus);
    context->setContextProperty(QStringLiteral("nextcloudCalendars"), backend.calendars);
    context->setContextProperty(QStringLiteral("meetingStatus"), backend.meetingStatus);
    context->setContextProperty(QStringLiteral("unifiedUnreads"), backend.unifiedUnreads);
    context->setContextProperty(QStringLiteral("latestMention"), backend.mention);
    context->setContextProperty(QStringLiteral("latestAllMention"), backend.allMention);
    context->setContextProperty(QStringLiteral("latestKeywordMention"), backend.keywordMention);
    context->setContextProperty(QStringLiteral("settings"), backend.settings);
    context->setContextProperty(QStringLiteral("cameraLauncher"), backend.camera);
    context->setContextProperty(QStringLiteral("emojiModel"), backend.emoji);
    context->setContextProperty(QStringLiteral("typingWatcher"), backend.typing);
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
    ChannelMembersModel members(&api, &users);
    ChannelFilesModel files(&api, &users);
    ChannelConversion conversion(&api);
    MyProfile profile(&api, &users);
    CustomStatus customStatus(&api);
    GeoFence geoFence;
    NextcloudClient nextcloudClient;
    NextcloudAccount nextcloud(&nextcloudClient);
    NextcloudStatus nextcloudStatus(&api, &nextcloudClient, &nextcloud, &customStatus);
    NextcloudCalendars calendars(&nextcloudClient, &nextcloud);
    MeetingStatus meetingStatus(&nextcloudClient, &nextcloud, &calendars, &customStatus);
    UnifiedUnreadsModel unifiedUnreads(&accounts);
    LatestMention mention(LatestMention::Personal, &accounts);
    LatestMention allMention(LatestMention::Everyone, &accounts);
    LatestMention keywordMention(LatestMention::Keywords, &accounts);
    AppSettings settings;
    CameraLauncher camera;
    EmojiData::instance().load(SailfishApp::pathTo(QStringLiteral("emoji/emoji.json")).toLocalFile());
    EmojiData::instance().setCacheFolder(EmojiCache::folder());
    EmojiModel emoji;
    EmojiCache emojiCache;
    followServerForEmoji(&api, &session, &emoji, &emojiCache);
    QObject::connect(&emojiCache, &EmojiCache::finished, &customStatus,
                     &CustomStatus::refreshImages);
    TypingWatcher typing(&api, &users);
    UrlHandler urls;
    const Backend backend{&accounts,     &session,        &teams,      &channels,
                          &posts,        &attachments,    &channelInfo, &members,
                          &files,        &conversion,     &profile,    &customStatus,
                          &geoFence,     &users,          &unifiedUnreads, &mention,
                          &allMention,   &keywordMention, &settings,   &camera,
                          &emoji,        &typing,         &urls,       &nextcloud,
                          &nextcloudStatus, &calendars,   &meetingStatus};
    connectBackend(backend);

    qmlRegisterType<RichTextHelper>("FjordTalk", 1, 0, "RichTextHelper");
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->engine()->setNetworkAccessManagerFactory(&networkFactory);
    exposeToQml(view->rootContext(), backend);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    urls.registerOnSessionBus();

    return app->exec();
}
