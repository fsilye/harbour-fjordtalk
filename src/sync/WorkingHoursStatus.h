// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_WORKINGHOURSSTATUS_H
#define FJORDTALK_WORKINGHOURSSTATUS_H

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <functional>

class ApiClient;
struct ApiResponse;

// Keeps the user's Mattermost custom status in step with their working
// hours (core/WorkingHours, in the profile props) on the active server:
// during working hours "🏢 At the office until 16:00" or "🏡 Working
// from home until 16:00", set to expire at the end time (so the server
// clears it even when FjordTalk is not running); outside them it is
// cleared. A custom status the user set themselves is never touched: only
// the one FjordTalk set last (remembered per server and user in
// settings.conf) is replaced or cleared.
//
// The status follows too: when a time outside working hours begins (before
// work, after work, a day off) and the user is Online, it is set to Away -
// once per such period, so the user can still choose Online then. When
// work begins again and the user is still on the Away FjordTalk set, it
// goes back to Online. Do Not Disturb and Offline are never changed.
// (GET/PUT /users/me/status, /users/{id}/status.)
//
// sync() reads /users/me (working hours and current custom status) and
// applies; it runs on login and server switch (start()), when the working
// hours were saved, every ResyncMinutes, and when a working period starts
// or ends (checked every minute). PUT/DELETE /users/me/status/custom.
class WorkingHoursStatus : public QObject
{
    Q_OBJECT

public:
    static constexpr int ResyncMinutes = 15;

    explicit WorkingHoursStatus(ApiClient *api, QObject *parent = nullptr);

    // Begins (again) for the active server's user; stop() when logged out.
    void start();
    void stop();

public slots:
    void sync();

private:
    void onMe(const ApiResponse &response, int request);
    // The custom status for now: empty when not working.
    QJsonObject wanted() const;
    QString wantedKey() const;
    // Which time outside working hours it is ("<date>:before", ":after",
    // ":off"); empty during working hours.
    QString offPeriod() const;
    QString periodKey() const;
    void applyPresence();
    void onPresence(const ApiResponse &response, int request);
    void putPresence(const QString &status, std::function<void()> done);
    void checkPeriod();
    void apply(const QJsonObject &current);
    QString settingsKey(const QString &group = QStringLiteral("workingHoursStatus")) const;
    QJsonObject lastSet() const;
    void rememberSet(const QJsonObject &status);
    QVariant stored(const QString &group) const;
    void store(const QString &group, const QVariant &value);

    ApiClient *m_api;
    QTimer m_resync;
    QTimer m_minute;
    QVariantList m_hours;
    QString m_userId;
    QString m_periodKey; // periodKey() when last applied
    int m_request = 0;
};

#endif // FJORDTALK_WORKINGHOURSSTATUS_H
