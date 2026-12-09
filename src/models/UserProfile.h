// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_USERPROFILE_H
#define FJORDTALK_USERPROFILE_H

#include <QDateTime>
#include <QObject>
#include <QVariantMap>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// Another user's profile, for UserProfilePage (GET /api/v4/users/{id}).
// "details" holds what userDetails() gives, plus userId, avatarUrl and self
// (the user's own profile). localTime() tells the time where they are.
// QML: "userProfile".
class UserProfile : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)

public:
    UserProfile(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    bool busy() const;
    QString errorText() const;
    QVariantMap details() const;
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &userId);

    // The time in a time zone (IANA name), e.g. "14:05 CET", with how far it
    // is ahead of or behind the phone in whole hours; empty for an unknown
    // zone. now: for tests; invalid means now.
    Q_INVOKABLE QString localTime(const QString &zone, const QDateTime &now = QDateTime()) const;

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void detailsChanged();

private:
    void onUser(const ApiResponse &response, int request);
    QString difference(int seconds) const;
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QString m_userId;
    QVariantMap m_details;
    QString m_errorText;
    int m_request = 0; // answers about an earlier user are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_USERPROFILE_H
