// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelActions.h"
#include "core/RandomBytes.h"
#include "network/ApiClient.h"

#include <QUrl>

namespace {

QString encoded(const QString &id)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(id));
}

QString membersPath(const QString &channelId)
{
    return QStringLiteral("/api/v4/channels/%1/members").arg(encoded(channelId));
}

bool allowed(QChar c)
{
    return (c >= QLatin1Char('a') && c <= QLatin1Char('z'))
           || (c >= QLatin1Char('0') && c <= QLatin1Char('9')) || c == QLatin1Char('_');
}

QString trimmed(QString name)
{
    while (name.endsWith(QLatin1Char('-')))
        name.chop(1);
    return name;
}

} // namespace

ChannelActions::ChannelActions(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

bool ChannelActions::busy() const
{
    return m_busy;
}

void ChannelActions::setUserId(const QString &userId)
{
    m_userId = userId;
    cancel();
}

QString ChannelActions::urlName(const QString &displayName)
{
    QString source = displayName.toLower();
    source.replace(QChar(0xe6), QLatin1String("ae")).replace(QChar(0xf8), QLatin1String("o"))
        .replace(QChar(0xe5), QLatin1String("a")).replace(QChar(0xdf), QLatin1String("ss"));
    QString name;
    for (const QChar c : source.normalized(QString::NormalizationForm_D)) {
        if (allowed(c))
            name.append(c);
        else if (!c.isMark() && !name.isEmpty() && !name.endsWith(QLatin1Char('-')))
            name.append(QLatin1Char('-'));
    }
    name = trimmed(trimmed(name).left(MaxNameLength));
    return name.size() < 2 ? randomName() : name;
}

void ChannelActions::join(const QString &channelId, const QString &displayName)
{
    if (m_busy)
        return;
    const int request = begin();
    m_api->post(membersPath(channelId), QJsonObject{{QStringLiteral("user_id"), m_userId}},
                [this, request, channelId, displayName](const ApiResponse &response) {
                    if (!current(request))
                        return;
                    if (response.ok())
                        emit opened(channelId, displayName, QStringLiteral("O"));
                    else
                        emit failed(tr("Could not join the channel: %1").arg(response.error.message));
                });
}

void ChannelActions::create(const QString &teamId, const QString &displayName,
                            const QString &purpose, bool isPrivate)
{
    if (m_busy || displayName.trimmed().isEmpty())
        return;
    const int request = begin();
    const QJsonObject body{{QStringLiteral("team_id"), teamId},
                           {QStringLiteral("name"), urlName(displayName)},
                           {QStringLiteral("display_name"), displayName.trimmed()},
                           {QStringLiteral("purpose"), purpose.trimmed()},
                           {QStringLiteral("type"), isPrivate ? QStringLiteral("P")
                                                              : QStringLiteral("O")}};
    m_api->post(QStringLiteral("/api/v4/channels"), body,
                [this, request](const ApiResponse &response) { onCreated(response, request); });
}

void ChannelActions::leave(const QString &channelId, const QString &displayName)
{
    if (m_busy)
        return;
    const int request = begin();
    m_api->deleteResource(membersPath(channelId) + QLatin1Char('/') + encoded(m_userId),
                          [this, request, channelId, displayName](const ApiResponse &response) {
                              if (!current(request))
                                  return;
                              if (response.ok())
                                  emit left(channelId, displayName);
                              else
                                  emit failed(tr("Could not leave the channel: %1")
                                                  .arg(response.error.message));
                          });
}

void ChannelActions::cancel()
{
    ++m_request;
    setBusy(false);
}

int ChannelActions::begin()
{
    setBusy(true);
    return ++m_request;
}

// An answer to the latest request; then it is not busy any more.
bool ChannelActions::current(int request)
{
    if (request != m_request)
        return false;
    setBusy(false);
    return true;
}

void ChannelActions::onCreated(const ApiResponse &response, int request)
{
    if (!current(request))
        return;
    const QJsonObject channel = response.json.object();
    const QString channelId = channel.value(QStringLiteral("id")).toString();
    if (!response.ok() || channelId.isEmpty()) {
        emit failed(tr("Could not create the channel: %1").arg(response.error.message));
        return;
    }
    emit opened(channelId, channel.value(QStringLiteral("display_name")).toString(),
                channel.value(QStringLiteral("type")).toString());
}

// 26 lowercase letters and digits, like the ids of Mattermost.
QString ChannelActions::randomName()
{
    static const char digits[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    const QByteArray bytes = randomBytes(26);
    QString name;
    for (const char byte : bytes)
        name.append(QLatin1Char(digits[static_cast<unsigned char>(byte) % 36]));
    return name;
}

void ChannelActions::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
