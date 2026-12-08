// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_DRAFTSYNC_H
#define FJORDTALK_DRAFTSYNC_H

#include "core/Draft.h"

#include <QHash>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

#include <functional>

class ApiClient;
struct ApiResponse;
struct Channel;

// The user's unsent messages on the active server, the same on all devices
// that use Mattermost's drafts (its web and desktop apps, FjordTalk).
//
// edit() keeps the text on the phone at once and saves it on the server
// within PushSeconds (flush(): now). What the server does not have yet -
// offline, or because it does not allow synced drafts - stays in
// settings.conf, per user, and is tried again after the next fetch().
//
// Changes from other devices come with fetch() (the chat list, every few
// seconds; opening a chat) and, while a chat is open, live from
// TypingWatcher. Of two versions the latest wins; a change on its way to
// the server is never overwritten.
//
// As Mattermost's web and desktop apps it follows the user's own setting
// "sync drafts with server" (the preference sync_drafts), which setSyncing()
// changes for all of them; turned off, the drafts stay on the phone.
// QML: "drafts".
class DraftSync : public QObject
{
    Q_OBJECT
    // "synced", "off" (by the user), "unsupported" (the server
    // does not allow it), "failed" (see errorText) or "" (not known yet).
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged)
    // The user's setting, as far as the server allows it.
    Q_PROPERTY(bool syncing READ syncing NOTIFY stateChanged)
    // setSyncing() is under way, or why it failed.
    Q_PROPERTY(bool savingSetting READ savingSetting NOTIFY stateChanged)
    Q_PROPERTY(QString settingError READ settingError NOTIFY stateChanged)

public:
    static constexpr int PushSeconds = 3;
    static constexpr int RetrySeconds = 30;

    explicit DraftSync(ApiClient *api, QObject *parent = nullptr);

    QString state() const;
    QString errorText() const;
    bool syncing() const;
    bool savingSetting() const;
    QString settingError() const;

    // Whose drafts these are. Forgets those of the previous user.
    void setUserId(const QString &userId);
    // The drafts of a team's channels and of all direct messages; done is
    // called whatever the result. Known drafts of other teams are dropped.
    void fetch(const QString &teamId, std::function<void()> done = {});
    // Sets Channel::draft and draftAt.
    void applyTo(QVector<Channel> &channels) const;

    // A chat is on screen: fetches its drafts. Only its drafts can be
    // edited, so a page left over from another account changes nothing.
    Q_INVOKABLE void open(const QString &channelId);
    // { rootId, text, files: [{ id, name, mimeType }], priority }; text is empty when
    // there is none. latest(): of the channel and its threads.
    Q_INVOKABLE QVariantMap find(const QString &channelId, const QString &rootId) const;
    Q_INVOKABLE QVariantMap latest(const QString &channelId) const;
    // An empty text deletes the draft.
    Q_INVOKABLE void edit(const QString &channelId, const QString &rootId, const QString &text,
                          const QVariantList &files, const QString &priority);
    Q_INVOKABLE void flush();
    // Asks for the user's setting and the drafts again, for state.
    Q_INVOKABLE void check();
    // Changes the user's setting on the server.
    Q_INVOKABLE void setSyncing(bool on);

public slots:
    // The message was sent.
    void discard(const QString &channelId, const QString &rootId);
    // Another device saved or deleted a draft (TypingWatcher).
    void takeEvent(const QJsonObject &object, bool deleted);

signals:
    // A draft of the channel changed other than by edit().
    void changed(const QString &channelId);
    void stateChanged();

private:
    // An empty draft was deleted here; it stays until the next fetch(), so
    // that an older answer does not bring it back.
    struct Entry
    {
        Draft draft;
        qint64 editedAt = 0; // by the phone's clock
        int revision = 0;    // m_revision when it last changed here
        bool unsynced = false;
        bool sending = false;
    };

    static QString keyOf(const Draft &draft);
    static bool accepts(const Entry &entry, qint64 remoteAt, int asOf);
    static qint64 timeOf(const Entry &entry);
    const Entry *latestOf(const QString &channelId) const;
    void change(Entry &entry);
    void askSetting();
    void onSettingSaved(const ApiResponse &response, bool on);
    void setTurnedOff(bool off);
    void fetchForTeam(const QString &teamId);
    void onFetched(const ApiResponse &response, int asOf);
    void takeAll(const QJsonArray &array, int asOf);
    bool takeRemote(const Draft &draft, int asOf);
    QStringList dropMissing(const QStringList &present, int asOf);
    void push(const QString &key);
    void onPushed(const ApiResponse &response, const QString &key, int revision);
    void restore();
    void store() const;

    ApiClient *m_api;
    QHash<QString, Entry> m_entries; // "<channel>/<root>"
    QTimer m_pushTimer;
    QTimer m_retryTimer;
    QString m_fetchError;
    QString m_pushError;
    QString m_settingError;
    QString m_userId;
    QString m_teamId; // asked for last
    QString m_openChannelId;
    int m_generation = 0; // answers for an earlier user are ignored
    int m_revision = 0;
    int m_settingRevision = 0; // an answer from before a change is ignored
    bool m_fetched = false;
    bool m_askingSetting = false; // nothing is saved on the server until then
    bool m_savingSetting = false; // likewise
    bool m_turnedOff = false;     // by the user
    bool m_unsupported = false; // the server does not allow synced drafts
};

#endif // FJORDTALK_DRAFTSYNC_H
