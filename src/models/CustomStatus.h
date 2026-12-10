// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CUSTOMSTATUS_H
#define FJORDTALK_CUSTOMSTATUS_H

#include <QDateTime>
#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <functional>

class ApiClient;
struct ApiResponse;

// The user's Mattermost custom status on one server (emoji and text,
// props.customStatus of /users/me), for About me. setPreset() sets one of
// the presets - "office" (In office), "home" (Home Office), "sick"
// (Out sick), "vacation" (Vacation) - with PUT /users/me/status/custom;
// clear() removes it (DELETE).
//
// setCustom() sets any emoji and text the user chose.
//
// Both take a duration: "" (Don't clear) or an EndTime key
// ("thirty_minutes", "one_hour", "four_hours", "today", "this_week"),
// sent as Mattermost's duration with expires_at. setDuration() changes it
// for the status shown. Mattermost hides a status once it expires; so
// does this, with a timer, while the app runs.
//
// applyAbsence() is for an absence in Nextcloud (NextcloudStatus): it sets
// Vacation, once per absence, and clears it when the absence is over - but
// only while there is no custom status or it is In office or Home Office:
// Out sick or a custom text are never replaced.
//
// applyMeeting() is for a meeting in the calendar (MeetingStatus): it sets
// In a meeting under the same condition, once per meeting, expiring at its
// end - Mattermost then hides it by itself. Afterwards the In office or
// Home Office from before comes back. meetingBlocked tells that another
// status was kept instead.
//
// The server saves it and tells all the user's Mattermost apps.
// QML: "customStatus", the one on the active server; ServerStatuses has one
// for each of the others.
class CustomStatus : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QString emoji READ emoji NOTIFY changed)
    Q_PROPERTY(QString text READ text NOTIFY changed)
    Q_PROPERTY(QString imageUrl READ imageUrl NOTIFY changed)
    // The preset shown now ("office", "home", "sick", "vacation"), or "".
    Q_PROPERTY(QString presetKey READ presetKey NOTIFY changed)
    // The duration of the status shown ("" for Don't clear;
    // "date_and_time" for one with an end chosen elsewhere).
    Q_PROPERTY(QString duration READ duration NOTIFY changed)
    // "Until 14:30" when it expires; else "".
    Q_PROPERTY(QString until READ until NOTIFY changed)
    // There is a meeting, but the user's own status was not replaced.
    Q_PROPERTY(bool meetingBlocked READ meetingBlocked NOTIFY meetingBlockedChanged)
    // { key, emoji, text, imageUrl } per preset, in menu order.
    Q_PROPERTY(QVariantList presets READ presets NOTIFY presetsChanged)

public:
    explicit CustomStatus(ApiClient *api, QObject *parent = nullptr);

    bool busy() const;
    QString errorText() const;
    QString emoji() const;
    QString text() const;
    QString imageUrl() const;
    QString presetKey() const;
    QString duration() const;
    QString until() const;
    bool meetingBlocked() const;
    QVariantList presets() const;

    Q_INVOKABLE void load();
    Q_INVOKABLE void setPreset(const QString &key, const QString &duration = QString());
    // emoji: short name (e.g. "coffee"), may be empty; text: may be empty.
    Q_INVOKABLE void setCustom(const QString &emoji, const QString &text,
                               const QString &duration = QString());
    Q_INVOKABLE void setDuration(const QString &duration);
    Q_INVOKABLE void clear();

public slots:
    // absence: names the absence under way; "" when there is none.
    void applyAbsence(const QString &userId, const QString &absence);
    // until: the end of the meeting; invalid when there is none.
    void applyMeeting(const QString &userId, const QDateTime &until);
    void reset();
    // The emoji pictures depend on the server; call when it changes.
    void refreshImages();

signals:
    void busyChanged();
    void errorTextChanged();
    void changed();
    void meetingBlockedChanged();
    void presetsChanged();

private:
    QJsonObject presetStatus(const QString &key) const;
    void fetchCurrent(std::function<void()> then);
    void takeUser(const QJsonObject &me);
    void beginRequest();
    void endRequest();
    QJsonObject meetingStatus(const QDateTime &until) const;
    bool showsMeeting() const;
    void startMeeting(const QString &userId, const QDateTime &until);
    void endMeeting(const QString &userId);
    void setMeetingBlocked(bool blocked);
    bool replaceable() const;
    // then runs when the server has accepted the change.
    void put(const QJsonObject &status, std::function<void()> then = nullptr);
    void remove(std::function<void()> then = nullptr);
    void accepted(const QJsonObject &status, const std::function<void()> &then);
    void show(const QJsonObject &status);
    void watchExpiry();
    void expire();
    void setErrorText(const QString &text);

    ApiClient *m_api;
    QJsonObject m_current;
    QJsonObject m_expired; // the last one, when it has expired; m_current is empty
    QString m_userId;
    QString m_errorText;
    QTimer m_expiry;
    int m_request = 0;
    int m_pending = 0;
    bool m_absent = false;
    bool m_meetingBlocked = false;
};

#endif // FJORDTALK_CUSTOMSTATUS_H
