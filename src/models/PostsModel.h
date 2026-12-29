// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_POSTSMODEL_H
#define FJORDTALK_POSTSMODEL_H

#include "core/Post.h"

#include <QAbstractListModel>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The latest messages of one channel, newest first (row 0) - show it in a
// ListView with verticalLayoutDirection: ListView.BottomToTop. send() posts
// a new message and adds it at the bottom.
//
// Live: takeEvent() gets what happens on the server while the chat is open
// (TypingWatcher), and catchUp() fetches what was missed without a
// connection. Both may tell about the same message, which is added once.
// New messages, edits and deletions follow Mattermost Mobile
// (app/actions/websocket/posts.ts, Copyright (c) 2015-present Mattermost,
// Inc., Apache-2.0).
//
// load() can bring one message into view (focusPostId, e.g. a mention
// opened from the cover): when it is older than the latest PageSize, all
// messages since it are loaded instead (?since=). The server sends at most
// 1000 of them; a message still not among them is loaded with those around
// it, and "excerpt" tells that the latest messages are missing.
// focusFound(row) then tells the page where the message is.
//
// loadOlder() adds the PageSize messages before the oldest one, as long as
// hasOlder says there may be some.
//
// loadThread() shows one thread instead: its first message and all replies.
// The app has a model of its own for it (QML: "threadPosts"), as the chat
// stays open behind the thread.
//
// edit(), remove() and markUnread() are for the message menu. They also
// work for a chat the user has left meanwhile; actionFailed() tells why
// the server refused.
//
// For chat bubbles, consecutive messages by the same user on the same day,
// at most GroupGapMinutes apart, form a group: "groupStart" is its oldest
// message (shows the name), "groupEnd" its newest (shows the picture).
// "dayStart" marks the first message of a day (shows a date separator).
class PostsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY sendingChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(bool excerpt READ excerpt NOTIFY excerptChanged)
    Q_PROPERTY(bool hasOlder READ hasOlder NOTIFY olderChanged)
    Q_PROPERTY(bool loadingOlder READ loadingOlder NOTIFY olderChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        AuthorRole,
        HtmlRole,
        CreatedAtRole,
        OwnRole,
        SystemRole,
        AvatarUrlRole,
        DayStartRole,
        GroupStartRole,
        GroupEndRole,
        FilesRole,
        RootIdRole,
        ReplyToRole,
        SnippetRole,
        ReactionsRole,
        MessageRole, // the message as written (Markdown)
        EditedRole,
        PriorityRole,
        ReplyCountRole, // of a thread's first message
        AgentRole,      // an AI agent's answer, see AgentAnswers
        AskedRole,      // an agent's answer that the user asked for
        RegenerableRole,
        ReminderRole,   // {agent, agentName, targetId} or empty, see AgentReminder
        AuthorIdRole,   // the author's user id
        MessageAttachmentsRole, // from integrations: see MessageAttachment::toVariant
        CallRole,       // a Calls post: see Post::call
    };

    static constexpr int GroupGapMinutes = 10;

    PostsModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    bool sending() const;
    QString errorText() const;
    bool excerpt() const;
    bool hasOlder() const;
    bool loadingOlder() const;

    // Whose messages are "own" (shown highlighted).
    void setUserId(const QString &userId);

    // focusAt: the focused message's time, ms since the epoch (a double
    // for QML).
    Q_INVOKABLE void load(const QString &channelId, const QString &focusPostId = QString(),
                          double focusAt = 0);
    Q_INVOKABLE void loadThread(const QString &channelId, const QString &rootId,
                                const QString &focusPostId = QString());
    // An empty thread, which the next message starts (threadStarted()).
    void startThread(const QString &channelId);
    // The newest message, or one without an id.
    Post latest() const;
    // The same chat or thread again, from its latest messages.
    Q_INVOKABLE void reload();
    Q_INVOKABLE void loadOlder();
    // Posts the message with the already uploaded files (see
    // AttachmentQueue); either may be empty, not both.
    // rootId: the post this replies to in a thread (its thread's first post).
    // priority: see PostPriority; the server takes none in threads.
    Q_INVOKABLE void send(const QString &message, const QStringList &fileIds = QStringList(),
                          const QString &rootId = QString(),
                          const QString &priority = QString());
    // The user's reaction with this emoji (short name) on the post: added
    // when missing; toggleReaction also takes it away when there.
    Q_INVOKABLE void addReaction(const QString &postId, const QString &emojiName);
    Q_INVOKABLE void toggleReaction(const QString &postId, const QString &emojiName);
    // Who reacted with what on the post: [{ emojiName, userId }], oldest
    // first (ReactionsModel::load); empty for a post that is not loaded.
    Q_INVOKABLE QVariantList reactionUsers(const QString &postId) const;
    // The message's permanent link, as Mattermost's "Copy Link":
    // <server>/_redirect/pl/<postId>, which the server sends on to the
    // message's team and channel.
    Q_INVOKABLE QString permalink(const QString &postId) const;
    // { author, snippet } of a loaded message, for "replying to"; empty
    // when it is not loaded.
    Q_INVOKABLE QVariantMap summary(const QString &postId) const;
    // Changes the text (Markdown); the files stay. Answered by edited() or
    // editFailed().
    Q_INVOKABLE void edit(const QString &postId, const QString &message);
    // Deletes it for everyone, with its replies.
    Q_INVOKABLE void remove(const QString &postId);
    Q_INVOKABLE bool hasReplies(const QString &postId) const;
    // The chat becomes unread from this message on.
    Q_INVOKABLE void markUnread(const QString &postId);

    // Everything new, changed or deleted since the chat was loaded.
    Q_INVOKABLE void catchUp();

public slots:
    void clear();
    // "posted", "post_edited" or "post_deleted", of any chat; "ephemeral":
    // only the user sees it (an AgentReminder, or a slash command's answer),
    // and only until the chat is loaded again.
    void takeEvent(const QString &event, const QJsonObject &object);
    // A reaction added or taken away (TypingWatcher::reactionEvent), on a
    // loaded post; the user's own come back after being shown already.
    void takeReaction(bool added, const QJsonObject &reaction);

signals:
    void busyChanged();
    void sendingChanged();
    void errorTextChanged();
    void countChanged();
    void sent();
    // As sent(), but also when the user has left the chat meanwhile.
    void posted(const QString &channelId, const QString &rootId);
    void threadStarted(const QString &rootId);
    void focusFound(int row);
    // New messages by others were added.
    void arrived();
    void excerptChanged();
    void olderChanged();
    void edited(const QString &postId);
    void editFailed(const QString &message);
    void removed(const QString &postId);
    void markedUnread();
    void actionFailed(const QString &message);

private:
    void fetch(const QString &path);
    void findFocus();
    void fetchFocus();
    void fetchAround(const Post &focus, int request);
    void show(const QVector<Post> &posts, int request);
    void showEdit(const Post &post);
    bool removeRows(const QString &postId);
    bool loadFailed() const;
    void onMissed(const ApiResponse &response);
    void catchUpThread();
    void onThread(const ApiResponse &response);
    void onOlder(const ApiResponse &response, int request);
    void append(const QVector<Post> &posts);
    void setOlder(bool hasOlder, bool loading);
    bool belongsHere(const Post &post) const;
    void countReply(const Post &reply, int change);
    void receive(const QVector<Post> &posts);
    // Returns whether it is a new message by someone else.
    bool merge(const Post &post);
    void insert(const Post &post);
    void setExcerpt(bool excerpt);
    void showFocus();
    void onPostsReply(const ApiResponse &response, int request);
    void onSendReply(const ApiResponse &response, int request);
    void showNewPost(const ApiResponse &response, int request);
    QVariantList filesFor(const Post &post) const;
    static QVariant reminderFor(const Post &post);
    QVariantList reactionsFor(const Post &post) const;
    QString replyTo(const Post &post) const;
    int rowOfPost(const QString &postId) const;
    bool hasOwnReaction(int row, const QString &emojiName) const;
    void setOwnReaction(int row, const QString &emojiName, bool on);
    void setReaction(int row, const PostReaction &reaction, bool on);
    void sendReaction(const QString &postId, const QString &emojiName, bool on);
    QString author(const Post &post) const;
    // Row + 1 is the older neighbour, row - 1 the newer one.
    bool sameGroup(int row, int otherRow) const;
    bool dayStart(int row) const;
    void setPosts(QVector<Post> posts);
    void setBusy(bool busy);
    void setSending(bool sending);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVector<Post> m_posts;
    QString m_channelId;
    QString m_threadId; // only this thread; empty: the whole chat
    bool m_newThread = false; // see startThread()
    QString m_userId;
    QString m_errorText;
    QString m_focusPostId;
    qint64 m_focusAt = 0; // 0 once the messages since it were asked for
    // What catchUp() asks for. Only an answer with everything up to it may
    // move it: a single message says nothing about those before.
    qint64 m_completeTo = 0;
    int m_request = 0; // replies for an earlier channel are ignored
    bool m_busy = false;
    bool m_sending = false;
    bool m_excerpt = false;
    bool m_hasOlder = false;
    bool m_loadingOlder = false;
    bool m_outdated = false; // something happened during load()
};

#endif // FJORDTALK_POSTSMODEL_H
