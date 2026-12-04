// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_APPSETTINGS_H
#define FJORDTALK_APPSETTINGS_H

#include <QObject>

// The user's choices on the Settings page, saved in settings.conf next to
// the accounts (AccountStore::settingsPath). QML: "settings".
class AppSettings : public QObject
{
    Q_OBJECT
    // Show the Unified Unreads page (unread chats of all servers) as the
    // first page, to the left of Servers and Teams.
    Q_PROPERTY(bool unifiedUnreads READ unifiedUnreads WRITE setUnifiedUnreads
               NOTIFY unifiedUnreadsChanged)
    // Write chat messages in the rich text editor (in every chat).
    Q_PROPERTY(bool richTextEditor READ richTextEditor WRITE setRichTextEditor
               NOTIFY richTextEditorChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    bool unifiedUnreads() const;
    void setUnifiedUnreads(bool enabled);
    bool richTextEditor() const;
    void setRichTextEditor(bool enabled);

signals:
    void unifiedUnreadsChanged();
    void richTextEditorChanged();

private:
    bool m_unifiedUnreads = false;
    bool m_richTextEditor = false;
};

#endif // FJORDTALK_APPSETTINGS_H
