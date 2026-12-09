// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELACTIONS_H
#define FJORDTALK_CHANNELACTIONS_H

#include <QJsonObject>
#include <QObject>

class ApiClient;
struct ApiResponse;

// Joins a public channel (POST /api/v4/channels/{id}/members), creates a
// channel (POST /api/v4/channels; the user is its first member) and leaves
// one (DELETE /api/v4/channels/{id}/members/{user}). One request at a time;
// the result comes in a signal. QML: "channelActions".
class ChannelActions : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    static constexpr int MaxNameLength = 64;

    explicit ChannelActions(ApiClient *api, QObject *parent = nullptr);

    bool busy() const;
    void setUserId(const QString &userId);

    // The channel's name in its address, made from its display name:
    // lowercase letters (æ ø å as ae o a, accents dropped), digits, "-" and
    // "_". A name without such letters gets a random one, as Mattermost's
    // web app does.
    static QString urlName(const QString &displayName);

    Q_INVOKABLE void join(const QString &channelId, const QString &displayName);
    Q_INVOKABLE void create(const QString &teamId, const QString &displayName,
                            const QString &purpose, bool isPrivate);
    Q_INVOKABLE void leave(const QString &channelId, const QString &displayName);

public slots:
    // The answer still to come is ignored.
    void cancel();

signals:
    void busyChanged();
    // The chat to open: type "O" or "P".
    void opened(const QString &channelId, const QString &displayName, const QString &type);
    void left(const QString &channelId, const QString &displayName);
    void failed(const QString &message);

private:
    int begin();
    bool current(int request);
    void onCreated(const ApiResponse &response, int request);
    static QString randomName();
    void setBusy(bool busy);

    ApiClient *m_api;
    QString m_userId;
    int m_request = 0;
    bool m_busy = false;
};

#endif // FJORDTALK_CHANNELACTIONS_H
