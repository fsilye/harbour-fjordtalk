// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELINFO_H
#define FJORDTALK_CHANNELINFO_H

#include <QJsonObject>
#include <QObject>
#include <QVariantMap>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// Details about one channel or direct message, for the page to the right
// of the chat. "details" holds, when known:
//   type, createdAt, purposeHtml, headerHtml (StyledText), memberCount -
//     for channels and group messages (GET /channels/{id}, /channels/{id}/stats);
//   username, fullName, nickname, position, avatarUrl - for a direct
//     message, about the other user (GET /users/{id}).
class ChannelInfo : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)

public:
    ChannelInfo(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    bool busy() const;
    QString errorText() const;
    QVariantMap details() const;

    // Whose direct messages these are; needed to find the other user.
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &channelId);

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void detailsChanged();

private:
    void onChannelReply(const ApiResponse &response, int request);
    void fetchStats(const QString &channelId, int request);
    void fetchPartner(const QString &userId, int request);
    void onPartnerReply(const ApiResponse &response, int request);
    void merge(const QVariantMap &values);
    bool fail(const ApiResponse &response, int request);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVariantMap m_details;
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // replies for an earlier channel are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_CHANNELINFO_H
