// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// The requests follow Mattermost Mobile (app/client/rest/posts.ts,
// app/client/rest/integrations.ts, Copyright (c) 2015-present Mattermost,
// Inc., Apache-2.0).

#ifndef FJORDTALK_INTEGRATIONS_H
#define FJORDTALK_INTEGRATIONS_H

#include <QJsonObject>
#include <QObject>
#include <QVariantMap>

class ApiClient;
struct ApiResponse;

// What integrations (such as Matterpoll's polls) ask of the user: the
// buttons and menus of message attachments (runAction(): POST
// /posts/{id}/actions/{action}) and interactive dialogs, which the server
// opens with the websocket event open_dialog (openDialog(), from
// TypingWatcher) after an action or a slash command. A dialog is sent with
// POST /actions/dialogs/submit, for the chat set with setChat(); the
// integration may answer with errors, and the dialog is then shown again.
// QML: "integrations".
class Integrations : public QObject
{
    Q_OBJECT
    // {title, introduction (StyledText), submitLabel, iconUrl, elements:
    //  [{name, displayName, type, subtype, placeholder, helpText, optional,
    //    minLength, maxLength, options: [{text, value}], dataSource}]}
    Q_PROPERTY(QVariantMap dialog READ dialog NOTIFY dialogOpened)
    // By element name: the defaults, then what was sent.
    Q_PROPERTY(QVariantMap values READ values NOTIFY dialogOpened)
    // By element name, from the integration's answer.
    Q_PROPERTY(QVariantMap errors READ errors NOTIFY dialogOpened)
    Q_PROPERTY(QString errorText READ errorText NOTIFY dialogOpened)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit Integrations(ApiClient *api, QObject *parent = nullptr);

    QVariantMap dialog() const;
    QVariantMap values() const;
    QVariantMap errors() const;
    QString errorText() const;
    bool busy() const;

    void setUserId(const QString &userId);
    // The chat that dialogs are sent for.
    Q_INVOKABLE void setChat(const QString &channelId, const QString &teamId);

    // option: the chosen value of a menu; empty for a button.
    Q_INVOKABLE void runAction(const QString &postId, const QString &actionId,
                               const QString &cookie, const QString &option = QString());
    Q_INVOKABLE void submitDialog(const QVariantMap &values);
    Q_INVOKABLE void cancelDialog();

public slots:
    // The open_dialog event's "dialog" (an OpenDialogRequest).
    void openDialog(const QJsonObject &request);
    void clear();

signals:
    void dialogOpened();
    void dialogClosed();
    void busyChanged();
    void failed(const QString &message);

private:
    void send(const QVariantMap &values, bool cancelled);
    void onSubmitted(const ApiResponse &response, const QVariantMap &values);
    QJsonObject submission(const QVariantMap &values) const;
    void showAgain(const QVariantMap &values, const QVariantMap &errors, const QString &text);
    void setBusy(bool busy);

    ApiClient *m_api;
    QString m_userId;
    QString m_channelId;
    QString m_teamId;
    QJsonObject m_request; // the dialog asked for
    QVariantMap m_dialog;
    QVariantMap m_values;
    QVariantMap m_errors;
    QString m_errorText;
    int m_generation = 0; // a newer dialog makes answers about an older one moot
    bool m_busy = false;
};

#endif // FJORDTALK_INTEGRATIONS_H
