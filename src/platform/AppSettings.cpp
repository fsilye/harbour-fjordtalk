// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AppSettings.h"
#include "auth/AccountStore.h"

#include <QSettings>

namespace {

const QString UnifiedUnreadsKey = QStringLiteral("settings/unifiedUnreads");
const QString RichTextEditorKey = QStringLiteral("settings/richTextEditor");
const QString CoverUnreadsKey = QStringLiteral("settings/coverUnreads");
const QString CoverMentionsKey = QStringLiteral("settings/coverMentions");
const QString CoverEveryoneKey = QStringLiteral("settings/coverEveryone");
const QString CoverKeywordsKey = QStringLiteral("settings/coverKeywords");
const QString NextcloudStatusKey = QStringLiteral("settings/nextcloudStatus");
const QString MeetingStatusKey = QStringLiteral("settings/meetingStatus");
const QString NotificationsKey = QStringLiteral("settings/notifications");
const QString NotifyDirectKey = QStringLiteral("settings/notifyDirect");
const QString NotifyMentionsKey = QStringLiteral("settings/notifyMentions");
const QString NotifyEveryoneKey = QStringLiteral("settings/notifyEveryone");
const QString NotifyKeywordsKey = QStringLiteral("settings/notifyKeywords");
const QString NotifyFromServerKey = QStringLiteral("settings/notifyFromServer");
const QString NotificationTextKey = QStringLiteral("settings/notificationText");
const QString NextcloudFilesGroup = QStringLiteral("nextcloudFiles");

bool readFlag(const QString &key, bool fallback = false)
{
    return QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
        .value(key, fallback)
        .toBool();
}

// Up to 0.12.1 the user's work place and home were saved for a status by
// location; they must not stay behind on the phone.
void forgetSavedPlaces()
{
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    settings.remove(QStringLiteral("geofence"));
    settings.remove(QStringLiteral("settings/geoStatus"));
}

void writeFlag(const QString &key, bool value)
{
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat).setValue(key, value);
}

QString nextcloudFilesKey(const QString &accountId)
{
    return NextcloudFilesGroup + QLatin1Char('/') + accountId;
}

} // namespace

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_unifiedUnreads(readFlag(UnifiedUnreadsKey))
    , m_richTextEditor(readFlag(RichTextEditorKey))
    , m_coverUnreads(readFlag(CoverUnreadsKey, true))
    , m_coverMentions(readFlag(CoverMentionsKey, true))
    , m_coverEveryone(readFlag(CoverEveryoneKey, true))
    , m_coverKeywords(readFlag(CoverKeywordsKey, true))
    , m_nextcloudStatus(readFlag(NextcloudStatusKey))
    , m_meetingStatus(readFlag(MeetingStatusKey))
    , m_notifications(readFlag(NotificationsKey, true))
    , m_notifyDirect(readFlag(NotifyDirectKey, true))
    , m_notifyMentions(readFlag(NotifyMentionsKey, true))
    , m_notifyEveryone(readFlag(NotifyEveryoneKey, true))
    , m_notifyKeywords(readFlag(NotifyKeywordsKey, true))
    , m_notifyFromServer(readFlag(NotifyFromServerKey, false))
    , m_notificationText(readFlag(NotificationTextKey, true))
{
    forgetSavedPlaces();
}

void AppSettings::setFlag(bool &flag, const QString &key, bool enabled,
                          void (AppSettings::*changed)())
{
    if (flag == enabled)
        return;
    flag = enabled;
    writeFlag(key, enabled);
    emit(this->*changed)();
}

bool AppSettings::unifiedUnreads() const
{
    return m_unifiedUnreads;
}

void AppSettings::setUnifiedUnreads(bool enabled)
{
    setFlag(m_unifiedUnreads, UnifiedUnreadsKey, enabled, &AppSettings::unifiedUnreadsChanged);
}

bool AppSettings::richTextEditor() const
{
    return m_richTextEditor;
}

void AppSettings::setRichTextEditor(bool enabled)
{
    setFlag(m_richTextEditor, RichTextEditorKey, enabled, &AppSettings::richTextEditorChanged);
}

bool AppSettings::coverUnreads() const
{
    return m_coverUnreads;
}

void AppSettings::setCoverUnreads(bool enabled)
{
    setFlag(m_coverUnreads, CoverUnreadsKey, enabled, &AppSettings::coverUnreadsChanged);
}

bool AppSettings::coverMentions() const
{
    return m_coverMentions;
}

void AppSettings::setCoverMentions(bool enabled)
{
    setFlag(m_coverMentions, CoverMentionsKey, enabled, &AppSettings::coverMentionsChanged);
}

bool AppSettings::coverEveryone() const
{
    return m_coverEveryone;
}

void AppSettings::setCoverEveryone(bool enabled)
{
    setFlag(m_coverEveryone, CoverEveryoneKey, enabled, &AppSettings::coverEveryoneChanged);
}

bool AppSettings::coverKeywords() const
{
    return m_coverKeywords;
}

void AppSettings::setCoverKeywords(bool enabled)
{
    setFlag(m_coverKeywords, CoverKeywordsKey, enabled, &AppSettings::coverKeywordsChanged);
}

bool AppSettings::nextcloudStatus() const
{
    return m_nextcloudStatus;
}

void AppSettings::setNextcloudStatus(bool enabled)
{
    setFlag(m_nextcloudStatus, NextcloudStatusKey, enabled, &AppSettings::nextcloudStatusChanged);
}

bool AppSettings::meetingStatus() const
{
    return m_meetingStatus;
}

void AppSettings::setMeetingStatus(bool enabled)
{
    setFlag(m_meetingStatus, MeetingStatusKey, enabled, &AppSettings::meetingStatusChanged);
}

bool AppSettings::nextcloudFiles() const
{
    return m_nextcloudFiles;
}

void AppSettings::setNextcloudFiles(bool enabled)
{
    if (!m_accountId.isEmpty())
        setFlag(m_nextcloudFiles, nextcloudFilesKey(m_accountId), enabled,
                &AppSettings::nextcloudFilesChanged);
}

void AppSettings::setActiveServer(const QString &accountId)
{
    m_accountId = accountId;
    m_nextcloudFiles = !accountId.isEmpty() && readFlag(nextcloudFilesKey(accountId));
    emit nextcloudFilesChanged();
}

void AppSettings::forgetNextcloudFiles()
{
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat).remove(NextcloudFilesGroup);
    m_nextcloudFiles = false;
    emit nextcloudFilesChanged();
}

bool AppSettings::notifications() const
{
    return m_notifications;
}

void AppSettings::setNotifications(bool enabled)
{
    setFlag(m_notifications, NotificationsKey, enabled, &AppSettings::notificationsChanged);
}

bool AppSettings::notifyDirect() const
{
    return m_notifyDirect;
}

void AppSettings::setNotifyDirect(bool enabled)
{
    setFlag(m_notifyDirect, NotifyDirectKey, enabled, &AppSettings::notifyDirectChanged);
}

bool AppSettings::notifyMentions() const
{
    return m_notifyMentions;
}

void AppSettings::setNotifyMentions(bool enabled)
{
    setFlag(m_notifyMentions, NotifyMentionsKey, enabled, &AppSettings::notifyMentionsChanged);
}

bool AppSettings::notifyEveryone() const
{
    return m_notifyEveryone;
}

void AppSettings::setNotifyEveryone(bool enabled)
{
    setFlag(m_notifyEveryone, NotifyEveryoneKey, enabled, &AppSettings::notifyEveryoneChanged);
}

bool AppSettings::notifyKeywords() const
{
    return m_notifyKeywords;
}

void AppSettings::setNotifyKeywords(bool enabled)
{
    setFlag(m_notifyKeywords, NotifyKeywordsKey, enabled, &AppSettings::notifyKeywordsChanged);
}

bool AppSettings::notifyFromServer() const
{
    return m_notifyFromServer;
}

void AppSettings::setNotifyFromServer(bool enabled)
{
    setFlag(m_notifyFromServer, NotifyFromServerKey, enabled,
            &AppSettings::notifyFromServerChanged);
}

bool AppSettings::notificationText() const
{
    return m_notificationText;
}

void AppSettings::setNotificationText(bool enabled)
{
    setFlag(m_notificationText, NotificationTextKey, enabled, &AppSettings::notificationTextChanged);
}
