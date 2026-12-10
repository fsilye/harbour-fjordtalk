// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "MyProfile.h"
#include "core/EndTime.h"
#include "core/UserDetails.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonObject>

namespace {

const QString MePath = QStringLiteral("/api/v4/users/me");
const QString MyStatusPath = QStringLiteral("/api/v4/users/me/status");

QString statusPath(const QString &userId)
{
    return QStringLiteral("/api/v4/users/%1/status").arg(userId);
}

} // namespace

MyProfile::MyProfile(ApiClient *api, UserDirectory *users, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_users(users)
{
}

bool MyProfile::busy() const
{
    return m_busy;
}

QString MyProfile::errorText() const
{
    return m_errorText;
}

QVariantMap MyProfile::details() const
{
    return m_details;
}

QString MyProfile::status() const
{
    return m_status;
}

// The server rounds the end down to the minute.
QString MyProfile::dndKey() const
{
    if (!m_dndEnd.isValid())
        return QString();
    if (m_choiceEnd.isValid() && qAbs(m_choiceEnd.secsTo(m_dndEnd)) < 60)
        return m_dndChoice;
    return QStringLiteral("custom");
}

QString MyProfile::dndUntil() const
{
    return EndTime::untilText(m_dndEnd, QDateTime::currentDateTime());
}

void MyProfile::setUserId(const QString &userId)
{
    m_userId = userId;
}

void MyProfile::load()
{
    setBusy(true);
    setErrorText(QString());
    const int request = m_request;
    m_api->get(MePath, [this, request](const ApiResponse &response) {
        onMeReply(response, request);
    });
    refreshStatus();
}

void MyProfile::refreshStatus()
{
    if (m_changes > 0)
        return;
    const int request = m_request;
    m_api->get(MyStatusPath, [this, request](const ApiResponse &response) {
        onStatusReply(response, request);
    });
}

// Do Not Disturb without an end; picking it again keeps the end.
void MyProfile::setStatus(const QString &status)
{
    if (status == m_status || m_userId.isEmpty())
        return;
    if (status == QLatin1String("dnd")) {
        setDnd(QString());
        return;
    }
    change(QJsonObject{{QStringLiteral("user_id"), m_userId},
                       {QStringLiteral("status"), status}},
           QDateTime(), QString());
}

// Also when Do Not Disturb is on already: it changes the end.
void MyProfile::setDnd(const QString &key)
{
    if (m_userId.isEmpty())
        return;
    const QDateTime end = EndTime::endFor(key, QDateTime::currentDateTime());
    const qint64 seconds = end.isValid() ? end.toMSecsSinceEpoch() / 1000 : 0;
    change(QJsonObject{{QStringLiteral("user_id"), m_userId},
                       {QStringLiteral("status"), QStringLiteral("dnd")},
                       {QStringLiteral("dnd_end_time"), seconds}},
           end, key);
}

// Shown at once; put back when the server refuses.
void MyProfile::change(const QJsonObject &body, const QDateTime &end, const QString &key)
{
    const QString before = m_status;
    const QDateTime beforeEnd = m_dndEnd;
    const QString beforeKey = dndKey();
    showDnd(key, end);
    showStatus(body.value(QStringLiteral("status")).toString());
    setErrorText(QString());
    ++m_changes;
    const int request = m_request;
    m_api->put(statusPath(m_userId), body,
               [this, request, before, beforeEnd, beforeKey](const ApiResponse &response) {
                   if (request != m_request)
                       return;
                   --m_changes;
                   if (response.ok())
                       return;
                   showDnd(beforeKey, beforeEnd);
                   showStatus(before);
                   setErrorText(tr("Could not change the status: %1").arg(response.error.message));
               });
}

// key: the choice that gave end ("custom" keeps none).
void MyProfile::showDnd(const QString &key, const QDateTime &end)
{
    m_dndChoice = key;
    m_choiceEnd = key == QLatin1String("custom") ? QDateTime() : end;
    m_dndEnd = end;
    emit dndChanged();
}

void MyProfile::clear()
{
    ++m_request;
    m_changes = 0;
    m_details.clear();
    emit detailsChanged();
    showStatus(QString());
    showDndEnd(QDateTime());
    setBusy(false);
    setErrorText(QString());
}

void MyProfile::onMeReply(const ApiResponse &response, int request)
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
    m_details = userDetails(user);
    m_details.insert(QStringLiteral("avatarUrl"),
                     m_users->avatarUrl(user.value(QStringLiteral("id")).toString()));
    emit detailsChanged();
}

void MyProfile::onStatusReply(const ApiResponse &response, int request)
{
    if (request != m_request || m_changes > 0 || !response.ok())
        return;
    const QJsonObject status = response.json.object();
    const QString value = status.value(QStringLiteral("status")).toString();
    const qint64 end = static_cast<qint64>(status.value(QStringLiteral("dnd_end_time")).toDouble());
    showStatus(value);
    showDndEnd(value == QLatin1String("dnd") && end > 0
                   ? QDateTime::fromMSecsSinceEpoch(end * 1000)
                   : QDateTime());
}

void MyProfile::showStatus(const QString &status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}

void MyProfile::showDndEnd(const QDateTime &end)
{
    if (m_dndEnd == end)
        return;
    m_dndEnd = end;
    emit dndChanged();
}

void MyProfile::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void MyProfile::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
