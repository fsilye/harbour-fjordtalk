// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CallsWatcher.h"
#include "network/ApiClient.h"
#include "network/UserDirectory.h"
#include "core/CallPageWriter.h"

#include <QGuiApplication>
#include <QDateTime>
#include <QDir>
#include <QStandardPaths>
#include <QJsonArray>
#include <QLocale>
#include <QSet>

namespace {

const QString PluginsPath = QStringLiteral("/api/v4/plugins/webapp");
// The newer id first, as Mattermost Mobile looks for them.
const QStringList PluginIds = {QStringLiteral("com.mattermost.calls_v2"),
                               QStringLiteral("com.mattermost.calls")};

QString stringAt(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

bool inFront()
{
    return QGuiApplication::applicationState() == Qt::ApplicationActive;
}

QString clockTime(double ms)
{
    return QLocale().toString(QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(ms)).time(),
                              QLocale::ShortFormat);
}

int majorVersion(const QString &version)
{
    return version.section(QLatin1Char('.'), 0, 0).toInt();
}

} // namespace

CallsWatcher::CallsWatcher(ApiClient *api, UserDirectory *users, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_users(users)
{
    m_refresh.setInterval(RefreshSeconds * 1000);
    connect(&m_refresh, &QTimer::timeout, this, &CallsWatcher::refresh);
    if (qGuiApp)
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
                &CallsWatcher::followApplication);
}

bool CallsWatcher::available() const
{
    return !m_pluginId.isEmpty();
}

QString CallsWatcher::version() const
{
    return m_version;
}

QString CallsWatcher::transport() const
{
    if (m_pluginId.isEmpty())
        return QString();
    return majorVersion(m_version) >= 2 ? QStringLiteral("livekit") : QStringLiteral("rtcd");
}

int CallsWatcher::revision() const
{
    return m_revision;
}

void CallsWatcher::setUserId(const QString &userId)
{
    m_userId = userId;
}

bool CallsWatcher::inCall(const QString &channelId) const
{
    return m_calls.contains(channelId);
}

double CallsWatcher::startedAt(const QString &channelId) const
{
    return m_calls.value(channelId).startAt;
}

QString CallsWatcher::threadId(const QString &channelId) const
{
    return m_calls.value(channelId).threadId;
}

int CallsWatcher::peopleCount(const QString &channelId) const
{
    return usersIn(m_calls.value(channelId)).size();
}

QString CallsWatcher::peopleText(const QString &channelId) const
{
    return namesText(usersIn(m_calls.value(channelId)));
}

QString CallsWatcher::namesText(const QStringList &userIds) const
{
    QStringList names;
    bool you = false;
    for (const QString &id : userIds) {
        if (id == m_userId) {
            you = true;
            continue;
        }
        const QString name = m_users->username(id);
        if (!name.isEmpty())
            names.append(name);
    }
    names.sort();
    const int MaxNames = 2;
    const int others = names.size() - MaxNames;
    if (others > 0)
        names = names.mid(0, MaxNames);
    if (you)
        names.append(tr("you"));
    if (others > 0)
        names.append(tr("%n other(s)", nullptr, others));
    if (names.isEmpty())
        return QString();
    if (names.size() == 1)
        return names.first();
    const QString last = names.takeLast();
    return tr("%1 and %2").arg(names.join(QStringLiteral(", ")), last);
}

QVariantMap CallsWatcher::card(const QString &channelId, const QString &postId,
                               const QVariantMap &call, bool own, const QString &author) const
{
    const double startAt = call.value(QStringLiteral("startAt")).toDouble();
    const double endAt = call.value(QStringLiteral("endAt")).toDouble();
    const QString status = call.value(QStringLiteral("status")).toString();
    const QString name = call.value(QStringLiteral("title")).toString();
    const auto found = m_calls.constFind(channelId);
    // The call going on is this post's when its thread is the post; older
    // servers may not say, then the newest post without an end is taken.
    const bool active = endAt <= 0 && found != m_calls.constEnd()
                        && (found->threadId == postId || found->threadId.isEmpty());

    QString title;
    QStringList details;
    if (!name.isEmpty())
        details.append(name);
    if (active) {
        const int people = usersIn(*found).size();
        if (status == QLatin1String("calling") && people <= 1)
            title = own ? tr("Calling...") : tr("Incoming call...");
        else
            title = own ? tr("You started a call") : tr("%1 started a call").arg(author);
        details.append(clockTime(found->startAt > 0 ? found->startAt : startAt));
        if (people > 0)
            details.append(tr("%n in the call", nullptr, people));
    } else {
        if (status == QLatin1String("no_answer"))
            title = own ? tr("No answer") : tr("Missed call");
        else if (status == QLatin1String("canceled_by_caller"))
            title = own ? tr("You canceled the call") : tr("%1 canceled the call").arg(author);
        else if (status == QLatin1String("declined"))
            title = own ? tr("Declined") : tr("You declined the call");
        else if (status == QLatin1String("failed"))
            title = tr("The call failed");
        else
            title = tr("Call ended");
        const bool lasted = status.isEmpty() || status == QLatin1String("ended")
                            || status == QLatin1String("calling");
        if (lasted && endAt > startAt && startAt > 0) {
            const int minutes = qMax(1, qRound((endAt - startAt) / 60000.0));
            details.append(minutes < 60 ? tr("%n min", nullptr, minutes)
                                        : tr("%1 h %2 min").arg(minutes / 60).arg(minutes % 60));
            const QString people =
                namesText(call.value(QStringLiteral("participants")).toStringList());
            if (!people.isEmpty())
                details.append(people);
        } else if (startAt > 0) {
            details.append(clockTime(startAt));
        }
    }
    return QVariantMap{{QStringLiteral("title"), title},
                       {QStringLiteral("subtitle"), details.join(QStringLiteral(" · "))},
                       {QStringLiteral("active"), active}};
}

QString CallsWatcher::bannerText(const QString &channelId) const
{
    const auto found = m_calls.constFind(channelId);
    if (found == m_calls.constEnd())
        return QString();
    QStringList parts;
    const QString people = namesText(usersIn(*found));
    if (!people.isEmpty())
        parts.append(people);
    if (found->startAt > 0)
        parts.append(clockTime(found->startAt));
    return parts.join(QStringLiteral(" · "));
}

void CallsWatcher::restart()
{
    clear();
    if (!m_api->server().isValid() || m_api->token().isEmpty())
        return;
    const int generation = m_generation;
    m_api->get(PluginsPath, [this, generation](const ApiResponse &response) {
        onPlugins(response, generation);
    });
}

void CallsWatcher::clear()
{
    // A logout or another server: out of the call too.
    if (!m_current.isEmpty())
        emit leaveRequested();
    m_askedNames.clear();
    endIncoming();
    m_rung.clear();
    m_ringing = false;
    m_videoEnabled = false;
    ++m_generation;
    m_refresh.stop();
    const bool had = !m_pluginId.isEmpty();
    m_pluginId.clear();
    m_version.clear();
    if (had)
        emit availableChanged();
    if (!m_calls.isEmpty()) {
        m_calls.clear();
        touch();
    }
}

void CallsWatcher::refresh()
{
    if (m_pluginId.isEmpty())
        return;
    const int generation = m_generation;
    m_api->get(route(QStringLiteral("/channels?mobilev2=true")),
               [this, generation](const ApiResponse &response) {
                   onChannels(response, generation);
               });
}

void CallsWatcher::refreshChannel(const QString &channelId)
{
    if (m_pluginId.isEmpty() || channelId.isEmpty())
        return;
    const int generation = m_generation;
    m_api->get(route(QStringLiteral("/%1?mobilev2=true").arg(channelId)),
               [this, channelId, generation](const ApiResponse &response) {
                   onChannel(response, channelId, generation);
               });
}

QVariantMap CallsWatcher::current() const
{
    return m_current;
}

bool CallsWatcher::videoEnabled() const
{
    return m_videoEnabled;
}

QRectF CallsWatcher::videoArea() const
{
    return m_videoArea;
}

void CallsWatcher::setVideoArea(const QRectF &area)
{
    if (area == m_videoArea)
        return;
    m_videoArea = area;
    emit videoAreaChanged();
}

QStringList CallsWatcher::ongoing() const
{
    return m_calls.keys();
}

void CallsWatcher::setCamera(bool on)
{
    emit cameraRequested(on);
}

void CallsWatcher::switchCamera()
{
    emit switchCameraRequested();
}

void CallsWatcher::setCurrent(const QVariantMap &current)
{
    if (current == m_current)
        return;
    m_current = current;
    emit currentChanged();
}

bool CallsWatcher::ringing() const
{
    return m_ringing;
}

QVariantMap CallsWatcher::incoming() const
{
    return m_incoming;
}

void CallsWatcher::answerIncoming()
{
    if (m_incoming.isEmpty())
        return;
    const QVariantMap call = m_incoming;
    endIncoming();
    emit joinRequested(call.value(QStringLiteral("channelId")).toString(),
                       call.value(QStringLiteral("channelName")).toString(),
                       call.value(QStringLiteral("channelType")).toString());
    emit showRequested();
}

void CallsWatcher::declineIncoming()
{
    if (m_incoming.isEmpty())
        return;
    const QString channelId = m_incoming.value(QStringLiteral("channelId")).toString();
    endIncoming();
    m_api->post(route(QStringLiteral("/calls/") + channelId + QStringLiteral("/dismiss-notification")),
                QJsonObject(), [](const ApiResponse &) {});
}

void CallsWatcher::answerCall(const QString &channelId)
{
    if (m_incoming.value(QStringLiteral("channelId")).toString() == channelId)
        answerIncoming();
}

void CallsWatcher::declineCall(const QString &channelId)
{
    if (m_incoming.value(QStringLiteral("channelId")).toString() == channelId)
        declineIncoming();
}

// As Mattermost Mobile's processIncomingCalls(): only when the server rings,
// not for the user's own call, one declined, one the user is in already, or
// while the user is in a call; each call rings once.
void CallsWatcher::considerIncoming(const QString &channelId)
{
    if (!m_ringing || m_userId.isEmpty() || !m_incoming.isEmpty()
        || m_current.value(QStringLiteral("active")).toBool())
        return;
    const auto it = m_calls.constFind(channelId);
    if (it == m_calls.constEnd())
        return;
    const Call &call = *it;
    if (call.id.isEmpty() || m_rung.contains(call.id) || call.ownerId.isEmpty()
        || call.ownerId == m_userId || call.dismissed.contains(m_userId)
        || call.sessions.values().contains(m_userId))
        return;
    m_rung.insert(call.id);
    const int generation = m_generation;
    const QString callId = call.id;
    m_api->get(QStringLiteral("/api/v4/channels/") + channelId,
               [this, channelId, callId, generation](const ApiResponse &response) {
                   onIncomingChannel(response, channelId, callId, generation);
               });
}

// Only direct and group messages ring.
void CallsWatcher::onIncomingChannel(const ApiResponse &response, const QString &channelId,
                                     const QString &callId, int generation)
{
    if (generation != m_generation || !response.ok())
        return;
    const QJsonObject channel = response.json.object();
    const QString type = stringAt(channel, "type");
    const auto it = m_calls.constFind(channelId);
    if ((type != QLatin1String("D") && type != QLatin1String("G")) || it == m_calls.constEnd()
        || it->id != callId || !m_incoming.isEmpty()
        || m_current.value(QStringLiteral("active")).toBool())
        return;
    const QString callerId = it->ownerId;
    const QString groupName = stringAt(channel, "display_name");
    m_users->resolve(QStringList(callerId),
                     [this, channelId, callId, callerId, type, groupName, generation]() {
        const auto call = m_calls.constFind(channelId);
        if (generation != m_generation || call == m_calls.constEnd() || call->id != callId
            || !m_incoming.isEmpty())
            return;
        const QString caller = m_users->username(callerId);
        m_incoming = {{QStringLiteral("channelId"), channelId},
                      {QStringLiteral("callId"), callId},
                      {QStringLiteral("callerId"), callerId},
                      {QStringLiteral("callerName"), caller},
                      {QStringLiteral("avatarUrl"), m_users->avatarUrl(callerId)},
                      {QStringLiteral("channelName"),
                       type == QLatin1String("G") && !groupName.isEmpty() ? groupName : caller},
                      {QStringLiteral("channelType"), type},
                      {QStringLiteral("server"), m_api->server().host()}};
        emit incomingChanged();
    });
}

void CallsWatcher::endIncoming()
{
    if (m_incoming.isEmpty())
        return;
    m_incoming.clear();
    emit incomingChanged();
}

void CallsWatcher::join(const QString &channelId, const QString &channelName,
                        const QString &channelType)
{
    emit joinRequested(channelId, channelName, channelType);
}

void CallsWatcher::leave()
{
    emit leaveRequested();
}

void CallsWatcher::setMuted(bool muted)
{
    emit muteRequested(muted);
}

void CallsWatcher::startAudio()
{
    emit startAudioRequested();
}

void CallsWatcher::showCall()
{
    emit showRequested();
}

void CallsWatcher::makeReport(bool save)
{
    emit reportRequested(save);
}

void CallsWatcher::raiseHand(bool up)
{
    emit raiseHandRequested(up);
}

void CallsWatcher::sendReaction(const QString &name, const QString &unified,
                                const QString &literal)
{
    emit reactionRequested(name, unified, literal);
}

QVariantMap CallsWatcher::callInfo(const QString &channelId) const
{
    const auto it = m_calls.constFind(channelId);
    if (it == m_calls.constEnd())
        return QVariantMap();
    return {{QStringLiteral("callId"), it->id},
            {QStringLiteral("hostId"), it->hostId},
            {QStringLiteral("recording"), it->recording},
            {QStringLiteral("transcribing"), it->transcribing},
            {QStringLiteral("captioning"), it->captioning}};
}

// The routes of Mattermost Mobile's client/rest.ts.
void CallsWatcher::hostAction(const QString &channelId, const QString &action,
                              const QString &sessionId, const QString &userId)
{
    const auto it = m_calls.constFind(channelId);
    if (it == m_calls.constEnd() || it->id.isEmpty())
        return;
    const QString host = QStringLiteral("/calls/") + it->id + QStringLiteral("/host/");
    QString path;
    QJsonObject body;
    if (action == QLatin1String("end")) {
        path = QStringLiteral("/calls/") + channelId + QStringLiteral("/end");
    } else if (action == QLatin1String("mute-others")) {
        path = host + action;
    } else if (action == QLatin1String("make")) {
        path = host + action;
        body.insert(QStringLiteral("new_host_id"), userId);
    } else if (action == QLatin1String("mute") || action == QLatin1String("lower-hand")
               || action == QLatin1String("remove") || action == QLatin1String("screen-off")) {
        path = host + action;
        body.insert(QStringLiteral("session_id"), sessionId);
    } else {
        return;
    }
    m_api->post(route(path), body, [this](const ApiResponse &response) {
        if (!response.ok())
            emit hostActionFailed(response.error.message.isEmpty()
                                  ? tr("The server did not do it.") : response.error.message);
    });
}

QVariantMap CallsWatcher::person(const QString &userId)
{
    QString name = m_users->username(userId);
    if (name.isEmpty() && !m_askedNames.contains(userId)) {
        m_askedNames.insert(userId);
        learnNames({userId});
    }
    return {{QStringLiteral("name"), name},
            {QStringLiteral("avatarUrl"), m_users->avatarUrl(userId)},
            {QStringLiteral("own"), userId == m_userId}};
}

void CallsWatcher::setPageFolder(const QString &folder)
{
    m_pageFolder = folder;
}

QUrl CallsWatcher::pageUrl()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
        + QStringLiteral("/calls");
    // Only the newest page is kept; a new name, as the WebView may
    // remember the last one.
    QDir(folder).removeRecursively();
    if (m_pageFolder.isEmpty() || !QDir().mkpath(folder))
        return QUrl();
    const QString page = folder + QStringLiteral("/call-%1.html").arg(++m_pages);
    if (!CallPageWriter(m_pageFolder).write(page))
        return QUrl();
    return QUrl::fromLocalFile(page);
}

void CallsWatcher::requestSession(const QString &channelId)
{
    if (m_pluginId.isEmpty() || transport() != QLatin1String("livekit")) {
        emit sessionFailed(channelId, tr("The server has no Calls 2.x."));
        return;
    }
    const int generation = m_generation;
    m_api->post(route(QStringLiteral("/livekit-token")),
                QJsonObject{{QStringLiteral("channel_id"), channelId}},
                [this, channelId, generation](const ApiResponse &response) {
                    onSession(response, channelId, generation);
                });
}

// As Mattermost Mobile checks it: a session id, a token, and a wss:// (or
// https://) address; ws:// only when the server itself is plain http.
void CallsWatcher::onSession(const ApiResponse &response, const QString &channelId,
                             int generation)
{
    if (generation != m_generation)
        return;
    if (!response.ok()) {
        const QString message = response.error.message;
        emit sessionFailed(channelId, message.isEmpty() ? tr("The server did not start the call.")
                                                        : message);
        return;
    }
    const QJsonObject session = response.json.object();
    const QString url = stringAt(session, "url");
    const QString token = stringAt(session, "token");
    const QString sessionId = stringAt(session, "session_id");
    const QString scheme = url.section(QLatin1Char(':'), 0, 0).toLower();
    const bool plainServer = m_api->server().scheme() == QLatin1String("http");
    const bool secure = scheme == QLatin1String("wss") || scheme == QLatin1String("https");
    const bool plain = scheme == QLatin1String("ws") || scheme == QLatin1String("http");
    if (token.isEmpty() || sessionId.isEmpty() || !(secure || (plain && plainServer))) {
        emit sessionFailed(channelId, tr("The server's answer was not understood."));
        return;
    }
    emit sessionReady(channelId, url, token, sessionId);
}

void CallsWatcher::onPlugins(const ApiResponse &response, int generation)
{
    if (generation != m_generation || !response.ok())
        return;
    QHash<QString, QString> versions;
    for (const QJsonValue &value : response.json.array()) {
        const QJsonObject manifest = value.toObject();
        versions.insert(stringAt(manifest, "id"), stringAt(manifest, "version"));
    }
    for (const QString &id : PluginIds) {
        if (versions.contains(id)) {
            m_pluginId = id;
            m_version = versions.value(id);
            break;
        }
    }
    if (m_pluginId.isEmpty())
        return;
    emit availableChanged();
    m_api->get(route(QStringLiteral("/config")), [this, generation](const ApiResponse &reply) {
        onConfig(reply, generation);
    });
    refresh();
    if (inFront())
        m_refresh.start();
}

void CallsWatcher::onConfig(const ApiResponse &response, int generation)
{
    if (generation != m_generation || !response.ok())
        return;
    const QJsonObject config = response.json.object();
    const bool ringing = config.value(QStringLiteral("EnableRinging")).toBool();
    const bool video = config.value(QStringLiteral("EnableVideo")).toBool();
    if (ringing != m_ringing || video != m_videoEnabled) {
        m_ringing = ringing;
        m_videoEnabled = video;
        emit availableChanged();
    }
}

void CallsWatcher::onChannels(const ApiResponse &response, int generation)
{
    if (generation != m_generation || !response.ok())
        return;
    QHash<QString, Call> calls;
    QStringList everyone;
    for (const QJsonValue &value : response.json.array()) {
        const QJsonObject channel = value.toObject();
        const QJsonObject call = channel.value(QStringLiteral("call")).toObject();
        if (call.isEmpty())
            continue;
        const Call found = keepKnown(stringAt(channel, "channel_id"), callFromJson(call));
        calls.insert(stringAt(channel, "channel_id"), found);
        everyone += found.sessions.values();
    }
    m_calls = calls;
    learnNames(everyone);
    touch();
    // A ringing call that ended, or one the user joined elsewhere.
    const QString ringingIn = m_incoming.value(QStringLiteral("channelId")).toString();
    if (!ringingIn.isEmpty()) {
        const auto it = m_calls.constFind(ringingIn);
        if (it == m_calls.constEnd()
            || it->id != m_incoming.value(QStringLiteral("callId")).toString()
            || it->sessions.values().contains(m_userId))
            endIncoming();
    }
    // A call that started a moment ago, missed as an event.
    const double now = QDateTime::currentMSecsSinceEpoch();
    for (auto it = m_calls.constBegin(); it != m_calls.constEnd(); ++it) {
        if (now - it->startAt < RingSeconds * 1000)
            considerIncoming(it.key());
    }
}

void CallsWatcher::onChannel(const ApiResponse &response, const QString &channelId,
                             int generation)
{
    if (generation != m_generation || !response.ok())
        return;
    const QJsonObject call = response.json.object().value(QStringLiteral("call")).toObject();
    if (call.isEmpty()) {
        if (m_calls.remove(channelId) > 0)
            touch();
        return;
    }
    const Call found = keepKnown(channelId, callFromJson(call));
    m_calls.insert(channelId, found);
    learnNames(found.sessions.values());
    touch();
}

// What only the WebSocket tells (recordings, captions) stays when the
// server's list of calls comes again.
CallsWatcher::Call CallsWatcher::keepKnown(const QString &channelId, Call call) const
{
    const auto it = m_calls.constFind(channelId);
    if (it == m_calls.constEnd() || it->id != call.id)
        return call;
    call.recording = it->recording;
    call.transcribing = it->transcribing;
    call.captioning = it->captioning;
    if (call.hostId.isEmpty())
        call.hostId = it->hostId;
    return call;
}

void CallsWatcher::onEvent(const QString &event, const QJsonObject &data,
                           const QJsonObject &broadcast)
{
    if (m_pluginId.isEmpty() || !event.startsWith(QLatin1String("custom_")))
        return;
    QString name;
    for (const QString &id : PluginIds) {
        const QString prefix = QStringLiteral("custom_") + id + QLatin1Char('_');
        if (event.startsWith(prefix)) {
            name = event.mid(prefix.size());
            break;
        }
    }
    if (name.isEmpty())
        return;
    QString channelId = stringAt(broadcast, "channel_id");
    if (name == QLatin1String("call_start")) {
        if (channelId.isEmpty())
            channelId = stringAt(data, "channelID");
        Call call;
        call.id = stringAt(data, "id");
        call.startAt = data.value(QStringLiteral("start_at")).toDouble();
        call.threadId = stringAt(data, "thread_id");
        call.ownerId = stringAt(data, "owner_id");
        call.hostId = stringAt(data, "host_id");
        if (!channelId.isEmpty()) {
            m_calls.insert(channelId, call);
            touch();
            considerIncoming(channelId);
        }
    } else if (name == QLatin1String("call_end")) {
        if (m_incoming.value(QStringLiteral("channelId")).toString() == channelId)
            endIncoming();
        if (m_calls.remove(channelId) > 0)
            touch();
    } else if (name == QLatin1String("user_dismissed_notification")) {
        // The user declined it on another device.
        if (stringAt(data, "userID") == m_userId
            && stringAt(data, "callID") == m_incoming.value(QStringLiteral("callId")).toString())
            endIncoming();
    } else if (name == QLatin1String("user_joined")) {
        if (data.value(QStringLiteral("is_sip_participant")).toBool())
            return;
        auto it = m_calls.find(channelId);
        if (it == m_calls.end()) {
            refreshChannel(channelId);
            return;
        }
        const QString userId = stringAt(data, "user_id");
        it->sessions.insert(stringAt(data, "session_id"), userId);
        // Answered on another device.
        if (userId == m_userId
            && m_incoming.value(QStringLiteral("channelId")).toString() == channelId)
            endIncoming();
        learnNames(QStringList(userId));
        touch();
    } else if (name == QLatin1String("user_left")) {
        auto it = m_calls.find(channelId);
        if (it != m_calls.end() && it->sessions.remove(stringAt(data, "session_id")) > 0)
            touch();
    } else if (name == QLatin1String("call_state")) {
        refreshChannel(channelId);
    } else if (name == QLatin1String("call_host_changed")) {
        auto it = m_calls.find(channelId);
        if (it != m_calls.end()) {
            it->hostId = stringAt(data, "hostID");
            touch();
        }
    } else if (name == QLatin1String("call_job_state")) {
        // A recording, transcription or live captions started or stopped:
        // going on while start_at is later than end_at.
        auto it = m_calls.find(channelId);
        const QJsonObject job = data.value(QStringLiteral("jobState")).toObject();
        if (it != m_calls.end() && !job.isEmpty()) {
            const bool on = job.value(QStringLiteral("start_at")).toDouble()
                            > job.value(QStringLiteral("end_at")).toDouble();
            const QString type = stringAt(job, "type");
            if (type == QLatin1String("recording"))
                it->recording = on;
            else if (type == QLatin1String("transcribing"))
                it->transcribing = on;
            else if (type == QLatin1String("captioning"))
                it->captioning = on;
            touch();
        }
    } else if (name == QLatin1String("caption")) {
        emit captionReceived(channelId.isEmpty() ? stringAt(data, "channel_id") : channelId,
                             stringAt(data, "user_id"), stringAt(data, "text"));
    } else if (name == QLatin1String("host_mute")) {
        emit hostMuted(stringAt(data, "channel_id"), stringAt(data, "session_id"));
    } else if (name == QLatin1String("host_lower_hand")) {
        emit hostLoweredHand(stringAt(data, "channel_id"), stringAt(data, "session_id"));
    } else if (name == QLatin1String("host_removed")) {
        emit hostRemoved(stringAt(data, "channel_id"), stringAt(data, "session_id"));
    }
}

// mobilev2 gives the sessions by id; older servers a list of them, or only
// the user ids ("users").
CallsWatcher::Call CallsWatcher::callFromJson(const QJsonObject &json)
{
    Call call;
    call.id = stringAt(json, "id");
    call.startAt = json.value(QStringLiteral("start_at")).toDouble();
    call.threadId = stringAt(json, "thread_id");
    call.ownerId = stringAt(json, "owner_id");
    call.hostId = stringAt(json, "host_id");
    const QJsonObject dismissed = json.value(QStringLiteral("dismissed_notification")).toObject();
    for (auto it = dismissed.constBegin(); it != dismissed.constEnd(); ++it) {
        if (it.value().toBool())
            call.dismissed.insert(it.key());
    }
    const QJsonValue sessions = json.value(QStringLiteral("sessions"));
    QJsonArray list = sessions.toArray();
    if (sessions.isObject()) {
        for (const QJsonValue &value : sessions.toObject())
            list.append(value);
    }
    for (const QJsonValue &value : list) {
        const QJsonObject session = value.toObject();
        if (session.value(QStringLiteral("is_sip_participant")).toBool())
            continue;
        call.sessions.insert(stringAt(session, "session_id"), stringAt(session, "user_id"));
    }
    if (call.sessions.isEmpty()) {
        int i = 0;
        for (const QJsonValue &user : json.value(QStringLiteral("users")).toArray())
            call.sessions.insert(QString::number(i++), user.toString());
    }
    return call;
}

QStringList CallsWatcher::usersIn(const Call &call) const
{
    QStringList users = call.sessions.values();
    users.removeAll(QString());
    users.removeDuplicates();
    return users;
}

void CallsWatcher::learnNames(const QStringList &userIds)
{
    if (userIds.isEmpty())
        return;
    const int generation = m_generation;
    m_users->resolve(userIds, [this, generation]() {
        if (generation == m_generation)
            touch();
    });
}

void CallsWatcher::touch()
{
    ++m_revision;
    emit changed();
}

void CallsWatcher::followApplication()
{
    if (!inFront()) {
        m_refresh.stop();
        return;
    }
    if (!m_pluginId.isEmpty()) {
        refresh();
        m_refresh.start();
    }
}

QString CallsWatcher::route(const QString &path) const
{
    return QStringLiteral("/plugins/") + m_pluginId + path;
}
