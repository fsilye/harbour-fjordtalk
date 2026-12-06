// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CUSTOMSTATUS_H
#define FJORDTALK_CUSTOMSTATUS_H

#include <QDateTime>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>

#include <functional>

class ApiClient;
struct ApiResponse;

// The user's Mattermost custom status on the active server (emoji and
// text, props.customStatus of /users/me), for About me. setPreset() sets
// one of the presets - "office" (In office), "home" (Home Office), "sick"
// (Out sick), "vacation" (Vacation) - with PUT /users/me/status/custom;
// clear() removes it (DELETE).
//
// setCustom() sets any emoji and text the user chose.
//
// applyLocation() is for the geofence (GeoFence): the work place is linked
// to In office and home to Home Office. "office" or "home" sets that
// preset, "" (elsewhere) clears it - but only while there is no custom
// status or it is one of those two: Out sick, Vacation or a custom text
// are never replaced.
//
// applyAbsence() is for an absence in Nextcloud (NextcloudStatus): it sets
// Vacation under the same condition, once per absence, and clears Vacation
// when the absence is over. The location changes nothing meanwhile.
//
// applyMeeting() is for a meeting in the calendar (MeetingStatus): it sets
// In a meeting under the same condition, once per meeting, expiring at its
// end - Mattermost then hides it by itself. Afterwards the In office or
// Home Office from before comes back. The location changes nothing
// meanwhile. meetingBlocked tells that another status was kept instead.
// QML: "customStatus".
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
    bool meetingBlocked() const;
    QVariantList presets() const;

    Q_INVOKABLE void load();
    Q_INVOKABLE void setPreset(const QString &key);
    // emoji: short name (e.g. "coffee"), may be empty; text: may be empty.
    Q_INVOKABLE void setCustom(const QString &emoji, const QString &text);
    Q_INVOKABLE void clear();

public slots:
    // place: "office", "home" or "" (neither).
    void applyLocation(const QString &place);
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
    QJsonObject meetingStatus(const QDateTime &until) const;
    bool showsMeeting() const;
    void startMeeting(const QString &userId, const QDateTime &until);
    void endMeeting(const QString &userId);
    void setMeetingBlocked(bool blocked);
    bool locationOwned() const;
    // then runs when the server has accepted the change.
    void put(const QJsonObject &status, std::function<void()> then = nullptr);
    void remove(std::function<void()> then = nullptr);
    void show(const QJsonObject &status);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    QJsonObject m_current;
    QJsonObject m_expired; // the last one, when it has expired; m_current is empty
    QString m_userId;
    QString m_errorText;
    int m_request = 0;
    int m_pending = 0;
    bool m_absent = false;
    bool m_meeting = false; // a meeting is under way
    bool m_meetingBlocked = false;
};

#endif // FJORDTALK_CUSTOMSTATUS_H
