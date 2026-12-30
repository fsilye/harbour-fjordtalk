// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// How a command's goto_location is followed follows Mattermost Mobile
// (app/hooks/handle_send_message.ts, Copyright (c) 2015-present Mattermost,
// Inc., Apache-2.0): not after /leave, which goes back to the chat list.

#include "CommandRunner.h"
#include "core/SafeLink.h"
#include "core/SlashCommand.h"
#include "network/ApiClient.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <QUrl>

namespace {

QString stringAt(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString encoded(const QString &text)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(text));
}

} // namespace

CommandRunner::CommandRunner(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

bool CommandRunner::busy() const
{
    return m_busy;
}

void CommandRunner::setUserId(const QString &userId)
{
    m_userId = userId;
    cancel();
}

bool CommandRunner::isCommand(const QString &message) const
{
    return SlashCommand::isCommand(message);
}

void CommandRunner::run(const QString &message, const QString &channelId,
                        const QString &channelType, const QString &teamId,
                        const QString &rootId)
{
    if (m_busy || !isCommand(message))
        return;
    const int request = ++m_request;
    setBusy(true);
    const QJsonObject args{{QStringLiteral("command"), SlashCommand::normalized(message)},
                           {QStringLiteral("channel_id"), channelId},
                           {QStringLiteral("team_id"), teamId},
                           {QStringLiteral("root_id"), rootId},
                           {QStringLiteral("parent_id"), rootId}};
    const bool teamless = channelType == QLatin1String("D") || channelType == QLatin1String("G");
    if (!teamless || !teamId.isEmpty()) {
        runInTeam(args, request);
        return;
    }
    m_api->get(QStringLiteral("/api/v4/users/me/teams"), [this, args, request](const ApiResponse &response) {
        QJsonObject withTeam = args;
        withTeam.insert(QStringLiteral("team_id"), stringAt(response.json.array().at(0).toObject(), "id"));
        if (request == m_request)
            runInTeam(withTeam, request);
    });
}

void CommandRunner::cancel()
{
    ++m_request;
    setBusy(false);
}

void CommandRunner::runInTeam(const QJsonObject &args, int request)
{
    m_api->post(QStringLiteral("/api/v4/commands/execute"), args,
                [this, args, request](const ApiResponse &response) { onRun(response, args, request); });
}

void CommandRunner::onRun(const ApiResponse &response, const QJsonObject &args, int request)
{
    if (request != m_request)
        return;
    if (!response.ok()) {
        setBusy(false);
        emit failed(tr("Could not run the command: %1").arg(response.error.message));
        return;
    }
    const QString location = stringAt(response.json.object(), "goto_location");
    const QString trigger = SlashCommand::trigger(stringAt(args, "command"));
    if (location.isEmpty() || trigger == QLatin1String("/leave"))
        finish(args, request);
    else
        goTo(location, args, request);
}

// A chat by its link on the server: <team>/channels/<name> or
// <team>/messages/@<username>.
void CommandRunner::goTo(const QString &location, const QJsonObject &args, int request)
{
    static const QRegularExpression channel(QStringLiteral("^/([^/]+)/channels/([^/?#]+)/?$"));
    static const QRegularExpression direct(QStringLiteral("^/([^/]+)/messages/@([^/?#]+)/?$"));
    const QString path = pathOnServer(location);
    QRegularExpressionMatch match = channel.match(path);
    if (match.hasMatch()) {
        openChannel(match.captured(1), match.captured(2), args, request);
        return;
    }
    match = direct.match(path);
    if (match.hasMatch()) {
        openDirect(match.captured(2), args, request);
        return;
    }
    if (path.isEmpty() && SafeLink::canOpen(location))
        emit linkFound(location);
    finish(args, request);
}

// Empty for a link elsewhere.
QString CommandRunner::pathOnServer(const QString &location) const
{
    if (location.startsWith(QLatin1Char('/')) && !location.startsWith(QLatin1String("//")))
        return location;
    const QUrl url(location);
    const QUrl server = m_api->server();
    QString base = server.path();
    while (base.endsWith(QLatin1Char('/')))
        base.chop(1);
    if (url.host().compare(server.host(), Qt::CaseInsensitive) != 0
        || !url.path().startsWith(base + QLatin1Char('/')))
        return QString();
    return url.path().mid(base.size());
}

void CommandRunner::openChannel(const QString &teamName, const QString &name,
                                const QJsonObject &args, int request)
{
    const QString path = QStringLiteral("/api/v4/teams/name/%1/channels/name/%2")
                             .arg(encoded(teamName), encoded(name));
    m_api->get(path, [this, args, request](const ApiResponse &response) {
        if (request != m_request)
            return;
        const QJsonObject channel = response.json.object();
        const QString id = stringAt(channel, "id");
        if (response.ok() && !id.isEmpty()) {
            const QString shown = stringAt(channel, "display_name");
            emit opened(id, shown.isEmpty() ? stringAt(channel, "name") : shown,
                        stringAt(channel, "type"), stringAt(channel, "team_id"));
        }
        finish(args, request);
    });
}

void CommandRunner::openDirect(const QString &username, const QJsonObject &args, int request)
{
    m_api->get(QStringLiteral("/api/v4/users/username/") + encoded(username),
               [this, username, args, request](const ApiResponse &response) {
                   if (request != m_request)
                       return;
                   const QString id = stringAt(response.json.object(), "id");
                   if (!response.ok() || id.isEmpty()) {
                       finish(args, request);
                       return;
                   }
                   m_api->post(QStringLiteral("/api/v4/channels/direct"), QJsonArray{m_userId, id},
                               [this, username, args, request](const ApiResponse &answer) {
                                   onDirect(answer, username, args, request);
                               });
               });
}

void CommandRunner::onDirect(const ApiResponse &response, const QString &username,
                             const QJsonObject &args, int request)
{
    if (request != m_request)
        return;
    const QString id = stringAt(response.json.object(), "id");
    if (response.ok() && !id.isEmpty())
        emit opened(id, username, QStringLiteral("D"), stringAt(args, "team_id"));
    finish(args, request);
}

void CommandRunner::finish(const QJsonObject &args, int request)
{
    if (request != m_request)
        return;
    setBusy(false);
    emit done(SlashCommand::trigger(stringAt(args, "command")), stringAt(args, "channel_id"),
              stringAt(args, "root_id"));
}

void CommandRunner::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
