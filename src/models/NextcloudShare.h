// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDSHARE_H
#define FJORDTALK_NEXTCLOUDSHARE_H

#include "core/ShareRules.h"

#include <QObject>
#include <QVariantList>

class NextcloudAccount;
class NextcloudClient;
struct NextcloudReply;

// Makes a public link to one of the user's files or folders in Nextcloud
// (OCS Share API): whoever has the link can see it, but not change it.
// prepare() first asks what the server's administrator allows (password,
// expiry). A link that is ready after the user left (cancel()) is deleted
// again. QML: "nextcloudShare".
class NextcloudShare : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    // The server's rules are known, and it allows public links.
    Q_PROPERTY(bool ready READ ready NOTIFY rulesChanged)
    Q_PROPERTY(bool passwordRequired READ passwordRequired NOTIFY rulesChanged)
    // Days until the link expires (0: never), and the server's usual one.
    Q_PROPERTY(QVariantList expiryChoices READ expiryChoices NOTIFY rulesChanged)
    Q_PROPERTY(int defaultDays READ defaultDays NOTIFY rulesChanged)

public:
    NextcloudShare(NextcloudClient *client, NextcloudAccount *account,
                   QObject *parent = nullptr);

    bool busy() const;
    QString errorText() const;
    bool ready() const;
    bool passwordRequired() const;
    QVariantList expiryChoices() const;
    int defaultDays() const;

    Q_INVOKABLE void prepare();
    // path: as in NextcloudFilesModel; password: may be empty.
    Q_INVOKABLE void create(const QString &path, const QString &password, int days);
    Q_INVOKABLE void cancel();

signals:
    void busyChanged();
    void errorTextChanged();
    void rulesChanged();
    void created(const QString &url);

private:
    void onRules(const NextcloudReply &reply);
    void onCreated(const NextcloudReply &reply);
    void deleteShare(const NextcloudReply &reply);
    bool accept(const NextcloudReply &reply);
    void setRules(const ShareRules &rules);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    NextcloudClient *m_client;
    NextcloudAccount *m_account;
    ShareRules m_rules;
    QString m_errorText;
    int m_request = 0;
    bool m_busy = false;
};

#endif // FJORDTALK_NEXTCLOUDSHARE_H
