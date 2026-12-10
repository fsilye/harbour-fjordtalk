// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_MYPROFILE_H
#define FJORDTALK_MYPROFILE_H

#include <QDateTime>
#include <QObject>
#include <QVariantMap>

class ApiClient;
class QJsonObject;
class UserDirectory;
struct ApiResponse;

// The logged-in user on the active server, for the About me page: what the
// server knows about them ("details": username, fullName, nickname,
// position, email, avatarUrl; /users/me) and their status: "online",
// "away", "dnd" (Do Not Disturb) or "offline" (/users/me/status).
// setStatus() saves a status the user picks on the server (PUT
// /users/{id}/status, set manually as in Mattermost), which tells every
// device they are logged in on. refreshStatus() picks up a change made
// elsewhere. setDnd() turns on Do Not Disturb until an end time
// (dnd_end_time, Unix seconds; EndTime keys "thirty_minutes", "one_hour",
// "tomorrow", or "" for no end); the server puts the previous status back
// then. QML: "myProfile".
class MyProfile : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    // The end chosen for Do Not Disturb: an EndTime key, "" (none) or
    // "custom" (an end set elsewhere or before a restart).
    Q_PROPERTY(QString dndKey READ dndKey NOTIFY dndChanged)
    // "Until 14:30" while Do Not Disturb has an end; else "".
    Q_PROPERTY(QString dndUntil READ dndUntil NOTIFY dndChanged)

public:
    MyProfile(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    bool busy() const;
    QString errorText() const;
    QVariantMap details() const;
    QString status() const;
    QString dndKey() const;
    QString dndUntil() const;

    void setUserId(const QString &userId);

    Q_INVOKABLE void load();
    Q_INVOKABLE void refreshStatus();
    // status: "online", "away", "dnd" or "offline".
    Q_INVOKABLE void setStatus(const QString &status);
    Q_INVOKABLE void setDnd(const QString &key);

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void detailsChanged();
    void statusChanged();
    void dndChanged();

private:
    void onMeReply(const ApiResponse &response, int request);
    void onStatusReply(const ApiResponse &response, int request);
    void showStatus(const QString &status);
    void showDndEnd(const QDateTime &end);
    void change(const QJsonObject &body, const QDateTime &end, const QString &key);
    void showDnd(const QString &key, const QDateTime &end);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVariantMap m_details;
    QString m_userId;
    QString m_status;
    QDateTime m_dndEnd;    // invalid: none
    QString m_dndChoice;   // the key last chosen here, for m_choiceEnd
    QDateTime m_choiceEnd;
    QString m_errorText;
    int m_request = 0;  // replies for an earlier user are ignored
    int m_changes = 0;  // status changes under way; refreshes wait for them
    bool m_busy = false;
};

#endif // FJORDTALK_MYPROFILE_H
