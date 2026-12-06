// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_MYPROFILE_H
#define FJORDTALK_MYPROFILE_H

#include <QJsonObject>
#include <QObject>
#include <QVariantMap>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The logged-in user on the active server, for the About me page: what the
// server knows about them ("details": username, fullName, nickname,
// position, email, avatarUrl; /users/me) and their status: "online",
// "away", "dnd" (Do Not Disturb) or "offline" (/users/me/status).
// setStatus() saves a status the user picks on the server (PUT
// /users/{id}/status, set manually as in Mattermost), which tells every
// device they are logged in on. refreshStatus() picks up a change made
// elsewhere.
//
// "workingHours" (see core/WorkingHours: per weekday, Monday first, on/off,
// start, end, office or home) is kept in the user's profile props on the
// server (PATCH /users/me/patch with all props), so it is the same on
// every device; setWorkingDay() changes one day and saves at once.
// QML: "myProfile".
class MyProfile : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QVariantList workingHours READ workingHours NOTIFY workingHoursChanged)

public:
    MyProfile(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    bool busy() const;
    QString errorText() const;
    QVariantMap details() const;
    QString status() const;
    QVariantList workingHours() const;

    void setUserId(const QString &userId);

    Q_INVOKABLE void load();
    Q_INVOKABLE void refreshStatus();
    // status: "online", "away", "dnd" or "offline".
    Q_INVOKABLE void setStatus(const QString &status);
    // day: 0 = Monday ... 6 = Sunday; values: any of enabled, start, end, place.
    Q_INVOKABLE void setWorkingDay(int day, const QVariantMap &values);

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void detailsChanged();
    void statusChanged();
    void workingHoursChanged();
    // The server has the new working hours (for the custom status).
    void workingHoursSaved();

private:
    void onMeReply(const ApiResponse &response, int request);
    void onStatusReply(const ApiResponse &response, int request);
    void showStatus(const QString &status);
    void saveWorkingHours(const QVariantList &before);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVariantMap m_details;
    QString m_userId;
    QString m_status;
    QJsonObject m_props; // the user's profile props, as last read or saved
    QVariantList m_workingHours;
    QString m_errorText;
    int m_request = 0;  // replies for an earlier user are ignored
    int m_changes = 0;  // status changes under way; refreshes wait for them
    bool m_busy = false;
};

#endif // FJORDTALK_MYPROFILE_H
