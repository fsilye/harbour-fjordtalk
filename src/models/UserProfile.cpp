// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "UserProfile.h"
#include "core/UserDetails.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonObject>
#include <QLocale>
#include <QTimeZone>
#include <QUrl>

UserProfile::UserProfile(ApiClient *api, UserDirectory *users, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_users(users)
{
}

bool UserProfile::busy() const
{
    return m_busy;
}

QString UserProfile::errorText() const
{
    return m_errorText;
}

QVariantMap UserProfile::details() const
{
    return m_details;
}

void UserProfile::setUserId(const QString &userId)
{
    m_userId = userId;
    clear();
}

void UserProfile::load(const QString &userId)
{
    const int request = ++m_request;
    m_details = QVariantMap{{QStringLiteral("userId"), userId},
                            {QStringLiteral("self"), userId == m_userId}};
    emit detailsChanged();
    setErrorText(QString());
    setBusy(true);
    m_api->get(QStringLiteral("/api/v4/users/")
                   + QString::fromLatin1(QUrl::toPercentEncoding(userId)),
               [this, request](const ApiResponse &response) { onUser(response, request); });
}

QString UserProfile::localTime(const QString &zone, const QDateTime &now) const
{
    const QTimeZone timeZone(zone.toUtf8());
    if (zone.isEmpty() || !timeZone.isValid())
        return QString();
    const QDateTime utc = (now.isValid() ? now : QDateTime::currentDateTime()).toUTC();
    const QDateTime there = utc.toTimeZone(timeZone);
    const QString time = QLocale().toString(there.time(), QLocale::ShortFormat) + QLatin1Char(' ')
                         + timeZone.abbreviation(there);
    const int seconds = timeZone.offsetFromUtc(utc) - utc.toLocalTime().offsetFromUtc();
    const QString apart = difference(seconds);
    return apart.isEmpty() ? time : time + QStringLiteral(" (") + apart + QLatin1Char(')');
}

void UserProfile::clear()
{
    ++m_request;
    m_details.clear();
    emit detailsChanged();
    setErrorText(QString());
    setBusy(false);
}

void UserProfile::onUser(const ApiResponse &response, int request)
{
    if (request != m_request)
        return;
    setBusy(false);
    if (!response.ok()) {
        setErrorText(response.error.message);
        return;
    }
    const QJsonObject user = response.json.object();
    m_users->remember(user);
    const QVariantMap found = userDetails(user);
    for (auto it = found.constBegin(); it != found.constEnd(); ++it)
        m_details.insert(it.key(), it.value());
    m_details.insert(QStringLiteral("avatarUrl"),
                     m_users->avatarUrl(user.value(QStringLiteral("id")).toString()));
    emit detailsChanged();
}

// Only whole hours; nothing when it is the same as on the phone.
QString UserProfile::difference(int seconds) const
{
    if (seconds == 0 || seconds % 3600 != 0)
        return QString();
    const int hours = qAbs(seconds) / 3600;
    return seconds > 0 ? tr("%n hour(s) ahead", "", hours) : tr("%n hour(s) behind", "", hours);
}

void UserProfile::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void UserProfile::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
