// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "DraftSync.h"
#include "auth/AccountStore.h"
#include "core/Channel.h"
#include "network/ApiClient.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QStringList>

#include <algorithm>

namespace {

const QString SavePath = QStringLiteral("/api/v4/drafts");
const QString TeamsPath = QStringLiteral("/api/v4/users/me/teams");
const QString PreferencesPath = QStringLiteral("/api/v4/users/me/preferences");
const QString SettingCategory = QStringLiteral("advanced_settings");
const QString SettingName = QStringLiteral("sync_drafts");
const QString EditedAtKey = QStringLiteral("edited_at"); // only on the phone
constexpr int NotFound = 404;
constexpr int NotImplemented = 501; // AllowSyncedDrafts is off

QString settingPath()
{
    return QStringLiteral("%1/%2/name/%3").arg(PreferencesPath, SettingCategory, SettingName);
}

QJsonArray settingPreference(const QString &userId, bool on)
{
    return {QJsonObject{{QStringLiteral("user_id"), userId},
                        {QStringLiteral("category"), SettingCategory},
                        {QStringLiteral("name"), SettingName},
                        {QStringLiteral("value"),
                         on ? QStringLiteral("true") : QStringLiteral("false")}}};
}

QString teamPath(const QString &teamId)
{
    return QStringLiteral("/api/v4/users/me/teams/%1/drafts").arg(teamId);
}

QString deletePath(const Draft &draft)
{
    const QString path = QStringLiteral("/api/v4/users/me/channels/%1/drafts").arg(draft.channelId);
    return draft.rootId.isEmpty() ? path : path + QLatin1Char('/') + draft.rootId;
}

// No connection or trouble on the server, not a refusal.
bool worthRetrying(int status)
{
    return status == 0 || status >= 500;
}

QString settingsKey(const QString &userId)
{
    return QStringLiteral("drafts/") + userId;
}

QString makeKey(const QString &channelId, const QString &rootId)
{
    return channelId + QLatin1Char('/') + rootId;
}

QVector<PostFile> filesFromQml(const QVariantList &list)
{
    QVector<PostFile> files;
    for (const QVariant &value : list) {
        const QVariantMap file = value.toMap();
        files.append({file.value(QStringLiteral("id")).toString(),
                      file.value(QStringLiteral("name")).toString(),
                      file.value(QStringLiteral("mimeType")).toString()});
    }
    return files;
}

QVariantMap toQml(const Draft &draft)
{
    QVariantList files;
    for (const PostFile &file : draft.files)
        files.append(QVariantMap{{QStringLiteral("id"), file.id},
                                 {QStringLiteral("name"), file.name},
                                 {QStringLiteral("mimeType"), file.mimeType}});
    return {{QStringLiteral("rootId"), draft.rootId},
            {QStringLiteral("text"), draft.message},
            {QStringLiteral("files"), files},
            {QStringLiteral("priority"), draft.priority}};
}

} // namespace

DraftSync::DraftSync(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
    m_pushTimer.setSingleShot(true);
    m_pushTimer.setInterval(PushSeconds * 1000);
    connect(&m_pushTimer, &QTimer::timeout, this, &DraftSync::flush);
    m_retryTimer.setSingleShot(true);
    m_retryTimer.setInterval(RetrySeconds * 1000);
    connect(&m_retryTimer, &QTimer::timeout, this, &DraftSync::flush);
}

QString DraftSync::state() const
{
    if (m_turnedOff)
        return QStringLiteral("off");
    if (m_unsupported)
        return QStringLiteral("unsupported");
    if (!errorText().isEmpty())
        return QStringLiteral("failed");
    return m_fetched ? QStringLiteral("synced") : QString();
}

QString DraftSync::errorText() const
{
    return m_pushError.isEmpty() ? m_fetchError : m_pushError;
}

bool DraftSync::syncing() const
{
    return !m_turnedOff && !m_unsupported;
}

bool DraftSync::savingSetting() const
{
    return m_savingSetting;
}

QString DraftSync::settingError() const
{
    return m_settingError;
}

void DraftSync::setUserId(const QString &userId)
{
    ++m_generation;
    m_pushTimer.stop();
    m_retryTimer.stop();
    m_fetchError.clear();
    m_pushError.clear();
    m_settingError.clear();
    m_fetched = m_turnedOff = m_askingSetting = m_savingSetting = false;
    m_entries.clear();
    m_teamId.clear();
    m_openChannelId.clear();
    m_unsupported = false;
    m_userId = userId;
    restore();
    emit stateChanged();
    if (!userId.isEmpty())
        askSetting();
}

void DraftSync::check()
{
    if (m_userId.isEmpty())
        return;
    askSetting();
    fetchForTeam(m_teamId);
}

// The server only knows the setting when the user has changed it.
void DraftSync::askSetting()
{
    m_askingSetting = true;
    const int generation = m_generation;
    const int asOf = m_settingRevision;
    m_api->get(settingPath(), [this, generation, asOf](const ApiResponse &response) {
        if (generation != m_generation)
            return;
        m_askingSetting = false;
        const QString value = response.json.object().value(QStringLiteral("value")).toString();
        if (asOf == m_settingRevision && (response.ok() || response.status == NotFound))
            setTurnedOff(value == QLatin1String("false"));
        flush();
    });
}

void DraftSync::setSyncing(bool on)
{
    if (m_userId.isEmpty() || m_savingSetting || m_unsupported || on == syncing())
        return;
    m_savingSetting = true;
    m_settingError.clear();
    ++m_settingRevision;
    emit stateChanged();
    const int generation = m_generation;
    m_api->put(PreferencesPath, settingPreference(m_userId, on),
               [this, generation, on](const ApiResponse &response) {
                   if (generation == m_generation)
                       onSettingSaved(response, on);
               });
}

// Turned on again, the drafts on the server come back.
void DraftSync::onSettingSaved(const ApiResponse &response, bool on)
{
    ++m_settingRevision;
    m_savingSetting = false;
    if (!response.ok()) {
        m_settingError = tr("Could not save the choice: %1").arg(response.error.message);
        emit stateChanged();
        flush();
        return;
    }
    setTurnedOff(!on);
    if (on)
        fetchForTeam(m_teamId);
}

// Turned off: only what is kept on the phone is left.
void DraftSync::setTurnedOff(bool off)
{
    m_turnedOff = off;
    if (off)
        takeAll(QJsonArray(), m_revision);
    emit stateChanged();
}

void DraftSync::fetch(const QString &teamId, std::function<void()> done)
{
    m_teamId = teamId;
    const int generation = m_generation;
    const int asOf = m_revision;
    m_api->get(teamPath(teamId), [this, done, generation, asOf](const ApiResponse &response) {
        if (generation == m_generation)
            onFetched(response, asOf);
        if (done)
            done();
    });
}

void DraftSync::onFetched(const ApiResponse &response, int asOf)
{
    m_unsupported = response.status == NotImplemented;
    m_fetchError = response.ok() ? QString() : response.error.message;
    m_fetched = m_fetched || response.ok();
    if (response.ok() && !m_turnedOff)
        takeAll(response.json.array(), asOf);
    flush();
    emit stateChanged();
}

void DraftSync::applyTo(QVector<Channel> &channels) const
{
    for (Channel &channel : channels) {
        const Entry *entry = latestOf(channel.id);
        channel.draft = entry ? entry->draft.preview() : QString();
        channel.draftAt = entry ? timeOf(*entry) : 0;
    }
}

void DraftSync::open(const QString &channelId)
{
    m_openChannelId = channelId;
    const int generation = m_generation;
    m_api->get(QStringLiteral("/api/v4/channels/") + channelId,
               [this, generation](const ApiResponse &response) {
                   const QString own =
                       response.json.object().value(QStringLiteral("team_id")).toString();
                   if (generation == m_generation && response.ok())
                       fetchForTeam(own.isEmpty() ? m_teamId : own);
               });
}

// Drafts can only be asked for by team. A direct message has none; its
// draft comes with any of them.
void DraftSync::fetchForTeam(const QString &teamId)
{
    if (!teamId.isEmpty()) {
        fetch(teamId);
        return;
    }
    const int generation = m_generation;
    m_api->get(TeamsPath, [this, generation](const ApiResponse &teams) {
        const QString first =
            teams.json.array().at(0).toObject().value(QStringLiteral("id")).toString();
        if (generation != m_generation)
            return;
        if (!first.isEmpty()) {
            fetch(first);
            return;
        }
        m_fetchError = teams.error.message;
        emit stateChanged();
    });
}

QVariantMap DraftSync::find(const QString &channelId, const QString &rootId) const
{
    const auto it = m_entries.constFind(makeKey(channelId, rootId));
    if (it != m_entries.constEnd() && !it->draft.isEmpty())
        return toQml(it->draft);
    Draft none;
    none.rootId = rootId;
    return toQml(none);
}

QVariantMap DraftSync::latest(const QString &channelId) const
{
    const Entry *entry = latestOf(channelId);
    return toQml(entry ? entry->draft : Draft());
}

void DraftSync::edit(const QString &channelId, const QString &rootId, const QString &text,
                     const QVariantList &files, const QString &priority)
{
    if (channelId.isEmpty() || channelId != m_openChannelId)
        return;
    const QString key = makeKey(channelId, rootId);
    Entry entry = m_entries.value(key);
    const Draft before = entry.draft;
    entry.draft.channelId = channelId;
    entry.draft.rootId = rootId;
    entry.draft.message = text;
    entry.draft.files = filesFromQml(files);
    entry.draft.priority = priority;
    if (entry.draft.sameContent(before) || (entry.draft.isEmpty() && before.isEmpty()))
        return;
    change(entry);
    m_entries.insert(key, entry);
    store();
    if (!m_pushTimer.isActive())
        m_pushTimer.start();
}

void DraftSync::flush()
{
    m_pushTimer.stop();
    if (!syncing() || m_askingSetting || m_savingSetting || m_userId.isEmpty())
        return;
    for (const QString &key : m_entries.keys()) {
        const Entry &entry = m_entries[key];
        if (entry.unsynced && !entry.sending)
            push(key);
    }
}

void DraftSync::discard(const QString &channelId, const QString &rootId)
{
    const auto it = m_entries.find(makeKey(channelId, rootId));
    if (it == m_entries.end() || it->draft.isEmpty())
        return;
    it->draft.clear();
    change(*it);
    store();
    flush();
    emit changed(channelId);
}

void DraftSync::takeEvent(const QJsonObject &object, bool deleted)
{
    const Draft draft = Draft::fromJson(object);
    if (draft.channelId.isEmpty() || m_turnedOff)
        return;
    if (!deleted) {
        if (takeRemote(draft, m_revision))
            emit changed(draft.channelId);
        return;
    }
    const auto it = m_entries.find(keyOf(draft));
    if (it == m_entries.end() || it->unsynced || it->sending
        || it->draft.updatedAt > draft.updatedAt)
        return;
    m_entries.erase(it);
    emit changed(draft.channelId);
}

QString DraftSync::keyOf(const Draft &draft)
{
    return makeKey(draft.channelId, draft.rootId);
}

// Whether a version from the server replaces ours. asOf: m_revision when the
// server was asked - it cannot know what changed here since. The server also
// tells about our own saves; those are not newer than updatedAt.
bool DraftSync::accepts(const Entry &entry, qint64 remoteAt, int asOf)
{
    if (entry.sending || entry.revision > asOf || remoteAt <= entry.draft.updatedAt)
        return false;
    return !entry.unsynced || remoteAt > entry.editedAt;
}

qint64 DraftSync::timeOf(const Entry &entry)
{
    return entry.unsynced ? entry.editedAt : entry.draft.updatedAt;
}

const DraftSync::Entry *DraftSync::latestOf(const QString &channelId) const
{
    const Entry *latest = nullptr;
    for (auto it = m_entries.constBegin(); it != m_entries.constEnd(); ++it) {
        if (it->draft.channelId == channelId && !it->draft.isEmpty()
            && (!latest || timeOf(*it) > timeOf(*latest)))
            latest = &it.value();
    }
    return latest;
}

void DraftSync::change(Entry &entry)
{
    entry.unsynced = true;
    entry.editedAt = QDateTime::currentMSecsSinceEpoch();
    entry.revision = ++m_revision;
}

void DraftSync::takeAll(const QJsonArray &array, int asOf)
{
    QStringList present;
    QStringList channels;
    for (const QJsonValue &value : array) {
        const Draft draft = Draft::fromJson(value.toObject());
        present.append(keyOf(draft));
        if (takeRemote(draft, asOf))
            channels.append(draft.channelId);
    }
    channels += dropMissing(present, asOf);
    channels.removeDuplicates();
    store();
    for (const QString &channelId : channels)
        emit changed(channelId);
}

// True when the text or files are different now.
bool DraftSync::takeRemote(const Draft &draft, int asOf)
{
    const QString key = keyOf(draft);
    const Entry before = m_entries.value(key);
    if (!accepts(before, draft.updatedAt, asOf))
        return false;
    Entry entry;
    entry.draft = draft;
    entry.revision = before.revision;
    m_entries.insert(key, entry);
    return !draft.sameContent(before.draft);
}

// Deleted or sent on another device. Returns the channels they were in.
QStringList DraftSync::dropMissing(const QStringList &present, int asOf)
{
    QStringList channels;
    for (auto it = m_entries.begin(); it != m_entries.end();) {
        if (it->unsynced || it->sending || it->revision > asOf || present.contains(it.key())) {
            ++it;
            continue;
        }
        if (!it->draft.isEmpty())
            channels.append(it->draft.channelId);
        it = m_entries.erase(it);
    }
    return channels;
}

// One request at a time per draft, so they cannot overtake each other.
void DraftSync::push(const QString &key)
{
    Entry &entry = m_entries[key];
    entry.sending = true;
    const int revision = entry.revision;
    const int generation = m_generation;
    auto handler = [this, key, revision, generation](const ApiResponse &response) {
        if (generation == m_generation)
            onPushed(response, key, revision);
    };
    if (entry.draft.isEmpty())
        m_api->deleteResource(deletePath(entry.draft), handler);
    else
        m_api->post(SavePath, entry.draft.toJson(), handler);
}

void DraftSync::onPushed(const ApiResponse &response, const QString &key, int revision)
{
    Entry &entry = m_entries[key];
    entry.sending = false;
    if (response.status == NotImplemented)
        m_unsupported = true;
    m_pushError = response.ok() ? QString() : response.error.message;
    emit stateChanged();
    if (!response.ok()) {
        if (!m_unsupported && worthRetrying(response.status))
            m_retryTimer.start();
        return;
    }
    const Draft saved = Draft::fromJson(response.json.object());
    if (saved.updatedAt > 0) {
        entry.draft.updatedAt = saved.updatedAt;
        entry.draft.source = saved.source;
    }
    const bool changedMeanwhile = entry.revision != revision;
    entry.unsynced = changedMeanwhile;
    entry.revision = ++m_revision;
    store();
    if (changedMeanwhile)
        m_pushTimer.start();
}

void DraftSync::restore()
{
    if (m_userId.isEmpty())
        return;
    const QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    const QByteArray json = settings.value(settingsKey(m_userId)).toString().toUtf8();
    for (const QJsonValue &value : QJsonDocument::fromJson(json).array()) {
        QJsonObject object = value.toObject();
        Entry entry;
        entry.editedAt = qint64(object.take(EditedAtKey).toDouble());
        entry.unsynced = true;
        entry.draft = Draft::fromJson(object);
        m_entries.insert(keyOf(entry.draft), entry);
    }
}

// Only what the server does not have.
void DraftSync::store() const
{
    if (m_userId.isEmpty())
        return;
    QJsonArray array;
    for (const Entry &entry : m_entries) {
        if (!entry.unsynced)
            continue;
        QJsonObject object = entry.draft.toLocalJson();
        object.insert(EditedAtKey, double(entry.editedAt));
        array.append(object);
    }
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    const QString key = settingsKey(m_userId);
    if (!array.isEmpty())
        settings.setValue(key, QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact)));
    else if (settings.contains(key))
        settings.remove(key);
}
