// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_WORKINGHOURSSTATUS_H
#define FJORDTALK_WORKINGHOURSSTATUS_H

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>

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
    void checkPeriod();
    void apply(const QJsonObject &current);
    QString settingsKey() const;
    QJsonObject lastSet() const;
    void rememberSet(const QJsonObject &status);

    ApiClient *m_api;
    QTimer m_resync;
    QTimer m_minute;
    QVariantList m_hours;
    QString m_userId;
    QString m_periodKey; // wantedKey() when last applied
    int m_request = 0;
};

#endif // FJORDTALK_WORKINGHOURSSTATUS_H
