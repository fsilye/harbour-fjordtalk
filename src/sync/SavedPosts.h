// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Saving a message follows Mattermost Mobile (app/actions/remote/preference.ts,
// Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).

#ifndef FJORDTALK_SAVEDPOSTS_H
#define FJORDTALK_SAVEDPOSTS_H

#include <QObject>
#include <QSet>
#include <QString>

class ApiClient;
struct ApiResponse;

// Which messages the user has saved, the same on all of their devices. On
// the server a saved message is a preference (category flagged_post, named
// after the post). A change shows at once and is taken back when it cannot
// be saved (failed()). SavedMessagesModel lists the messages themselves.
// QML: "savedPosts".
class SavedPosts : public QObject
{
    Q_OBJECT
    // Counts up with every change, for bindings with isSaved().
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    explicit SavedPosts(ApiClient *api, QObject *parent = nullptr);

    int revision() const;
    // Forgets the saved messages of the user before.
    void setUserId(const QString &userId);

    // Asks the server; without an answer they stay as they were.
    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool isSaved(const QString &postId) const;
    Q_INVOKABLE void setSaved(const QString &postId, bool saved);

signals:
    void changed();
    // The server has it as saved, also when removing it failed.
    void saved(const QString &postId);
    // No longer saved; not confirmed by the server yet.
    void removed(const QString &postId);
    void failed(const QString &message);

private:
    void take(const ApiResponse &response);
    void show(const QString &postId, bool saved);
    void send(const QString &postId);
    void finish(const QString &postId, bool saved, const ApiResponse &response);

    ApiClient *m_api;
    QString m_userId;
    QSet<QString> m_ids;
    QSet<QString> m_sending; // one request at a time per message
    int m_revision = 0;
    int m_generation = 0; // answers for an earlier user are ignored
    int m_edits = 0;      // a refresh() older than a change is ignored
};

#endif // FJORDTALK_SAVEDPOSTS_H
