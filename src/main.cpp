// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include "auth/NextcloudAccount.h"
#include "auth/Session.h"
#include "core/CompletionWord.h"
#include "core/EmojiData.h"
#include "core/RichTextHelper.h"
#include "models/AccountsModel.h"
#include "models/AgentChat.h"
#include "models/AgentsModel.h"
#include "models/AttachmentQueue.h"
#include "models/ChannelConversion.h"
#include "models/ChannelFilesModel.h"
#include "models/ChannelInfo.h"
#include "models/CustomStatus.h"
#include "models/ChannelMembersModel.h"
#include "models/ChannelsModel.h"
#include "models/DocumentView.h"
#include "models/EmojiModel.h"
#include "models/FileDownloads.h"
#include "models/LatestMention.h"
#include "models/MyProfile.h"
#include "models/NextcloudCalendars.h"
#include "models/NextcloudFilesModel.h"
#include "models/NextcloudShare.h"
#include "models/PostsModel.h"
#include "models/SavedMessagesModel.h"
#include "models/SearchModel.h"
#include "sync/Integrations.h"
#include "models/SkillsModel.h"
#include "models/PeopleSearch.h"
#include "models/ChannelDirectory.h"
#include "models/ReactionsModel.h"
#include "models/UserProfile.h"
#include "models/SuggestionsModel.h"
#include "models/TeamsModel.h"
#include "models/UnifiedUnreadsModel.h"
#include "network/ApiClient.h"
#include "network/AuthorizedNetworkFactory.h"
#include "network/EmojiCache.h"
#include "network/NextcloudClient.h"
#include "network/UserDirectory.h"
#include "platform/AppLock.h"
#include "platform/AppSettings.h"
#include "platform/CameraLauncher.h"
#include "platform/FreezeWatcher.h"
#include "platform/UrlHandler.h"
#include "sync/AgentAnswers.h"
#include "sync/CategorySync.h"
#include "sync/DraftSync.h"
#include "sync/MeetingStatus.h"
#include "sync/NextcloudStatus.h"
#include "sync/Notifications.h"
#include "sync/SavedPosts.h"
#include "sync/ScheduledPosts.h"
#include "sync/ServerFeatures.h"
#include "sync/Rewriter.h"
#include "sync/ChatStarter.h"
#include "sync/CommandRunner.h"
#include "sync/ChannelActions.h"
#include "sync/ServerStatuses.h"
#include "sync/Summaries.h"
#include "sync/TypingWatcher.h"
#include "sync/UserStatuses.h"
#include "sync/CallsWatcher.h"
#include "platform/CallMeter.h"
#include "platform/Ringer.h"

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
    DraftSync *drafts;
    CategorySync *categories;
    SavedPosts *savedPosts;
    SavedMessagesModel *savedMessages;
    ServerStatuses *serverStatuses;
    NextcloudFilesModel *nextcloudFiles;
    NextcloudShare *nextcloudShare;
    FileDownloads *downloads;
    DocumentView *document;
    ScheduledPosts *scheduledPosts;
    ServerFeatures *features;
    PostsModel *threadPosts; // the thread open on top of the chat
    AttachmentQueue *threadAttachments;
    Notifications *notifications;
    SuggestionsModel *suggestions;
    AgentsModel *agents;
    AgentAnswers *agentAnswers;
    PostsModel *agentPosts; // the conversation with an agent
    AgentChat *agentChat;
    SkillsModel *skills;
    Summaries *summaries;
    Rewriter *rewriter;
    PeopleSearch *people;
    ChatStarter *chatStarter;
    ChannelDirectory *directory;
    ChannelActions *channelActions;
    UserProfile *userProfile;
    CommandRunner *commandRunner;
    AppLock *appLock;
    ReactionsModel *reactions;
    SearchModel *search;
    Integrations *integrations;
    UserStatuses *statuses;
    CallsWatcher *calls;

    QVector<PostsModel *> chatPosts() const { return {posts, threadPosts}; }
    QVector<PostsModel *> allPosts() const { return {posts, threadPosts, agentPosts}; }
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

// Logging out of Nextcloud turns off what is set from it (Settings turns it
// on after a login).
void followNextcloudLogin(const Backend &backend)
{
    QObject::connect(backend.nextcloud, &NextcloudAccount::loginFinished, backend.nextcloud,
                     [backend]() {
                         backend.nextcloudStatus->forget();
                         backend.meetingStatus->forget();
                         backend.nextcloudFiles->clear();
                     });
    QObject::connect(backend.nextcloud, &NextcloudAccount::loggedOut, backend.nextcloud,
                     [backend]() {
                         backend.nextcloudStatus->forget();
                         backend.meetingStatus->forget();
                         backend.settings->setNextcloudStatus(false);
                         backend.settings->setMeetingStatus(false);
                         backend.settings->forgetNextcloudFiles();
                         backend.nextcloudFiles->clear();
                         backend.calendars->clear();
                     });
}

// Another server: one that was just logged in to gets the status at once.
void recheckNextcloud(const Backend &backend)
{
    if (backend.settings->nextcloudStatus())
        backend.nextcloudStatus->recheck();
    if (backend.settings->meetingStatus())
        backend.meetingStatus->recheck();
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
    QObject::connect(backend.session, &Session::accountChanged, backend.nextcloud,
                     [backend]() { recheckNextcloud(backend); });
}

// A new login (or a logout) starts everything afresh for the new user.
void resetForUser(const Backend &backend)
{
    const QString userId = backend.session->userId();
    backend.users->clear();
    backend.categories->reset();
    backend.teams->clear();
    backend.channels->clear();
    backend.channels->setUserId(userId);
    for (PostsModel *posts : backend.allPosts()) {
        posts->clear();
        posts->setUserId(userId);
    }
    backend.agentAnswers->clear();
    backend.agentChat->setUserId(userId);
    backend.agents->setUserId(userId);
    backend.skills->setUserId(userId);
    backend.summaries->clear();
    backend.rewriter->cancel();
    backend.people->setUserId(userId);
    backend.chatStarter->setUserId(userId);
    backend.commandRunner->setUserId(userId);
    backend.directory->clear();
    backend.channelActions->setUserId(userId);
    backend.userProfile->setUserId(userId);
    backend.reactions->clear();
    backend.attachments->clear();
    backend.threadAttachments->clear();
    backend.channelInfo->clear();
    backend.members->clear();
    backend.suggestions->clear();
    backend.files->clear();
    backend.conversion->clear();
    backend.typing->stop();
    backend.typing->setUserId(userId);
    backend.statuses->clear();
    backend.calls->setUserId(userId);
    backend.calls->restart();
    backend.channelInfo->setUserId(userId);
    backend.profile->clear();
    backend.profile->setUserId(userId);
    backend.customStatus->reset();
    backend.drafts->setUserId(userId);
    backend.savedPosts->setUserId(userId);
    backend.features->setUserId(userId);
    backend.scheduledPosts->setUserId(userId);
    backend.savedMessages->setUserId(userId);
    backend.search->setUserId(userId);
    backend.integrations->setUserId(userId);
    backend.settings->setActiveServer(backend.accounts->activeId());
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

// A sent or scheduled message, or a command that has run, is no longer a
// draft; the open chat's connection tells about drafts from other devices.
void followDrafts(const Backend &backend)
{
    for (PostsModel *posts : backend.chatPosts())
        QObject::connect(posts, &PostsModel::posted, backend.drafts, &DraftSync::discard);
    QObject::connect(backend.scheduledPosts, &ScheduledPosts::accepted, backend.drafts,
                     &DraftSync::discard);
    QObject::connect(backend.commandRunner, &CommandRunner::done, backend.drafts,
                     [drafts = backend.drafts](const QString &, const QString &channelId,
                                               const QString &rootId) {
                         drafts->discard(channelId, rootId);
                     });
    QObject::connect(backend.typing, &TypingWatcher::draftEvent, backend.drafts,
                     &DraftSync::takeEvent);
}

// The open chat's connection brings its messages; once it is there (again),
// what came before that is fetched.
void followMessages(const Backend &backend)
{
    for (PostsModel *posts : backend.allPosts()) {
        QObject::connect(backend.typing, &TypingWatcher::postEvent, posts,
                         &PostsModel::takeEvent);
        QObject::connect(backend.typing, &TypingWatcher::reactionEvent, posts,
                         &PostsModel::takeReaction);
        QObject::connect(backend.typing, &TypingWatcher::connected, posts, &PostsModel::catchUp);
    }
    QObject::connect(backend.typing, &TypingWatcher::dialogRequested, backend.integrations,
                     &Integrations::openDialog);
}

// What an agent writes comes over the open chat's connection too.
void followAgents(const Backend &backend)
{
    QObject::connect(backend.typing, &TypingWatcher::agentEvent, backend.agentAnswers,
                     &AgentAnswers::takeEvent);
    QObject::connect(backend.typing, &TypingWatcher::postEvent, backend.agentAnswers,
                     &AgentAnswers::takePost);
    QObject::connect(backend.typing, &TypingWatcher::connected, backend.agentAnswers,
                     &AgentAnswers::reconnected);
    QObject::connect(backend.typing, &TypingWatcher::connected, backend.agentChat,
                     &AgentChat::checkAnswer);
}

// What the message menu changes shows in the lists behind the chat.
void followMessageActions(const Backend &backend)
{
    for (PostsModel *posts : backend.allPosts()) {
        QObject::connect(posts, &PostsModel::markedUnread, backend.channels,
                         &ChannelsModel::refreshAgain);
        QObject::connect(posts, &PostsModel::edited, backend.savedMessages,
                         &SavedMessagesModel::update);
        QObject::connect(posts, &PostsModel::removed, backend.savedMessages,
                         &SavedMessagesModel::update);
    }
    QObject::connect(backend.savedPosts, &SavedPosts::saved, backend.savedMessages,
                     &SavedMessagesModel::add);
    QObject::connect(backend.savedPosts, &SavedPosts::removed, backend.savedMessages,
                     &SavedMessagesModel::remove);
}

// A forgotten app lock PIN: out of every server and Nextcloud, as the PIN
// guarded those logins.
void followAppLock(const Backend &backend)
{
    QObject::connect(backend.appLock, &AppLock::pinForgotten, backend.session,
                     &Session::logoutAll);
    QObject::connect(backend.appLock, &AppLock::pinForgotten, backend.nextcloud,
                     &NextcloudAccount::logout);
}

void connectBackend(const Backend &backend)
{
    QObject::connect(backend.session, &Session::accountChanged, backend.session,
                     [backend]() { resetForUser(backend); });
    QObject::connect(backend.urls, &UrlHandler::urlReceived, backend.session,
                     &Session::completeSso);
    QObject::connect(backend.urls, &UrlHandler::answerCallRequested, backend.calls,
                     &CallsWatcher::answerCall);
    QObject::connect(backend.urls, &UrlHandler::declineCallRequested, backend.calls,
                     &CallsWatcher::declineCall);
    QObject::connect(backend.urls, &UrlHandler::messageRequested, backend.notifications,
                     &Notifications::open);
    forgetCoverOnLogout(backend);
    QObject::connect(backend.typing, &TypingWatcher::callsEvent, backend.calls,
                     &CallsWatcher::onEvent);
    // The user's own dot changes as soon as they pick a status.
    QObject::connect(backend.profile, &MyProfile::statusChanged, backend.statuses, [backend]() {
        backend.statuses->setStatus(backend.session->userId(), backend.profile->status());
    });
    followNextcloud(backend);
    followDrafts(backend);
    followMessageActions(backend);
    followMessages(backend);
    followAgents(backend);
    followAppLock(backend);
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
    context->setContextProperty(QStringLiteral("threadPosts"), backend.threadPosts);
    context->setContextProperty(QStringLiteral("threadAttachments"), backend.threadAttachments);
    context->setContextProperty(QStringLiteral("fileDownloads"), backend.downloads);
    context->setContextProperty(QStringLiteral("documentView"), backend.document);
    context->setContextProperty(QStringLiteral("channelInfo"), backend.channelInfo);
    context->setContextProperty(QStringLiteral("channelMembers"), backend.members);
    context->setContextProperty(QStringLiteral("channelFiles"), backend.files);
    context->setContextProperty(QStringLiteral("channelConversion"), backend.conversion);
    context->setContextProperty(QStringLiteral("myProfile"), backend.profile);
    context->setContextProperty(QStringLiteral("customStatus"), backend.customStatus);
    context->setContextProperty(QStringLiteral("nextcloud"), backend.nextcloud);
    context->setContextProperty(QStringLiteral("nextcloudStatus"), backend.nextcloudStatus);
    context->setContextProperty(QStringLiteral("nextcloudCalendars"), backend.calendars);
    context->setContextProperty(QStringLiteral("meetingStatus"), backend.meetingStatus);
    context->setContextProperty(QStringLiteral("serverStatuses"), backend.serverStatuses);
    context->setContextProperty(QStringLiteral("nextcloudFiles"), backend.nextcloudFiles);
    context->setContextProperty(QStringLiteral("nextcloudShare"), backend.nextcloudShare);
    context->setContextProperty(QStringLiteral("drafts"), backend.drafts);
    context->setContextProperty(QStringLiteral("chatCategories"), backend.categories);
    context->setContextProperty(QStringLiteral("scheduledPosts"), backend.scheduledPosts);
    context->setContextProperty(QStringLiteral("serverFeatures"), backend.features);
    context->setContextProperty(QStringLiteral("savedPosts"), backend.savedPosts);
    context->setContextProperty(QStringLiteral("savedMessages"), backend.savedMessages);
    context->setContextProperty(QStringLiteral("unifiedUnreads"), backend.unifiedUnreads);
    context->setContextProperty(QStringLiteral("latestMention"), backend.mention);
    context->setContextProperty(QStringLiteral("latestAllMention"), backend.allMention);
    context->setContextProperty(QStringLiteral("latestKeywordMention"), backend.keywordMention);
    context->setContextProperty(QStringLiteral("settings"), backend.settings);
    context->setContextProperty(QStringLiteral("notifications"), backend.notifications);
    context->setContextProperty(QStringLiteral("cameraLauncher"), backend.camera);
    context->setContextProperty(QStringLiteral("emojiModel"), backend.emoji);
    context->setContextProperty(QStringLiteral("suggestions"), backend.suggestions);
    context->setContextProperty(QStringLiteral("agentsModel"), backend.agents);
    context->setContextProperty(QStringLiteral("agentAnswers"), backend.agentAnswers);
    context->setContextProperty(QStringLiteral("agentPosts"), backend.agentPosts);
    context->setContextProperty(QStringLiteral("agentChat"), backend.agentChat);
    context->setContextProperty(QStringLiteral("skills"), backend.skills);
    context->setContextProperty(QStringLiteral("summaries"), backend.summaries);
    context->setContextProperty(QStringLiteral("rewriter"), backend.rewriter);
    context->setContextProperty(QStringLiteral("peopleSearch"), backend.people);
    context->setContextProperty(QStringLiteral("chatStarter"), backend.chatStarter);
    context->setContextProperty(QStringLiteral("commandRunner"), backend.commandRunner);
    context->setContextProperty(QStringLiteral("appLock"), backend.appLock);
    context->setContextProperty(QStringLiteral("channelDirectory"), backend.directory);
    context->setContextProperty(QStringLiteral("channelActions"), backend.channelActions);
    context->setContextProperty(QStringLiteral("userProfile"), backend.userProfile);
    context->setContextProperty(QStringLiteral("reactionsModel"), backend.reactions);
    context->setContextProperty(QStringLiteral("messageSearch"), backend.search);
    context->setContextProperty(QStringLiteral("integrations"), backend.integrations);
    context->setContextProperty(QStringLiteral("typingWatcher"), backend.typing);
    context->setContextProperty(QStringLiteral("userStatuses"), backend.statuses);
    context->setContextProperty(QStringLiteral("calls"), backend.calls);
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

    FreezeWatcher freezes(FreezeWatcher::defaultLogPath());
    freezes.start();
    ApiClient api;
    AuthorizedNetworkFactory networkFactory; // must outlive the view's engine
    shareCredentials(&api, &networkFactory);
    AccountsModel accounts;
    Session session(&api, &accounts);
    TeamsModel teams(&api);
    UserDirectory users(&api);
    DraftSync drafts(&api);
    CategorySync categories(&api);
    ServerFeatures features(&api);
    ScheduledPosts scheduledPosts(&api, &features);
    ChannelsModel channels(&api, &users, &drafts, &categories, &scheduledPosts);
    PostsModel posts(&api, &users);
    SavedPosts savedPosts(&api);
    SavedMessagesModel savedMessages(&api, &users);
    AttachmentQueue attachments(&api);
    PostsModel threadPosts(&api, &users);
    AttachmentQueue threadAttachments(&api);
    FileDownloads downloads(&api);
    DocumentView document(&api, SailfishApp::pathTo(QStringLiteral("pdf")).toLocalFile());
    ChannelInfo channelInfo(&api, &users);
    ChannelMembersModel members(&api, &users);
    ChannelFilesModel files(&api, &users);
    ChannelConversion conversion(&api);
    MyProfile profile(&api, &users);
    CustomStatus customStatus(&api);
    NextcloudClient nextcloudClient;
    NextcloudAccount nextcloud(&nextcloudClient);
    ServerStatuses serverStatuses(&accounts, &api, &customStatus);
    NextcloudStatus nextcloudStatus(&nextcloudClient, &nextcloud, &serverStatuses);
    NextcloudCalendars calendars(&nextcloudClient, &nextcloud);
    MeetingStatus meetingStatus(&nextcloudClient, &nextcloud, &calendars, &serverStatuses);
    NextcloudFilesModel nextcloudFiles(&nextcloudClient, &nextcloud);
    NextcloudShare nextcloudShare(&nextcloudClient, &nextcloud);
    UnifiedUnreadsModel unifiedUnreads(&accounts);
    LatestMention mention(LatestMention::Personal, &accounts);
    LatestMention allMention(LatestMention::Everyone, &accounts);
    LatestMention keywordMention(LatestMention::Keywords, &accounts);
    AppSettings settings;
    Notifications notifications(&accounts, &settings);
    CameraLauncher camera;
    EmojiData::instance().load(SailfishApp::pathTo(QStringLiteral("emoji/emoji.json")).toLocalFile());
    EmojiData::instance().setCacheFolder(EmojiCache::folder());
    EmojiModel emoji;
    AgentsModel agents(&api);
    SuggestionsModel suggestions(&api, &users, &emoji, &agents);
    AgentAnswers agentAnswers(&api);
    PostsModel agentPosts(&api, &users);
    AgentChat agentChat(&api, &agents, &agentPosts, &agentAnswers);
    SkillsModel skills(&api);
    Summaries summaries(&api, &agents);
    Rewriter rewriter(&api, &agents);
    PeopleSearch people(&api, &users);
    ChatStarter chatStarter(&api, &users);
    ChannelDirectory directory(&api);
    ChannelActions channelActions(&api);
    UserProfile userProfile(&api, &users);
    ReactionsModel reactions(&api, &users);
    SearchModel search(&api, &users);
    Integrations integrations(&api);
    UserStatuses statuses(&api);
    CallsWatcher calls(&api, &users);
    calls.setPageFolder(SailfishApp::pathTo(QStringLiteral("calls")).toLocalFile());
    CommandRunner commandRunner(&api);
    AppLock appLock;
    EmojiCache emojiCache;
    followServerForEmoji(&api, &session, &emoji, &emojiCache);
    QObject::connect(&emojiCache, &EmojiCache::finished, &customStatus,
                     &CustomStatus::refreshImages);
    TypingWatcher typing(&api, &users);
    UrlHandler urls;
    const Backend backend{&accounts,     &session,        &teams,      &channels,
                          &posts,        &attachments,    &channelInfo, &members,
                          &files,        &conversion,     &profile,    &customStatus,
                          &users,          &unifiedUnreads, &mention,
                          &allMention,   &keywordMention, &settings,   &camera,
                          &emoji,        &typing,         &urls,       &nextcloud,
                          &nextcloudStatus, &calendars,   &meetingStatus, &drafts,
                          &categories,   &savedPosts,     &savedMessages, &serverStatuses,
                          &nextcloudFiles, &nextcloudShare, &downloads,
                          &document,     &scheduledPosts, &features,
                          &threadPosts,  &threadAttachments, &notifications,
                          &suggestions,  &agents,         &agentAnswers, &agentPosts,
                          &agentChat,    &skills,         &summaries,      &rewriter,
                          &people,       &chatStarter,    &directory,     &channelActions,
                          &userProfile,  &commandRunner,  &appLock,     &reactions,
                          &search,       &integrations,   &statuses,     &calls};
    connectBackend(backend);

    qmlRegisterType<CompletionWord>("FjordTalk", 1, 0, "CompletionWord");
    qmlRegisterType<RichTextHelper>("FjordTalk", 1, 0, "RichTextHelper");
    qmlRegisterType<CallMeter>("FjordTalk", 1, 0, "CallMeter");
    qmlRegisterType<Ringer>("FjordTalk", 1, 0, "Ringer");
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->engine()->setNetworkAccessManagerFactory(&networkFactory);
    exposeToQml(view->rootContext(), backend);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();
    urls.registerOnSessionBus();

    return app->exec();
}
