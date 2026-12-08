// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// The conditions follow Mattermost Mobile (app/queries/servers/
// scheduled_post.ts and post.ts, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0).

#ifndef FJORDTALK_SERVERFEATURES_H
#define FJORDTALK_SERVERFEATURES_H

#include <QObject>
#include <QString>

class ApiClient;
struct ApiResponse;

// Which optional features the active server has turned on. All are false
// until it has told.
// QML: "serverFeatures".
class ServerFeatures : public QObject
{
    Q_OBJECT
    // Also needs a license.
    Q_PROPERTY(bool scheduledMessages READ scheduledMessages NOTIFY changed)
    Q_PROPERTY(bool messagePriority READ messagePriority NOTIFY changed)

public:
    explicit ServerFeatures(ApiClient *api, QObject *parent = nullptr);

    bool scheduledMessages() const;
    bool messagePriority() const;

    // Another user or server: forgets everything.
    void setUserId(const QString &userId);

    // Asks the server, until it has answered.
    Q_INVOKABLE void check();

signals:
    void changed();

private:
    void onConfig(const ApiResponse &response);
    void checkLicense();
    void set(bool scheduledMessages, bool messagePriority);

    ApiClient *m_api;
    QString m_userId;
    int m_generation = 0; // answers for an earlier user are ignored
    bool m_scheduledMessages = false;
    bool m_messagePriority = false;
    bool m_known = false; // the server has answered
    bool m_checking = false;
};

#endif // FJORDTALK_SERVERFEATURES_H
