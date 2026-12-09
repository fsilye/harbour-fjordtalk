// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NOTIFICATIONS_H
#define FJORDTALK_NOTIFICATIONS_H

#include "core/Alert.h"

#include <QHash>
#include <QObject>
#include <QVariantMap>
#include <QVector>

#include <functional>

class AccountAlerts;
class AccountsModel;
class AppSettings;

// Which notifications the phone shows: one per chat with new messages that
// the user wants to know about (AppSettings; with notifyFromServer also as
// the user's push settings in Mattermost say), on every server the user is
// logged in to (AccountAlerts). It goes away when the chat has been read,
// here or elsewhere. Showing them is up to QML (SystemNotifications), by the
// chat's key. While notifications are turned off there are no connections.
// QML: "notifications".
class Notifications : public QObject
{
    Q_OBJECT
    // The phone must stay awake to finish something.
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    // The chat on screen, on the active server; empty: none. Its messages
    // need no notification.
    Q_PROPERTY(QString shownChannelId READ shownChannelId WRITE setShownChannelId
               NOTIFY shownChannelIdChanged)

public:
    Notifications(AccountsModel *accounts, AppSettings *settings, QObject *parent = nullptr);

    bool busy() const;
    QString shownChannelId() const;
    void setShownChannelId(const QString &channelId);

    // Looks for what was missed; finished() follows.
    Q_INVOKABLE void check();
    // The notification is gone: the user removed or tapped it.
    Q_INVOKABLE void forget(const QString &key);

public slots:
    // Connects to the servers logged in to, and leaves the others.
    void followAccounts();
    // A notification was tapped; nothing when its server is logged out of.
    void open(const QString &accountId, const QString &channelId, const QString &name,
              const QString &type, const QString &postId, const QString &postAt);

signals:
    void busyChanged();
    void shownChannelIdChanged();
    void finished();
    // { key, summary, body, count, time, arguments (for open()) }; quiet: it
    // is there already and only changes.
    void published(const QVariantMap &notification, bool quiet);
    void withdrawn(const QString &key);
    // As LatestMention's.
    void openRequested(const QString &accountId, const QString &channelId, const QString &name,
                       const QString &type, const QString &postId, double postAt);

private:
    using Alerts = QVector<Alert>;
    using Done = std::function<bool(const Alert &)>;

    void connectTo(const QString &accountId);
    void leave(const QString &accountId);
    bool wanted(const QString &accountId, const Alert &alert) const;
    void add(const QString &accountId, const Alerts &alerts);
    // Takes away the messages that are done.
    void remove(const QString &key, Done done);
    void removeEverywhere(const QString &accountId, Done done);
    void publish(const QString &key, bool quiet);
    QString summary(const QString &accountId, const Alert &alert) const;
    QString body(const Alert &alert) const;
    QString replyBody(const Alert &alert) const;
    void onBusyChanged();

    AccountsModel *m_accounts;
    AppSettings *m_settings;
    QHash<QString, AccountAlerts *> m_alerts; // by account id
    QHash<QString, Alerts> m_chats;           // key -> its messages, oldest first
    QString m_shownChannelId;
    bool m_busy = false;
    bool m_checking = false;
};

#endif // FJORDTALK_NOTIFICATIONS_H
