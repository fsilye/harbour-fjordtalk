// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "UserStatuses.h"
#include "network/ApiClient.h"

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonObject>

namespace {

const QString StatusesByIdsPath = QStringLiteral("/api/v4/users/status/ids");

bool inFront()
{
    return QGuiApplication::applicationState() == Qt::ApplicationActive;
}

} // namespace

UserStatuses::UserStatuses(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
    m_soon.setSingleShot(true);
    m_soon.setInterval(300);
    connect(&m_soon, &QTimer::timeout, this, &UserStatuses::fetchNew);
    m_refresh.setInterval(RefreshSeconds * 1000);
    connect(&m_refresh, &QTimer::timeout, this, &UserStatuses::refresh);
    if (qGuiApp)
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
                &UserStatuses::followApplication);
}

int UserStatuses::revision() const
{
    return m_revision;
}

QString UserStatuses::status(const QString &userId) const
{
    return m_statuses.value(userId);
}

void UserStatuses::watch(const QString &userId)
{
    if (userId.isEmpty() || m_watched.contains(userId))
        return;
    m_watched.insert(userId);
    m_new.append(userId);
    m_soon.start();
    if (!m_refresh.isActive() && inFront())
        m_refresh.start();
}

QString UserStatuses::track(const QString &userId)
{
    watch(userId);
    return status(userId);
}

void UserStatuses::setStatus(const QString &userId, const QString &status)
{
    if (userId.isEmpty() || status.isEmpty() || m_statuses.value(userId) == status)
        return;
    m_statuses.insert(userId, status);
    ++m_revision;
    emit changed();
}

void UserStatuses::clear()
{
    ++m_generation;
    m_watched.clear();
    m_new.clear();
    m_soon.stop();
    m_refresh.stop();
    if (!m_statuses.isEmpty()) {
        m_statuses.clear();
        ++m_revision;
        emit changed();
    }
}

void UserStatuses::refresh()
{
    m_new.clear();
    fetch(m_watched.toList());
}

void UserStatuses::fetchNew()
{
    const QStringList ids = m_new;
    m_new.clear();
    fetch(ids);
}

void UserStatuses::fetch(const QStringList &userIds)
{
    if (userIds.isEmpty() || !m_api->server().isValid())
        return;
    const int generation = m_generation;
    for (int i = 0; i < userIds.size(); i += BatchSize) {
        m_api->post(StatusesByIdsPath, QJsonArray::fromStringList(userIds.mid(i, BatchSize)),
                    [this, generation](const ApiResponse &response) {
                        store(response, generation);
                    });
    }
}

void UserStatuses::store(const ApiResponse &response, int generation)
{
    if (generation != m_generation || !response.ok())
        return;
    bool any = false;
    for (const QJsonValue &value : response.json.array()) {
        const QJsonObject object = value.toObject();
        const QString userId = object.value(QStringLiteral("user_id")).toString();
        const QString status = object.value(QStringLiteral("status")).toString();
        if (userId.isEmpty() || status.isEmpty() || m_statuses.value(userId) == status)
            continue;
        m_statuses.insert(userId, status);
        any = true;
    }
    if (any) {
        ++m_revision;
        emit changed();
    }
}

// Only while the app is in front: no requests from the background. Coming
// back, the statuses may be old, so they are asked for at once.
void UserStatuses::followApplication()
{
    if (!inFront()) {
        m_refresh.stop();
        return;
    }
    if (!m_watched.isEmpty()) {
        refresh();
        m_refresh.start();
    }
}
