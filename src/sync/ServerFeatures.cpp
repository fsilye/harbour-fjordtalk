// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ServerFeatures.h"
#include "network/ApiClient.h"

#include <QJsonObject>

namespace {

const QString ConfigPath = QStringLiteral("/api/v4/config/client?format=old");
const QString LicensePath = QStringLiteral("/api/v4/license/client?format=old");

bool isOn(const ApiResponse &response, const char *key)
{
    return response.ok()
           && response.json.object().value(QLatin1String(key)).toString()
                  == QLatin1String("true");
}

} // namespace

ServerFeatures::ServerFeatures(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

bool ServerFeatures::scheduledMessages() const
{
    return m_scheduledMessages;
}

bool ServerFeatures::messagePriority() const
{
    return m_messagePriority;
}

void ServerFeatures::setUserId(const QString &userId)
{
    ++m_generation;
    m_userId = userId;
    m_known = false;
    m_checking = false;
    set(false, false);
}

void ServerFeatures::check()
{
    if (m_known || m_checking || m_userId.isEmpty())
        return;
    m_checking = true;
    const int generation = m_generation;
    m_api->get(ConfigPath, [this, generation](const ApiResponse &response) {
        if (generation == m_generation)
            onConfig(response);
    });
}

void ServerFeatures::onConfig(const ApiResponse &response)
{
    if (response.ok())
        set(m_scheduledMessages, isOn(response, "PostPriority"));
    if (isOn(response, "ScheduledPosts")) {
        checkLicense();
        return;
    }
    m_checking = false;
    m_known = response.ok();
}

void ServerFeatures::checkLicense()
{
    const int generation = m_generation;
    m_api->get(LicensePath, [this, generation](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        m_checking = false;
        m_known = response.ok();
        set(isOn(response, "IsLicensed"), m_messagePriority);
    });
}

void ServerFeatures::set(bool scheduledMessages, bool messagePriority)
{
    if (scheduledMessages == m_scheduledMessages && messagePriority == m_messagePriority)
        return;
    m_scheduledMessages = scheduledMessages;
    m_messagePriority = messagePriority;
    emit changed();
}
