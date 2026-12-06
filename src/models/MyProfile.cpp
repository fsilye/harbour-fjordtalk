// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "MyProfile.h"
#include "core/UserDetails.h"
#include "core/WorkingHours.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"

#include <QJsonObject>

namespace {

const QString MePath = QStringLiteral("/api/v4/users/me");
const QString MyStatusPath = QStringLiteral("/api/v4/users/me/status");
const QString PatchMePath = QStringLiteral("/api/v4/users/me/patch");

QString statusPath(const QString &userId)
{
    return QStringLiteral("/api/v4/users/%1/status").arg(userId);
}

} // namespace

MyProfile::MyProfile(ApiClient *api, UserDirectory *users, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_users(users)
    , m_workingHours(WorkingHours::defaults())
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

QVariantList MyProfile::workingHours() const
{
    return m_workingHours;
}

void MyProfile::setWorkingDay(int day, const QVariantMap &values)
{
    // Not before /users/me has answered: saving needs the other props.
    if (day < 0 || day >= m_workingHours.size() || m_userId.isEmpty() || m_details.isEmpty())
        return;
    const QVariantList before = m_workingHours;
    QVariantMap changed = before.at(day).toMap();
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
        changed.insert(it.key(), it.value());
    m_workingHours[day] = WorkingHours::normalized(changed, before.at(day).toMap());
    if (m_workingHours == before)
        return;
    emit workingHoursChanged();
    saveWorkingHours(before);
}

// Mattermost replaces all props on a patch, so the others are sent along.
// Shown at once; put back when the server refuses.
void MyProfile::saveWorkingHours(const QVariantList &before)
{
    QJsonObject props = m_props;
    props.insert(QLatin1String(WorkingHours::PropKey), WorkingHours::toJson(m_workingHours));
    m_props = props;
    setErrorText(QString());
    const int request = m_request;
    const QJsonObject body{{QStringLiteral("props"), props}};
    m_api->put(PatchMePath, body, [this, request, before](const ApiResponse &response) {
        if (request != m_request)
            return;
        if (response.ok()) {
            emit workingHoursSaved();
            return;
        }
        m_workingHours = before;
        m_props.insert(QLatin1String(WorkingHours::PropKey), WorkingHours::toJson(before));
        emit workingHoursChanged();
        setErrorText(tr("Could not save the working hours: %1").arg(response.error.message));
    });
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

// Shown at once; put back when the server refuses.
void MyProfile::setStatus(const QString &status)
{
    if (status == m_status || m_userId.isEmpty())
        return;
    const QString before = m_status;
    showStatus(status);
    setErrorText(QString());
    ++m_changes;
    const int request = m_request;
    const QJsonObject body{{QStringLiteral("user_id"), m_userId},
                           {QStringLiteral("status"), status}};
    m_api->put(statusPath(m_userId), body, [this, request, before](const ApiResponse &response) {
        if (request != m_request)
            return;
        --m_changes;
        if (response.ok())
            return;
        showStatus(before);
        setErrorText(tr("Could not change the status: %1").arg(response.error.message));
    });
}

void MyProfile::clear()
{
    ++m_request;
    m_changes = 0;
    m_details.clear();
    emit detailsChanged();
    m_props = QJsonObject();
    m_workingHours = WorkingHours::defaults();
    emit workingHoursChanged();
    showStatus(QString());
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
    m_props = user.value(QStringLiteral("props")).toObject();
    m_workingHours = WorkingHours::fromJson(
        m_props.value(QLatin1String(WorkingHours::PropKey)).toString());
    emit workingHoursChanged();
}

void MyProfile::onStatusReply(const ApiResponse &response, int request)
{
    if (request != m_request || m_changes > 0 || !response.ok())
        return;
    showStatus(response.json.object().value(QStringLiteral("status")).toString());
}

void MyProfile::showStatus(const QString &status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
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
