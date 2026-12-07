// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AutoAway.h"
#include "auth/AccountStore.h"
#include "network/ApiClient.h"

#include <QJsonObject>
#include <QSettings>

namespace {

const QString MyStatusPath = QStringLiteral("/api/v4/users/me/status");
const QString AwayPeriodKey = QStringLiteral("awayPeriod");
const QString AwaySetKey = QStringLiteral("awaySet");

QString statusIn(const ApiResponse &response)
{
    return response.json.object().value(QStringLiteral("status")).toString();
}

} // namespace

AutoAway::AutoAway(ApiClient *api, const QString &userId, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_userId(userId)
{
}

bool AutoAway::busy() const
{
    return m_busy;
}

QString AutoAway::errorText() const
{
    return m_errorText;
}

void AutoAway::apply(const QString &offPeriod)
{
    if (m_busy) {
        m_next = offPeriod;
        m_hasNext = true;
        return;
    }
    const bool done = offPeriod.isEmpty() ? !stored(AwaySetKey).toBool()
                                          : stored(AwayPeriodKey).toString() == offPeriod;
    if (done) {
        m_errorText.clear();
        return;
    }
    m_busy = true;
    emit busyChanged();
    m_api->get(MyStatusPath, [this, offPeriod](const ApiResponse &response) {
        onStatus(response, offPeriod);
    });
}

// A server with user statuses turned off answers without a status.
void AutoAway::onStatus(const ApiResponse &response, const QString &offPeriod)
{
    const bool off = !offPeriod.isEmpty();
    const QString status = statusIn(response);
    if (!response.ok()) {
        finish(tr("Could not read the status: %1").arg(response.error.message));
    } else if (status.isEmpty()) {
        finish(tr("The server does not use statuses."));
    } else if (status == (off ? QLatin1String("online") : QLatin1String("away"))) {
        change(off ? QStringLiteral("away") : QStringLiteral("online"), offPeriod);
    } else {
        if (!off)
            store(AwaySetKey, false); // the user chose another status meanwhile
        finish();
    }
}

void AutoAway::change(const QString &status, const QString &offPeriod)
{
    const QJsonObject body{{QStringLiteral("user_id"), m_userId},
                           {QStringLiteral("status"), status}};
    m_api->put(QStringLiteral("/api/v4/users/%1/status").arg(m_userId), body,
               [this, status, offPeriod](const ApiResponse &response) {
                   onChanged(response, status, offPeriod);
               });
}

// The answer has the status the server now gives to all the user's apps;
// what it did not save is tried again at the next check.
void AutoAway::onChanged(const ApiResponse &response, const QString &status,
                         const QString &offPeriod)
{
    if (!response.ok()) {
        finish(tr("Could not change the status: %1").arg(response.error.message));
        return;
    }
    if (statusIn(response) != status) {
        finish(tr("The server did not save the status."));
        return;
    }
    store(AwayPeriodKey, offPeriod);
    store(AwaySetKey, !offPeriod.isEmpty());
    finish();
}

void AutoAway::finish(const QString &errorText)
{
    m_errorText = errorText;
    m_busy = false;
    if (m_hasNext) {
        m_hasNext = false;
        apply(m_next);
    }
    if (!m_busy)
        emit busyChanged();
}

QVariant AutoAway::stored(const QString &key) const
{
    return QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
        .value(QStringLiteral("nextcloudStatus/%1/%2").arg(m_userId, key));
}

void AutoAway::store(const QString &key, const QVariant &value)
{
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
        .setValue(QStringLiteral("nextcloudStatus/%1/%2").arg(m_userId, key), value);
}
