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
    // Set the custom status to In office / Home Office by where the phone
    // is (GeoFence, checked every 5 minutes); off by default.
    Q_PROPERTY(bool geoStatus READ geoStatus WRITE setGeoStatus NOTIFY geoStatusChanged)
    // Set the status by the working hours and absence in Nextcloud
    // (NextcloudStatus, checked every 5 minutes); off by default.
    Q_PROPERTY(bool nextcloudStatus READ nextcloudStatus WRITE setNextcloudStatus
               NOTIFY nextcloudStatusChanged)
    // Set the custom status In a meeting by the calendars in Nextcloud
    // (MeetingStatus, checked every 5 minutes); off by default.
    Q_PROPERTY(bool meetingStatus READ meetingStatus WRITE setMeetingStatus
               NOTIFY meetingStatusChanged)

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
    bool geoStatus() const;
    void setGeoStatus(bool enabled);
    bool nextcloudStatus() const;
    void setNextcloudStatus(bool enabled);
    bool meetingStatus() const;
    void setMeetingStatus(bool enabled);

signals:
    void unifiedUnreadsChanged();
    void richTextEditorChanged();
    void coverUnreadsChanged();
    void coverMentionsChanged();
    void coverEveryoneChanged();
    void coverKeywordsChanged();
    void geoStatusChanged();
    void nextcloudStatusChanged();
    void meetingStatusChanged();

private:
    // Stores the flag under key and emits changed, when it changes.
    void setFlag(bool &flag, const QString &key, bool enabled, void (AppSettings::*changed)());

    bool m_unifiedUnreads = false;
    bool m_richTextEditor = false;
    bool m_coverUnreads = true;
    bool m_coverMentions = true;
    bool m_coverEveryone = true;
    bool m_coverKeywords = true;
    bool m_geoStatus = false;
    bool m_nextcloudStatus = false;
    bool m_meetingStatus = false;
};

#endif // FJORDTALK_APPSETTINGS_H
