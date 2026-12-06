// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelConversion.h"
#include "core/ChannelName.h"
#include "network/ApiClient.h"

#include <QJsonObject>

ChannelConversion::ChannelConversion(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

bool ChannelConversion::busy() const
{
    return m_busy;
}

QString ChannelConversion::errorText() const
{
    return m_errorText;
}

// The fallback URL name uses the start of the channel id, which is
// lower-case letters and digits.
void ChannelConversion::convert(const QString &channelId, const QString &teamId,
                                const QString &displayName)
{
    const QString title = displayName.trimmed();
    if (m_busy || channelId.isEmpty() || teamId.isEmpty() || title.isEmpty())
        return;
    setBusy(true);
    setErrorText(QString());
    const QString name = channelNameFor(title, QStringLiteral("group-") + channelId.left(8));
    const QJsonObject body{{QStringLiteral("channel_id"), channelId},
                           {QStringLiteral("team_id"), teamId},
                           {QStringLiteral("name"), name},
                           {QStringLiteral("display_name"), title}};
    const int request = ++m_request;
    m_api->post(QStringLiteral("/api/v4/channels/%1/convert_to_channel").arg(channelId), body,
                [this, request, teamId](const ApiResponse &response) {
                    onReply(response, request, teamId);
                });
}

void ChannelConversion::clear()
{
    ++m_request;
    setBusy(false);
    setErrorText(QString());
}

void ChannelConversion::onReply(const ApiResponse &response, int request, const QString &teamId)
{
    if (request != m_request)
        return;
    setBusy(false);
    if (!response.ok()) {
        setErrorText(tr("Could not convert the chat: %1").arg(response.error.message));
        return;
    }
    const QJsonObject channel = response.json.object();
    emit converted(channel.value(QStringLiteral("id")).toString(), teamId,
                   channel.value(QStringLiteral("display_name")).toString());
}

void ChannelConversion::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void ChannelConversion::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
