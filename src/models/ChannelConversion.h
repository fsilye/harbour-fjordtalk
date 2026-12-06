// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELCONVERSION_H
#define FJORDTALK_CHANNELCONVERSION_H

#include <QObject>

class ApiClient;
struct ApiResponse;

// Turns a group message (a direct chat with more than two people) into a
// private channel in one of the user's teams, keeping its members and
// messages: POST /channels/{id}/convert_to_channel (Mattermost 9.1 and
// later) with the team, the display name and a URL name made from it
// (channelNameFor). QML: "channelConversion".
class ChannelConversion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

public:
    explicit ChannelConversion(ApiClient *api, QObject *parent = nullptr);

    bool busy() const;
    QString errorText() const;

    Q_INVOKABLE void convert(const QString &channelId, const QString &teamId,
                             const QString &displayName);

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    // The group message is now a private channel in the team.
    void converted(const QString &channelId, const QString &teamId, const QString &displayName);

private:
    void onReply(const ApiResponse &response, int request, const QString &teamId);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    QString m_errorText;
    int m_request = 0;
    bool m_busy = false;
};

#endif // FJORDTALK_CHANNELCONVERSION_H
