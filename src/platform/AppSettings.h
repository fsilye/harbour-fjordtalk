// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_APPSETTINGS_H
#define FJORDTALK_APPSETTINGS_H

#include <QObject>
#include <QString>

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
    // The cover's pages (all on by default): the unread messages of all
    // servers, the latest mention of the user, the latest @all, @here or
    // @channel, the latest message with one of the user's keywords.
    Q_PROPERTY(bool coverUnreads READ coverUnreads WRITE setCoverUnreads
               NOTIFY coverUnreadsChanged)
    Q_PROPERTY(bool coverMentions READ coverMentions WRITE setCoverMentions
               NOTIFY coverMentionsChanged)
    Q_PROPERTY(bool coverEveryone READ coverEveryone WRITE setCoverEveryone
               NOTIFY coverEveryoneChanged)
    Q_PROPERTY(bool coverKeywords READ coverKeywords WRITE setCoverKeywords
               NOTIFY coverKeywordsChanged)
    // Set the status by the working hours and absence in Nextcloud
    // (NextcloudStatus, checked every 5 minutes); off by default.
    Q_PROPERTY(bool nextcloudStatus READ nextcloudStatus WRITE setNextcloudStatus
               NOTIFY nextcloudStatusChanged)
    // Set the custom status In a meeting by the calendars in Nextcloud
    // (MeetingStatus, checked every 5 minutes); off by default.
    Q_PROPERTY(bool meetingStatus READ meetingStatus WRITE setMeetingStatus
               NOTIFY meetingStatusChanged)
    // Share files from Nextcloud in the chats of the active Mattermost
    // server (setActiveServer); each server has its own, off by default.
    Q_PROPERTY(bool nextcloudFiles READ nextcloudFiles WRITE setNextcloudFiles
               NOTIFY nextcloudFilesChanged)
    // Notifications (all on by default): at all, for direct messages,
    // mentions of the user, @all, @here or @channel and the user's keywords,
    // and whether they show the text of the message. See Notifications.
    Q_PROPERTY(bool notifications READ notifications WRITE setNotifications
               NOTIFY notificationsChanged)
    Q_PROPERTY(bool notifyDirect READ notifyDirect WRITE setNotifyDirect
               NOTIFY notifyDirectChanged)
    Q_PROPERTY(bool notifyMentions READ notifyMentions WRITE setNotifyMentions
               NOTIFY notifyMentionsChanged)
    Q_PROPERTY(bool notifyEveryone READ notifyEveryone WRITE setNotifyEveryone
               NOTIFY notifyEveryoneChanged)
    Q_PROPERTY(bool notifyKeywords READ notifyKeywords WRITE setNotifyKeywords
               NOTIFY notifyKeywordsChanged)
    Q_PROPERTY(bool notificationText READ notificationText WRITE setNotificationText
               NOTIFY notificationTextChanged)
    // Notifications as the user's mobile push settings in Mattermost say:
    // also every message in chats set to all messages, and replies in
    // threads the user follows; nothing when Mattermost sends none. Off by
    // default.
    Q_PROPERTY(bool notifyFromServer READ notifyFromServer WRITE setNotifyFromServer
               NOTIFY notifyFromServerChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    bool unifiedUnreads() const;
    void setUnifiedUnreads(bool enabled);
    bool richTextEditor() const;
    void setRichTextEditor(bool enabled);
    bool coverUnreads() const;
    void setCoverUnreads(bool enabled);
    bool coverMentions() const;
    void setCoverMentions(bool enabled);
    bool coverEveryone() const;
    void setCoverEveryone(bool enabled);
    bool coverKeywords() const;
    void setCoverKeywords(bool enabled);
    bool nextcloudStatus() const;
    void setNextcloudStatus(bool enabled);
    bool meetingStatus() const;
    void setMeetingStatus(bool enabled);
    bool nextcloudFiles() const;
    void setNextcloudFiles(bool enabled);
    bool notifications() const;
    void setNotifications(bool enabled);
    bool notifyDirect() const;
    void setNotifyDirect(bool enabled);
    bool notifyMentions() const;
    void setNotifyMentions(bool enabled);
    bool notifyEveryone() const;
    void setNotifyEveryone(bool enabled);
    bool notifyKeywords() const;
    void setNotifyKeywords(bool enabled);
    bool notifyFromServer() const;
    void setNotifyFromServer(bool enabled);
    bool notificationText() const;
    void setNotificationText(bool enabled);

    // accountId: the active account (AccountsModel).
    void setActiveServer(const QString &accountId);
    // Turns nextcloudFiles off on all servers (logged out of Nextcloud).
    void forgetNextcloudFiles();

signals:
    void unifiedUnreadsChanged();
    void richTextEditorChanged();
    void coverUnreadsChanged();
    void coverMentionsChanged();
    void coverEveryoneChanged();
    void coverKeywordsChanged();
    void nextcloudStatusChanged();
    void meetingStatusChanged();
    void nextcloudFilesChanged();
    void notificationsChanged();
    void notifyDirectChanged();
    void notifyMentionsChanged();
    void notifyEveryoneChanged();
    void notifyKeywordsChanged();
    void notifyFromServerChanged();
    void notificationTextChanged();

private:
    // Stores the flag under key and emits changed, when it changes.
    void setFlag(bool &flag, const QString &key, bool enabled, void (AppSettings::*changed)());

    bool m_unifiedUnreads = false;
    bool m_richTextEditor = false;
    bool m_coverUnreads = true;
    bool m_coverMentions = true;
    bool m_coverEveryone = true;
    bool m_coverKeywords = true;
    bool m_nextcloudStatus = false;
    bool m_meetingStatus = false;
    bool m_nextcloudFiles = false;
    bool m_notifications = true;
    bool m_notifyDirect = true;
    bool m_notifyMentions = true;
    bool m_notifyEveryone = true;
    bool m_notifyKeywords = true;
    bool m_notifyFromServer = false;
    bool m_notificationText = true;
    QString m_accountId;
};

#endif // FJORDTALK_APPSETTINGS_H
