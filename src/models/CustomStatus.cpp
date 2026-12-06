// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CustomStatus.h"
#include "auth/AccountStore.h"
#include "core/EmojiData.h"
#include "network/ApiClient.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QSettings>
#include <QStringList>

namespace {

const QString MePath = QStringLiteral("/api/v4/users/me");
const QString CustomStatusPath = QStringLiteral("/api/v4/users/me/status/custom");
const QStringList PresetKeys{QStringLiteral("office"), QStringLiteral("home"),
                             QStringLiteral("sick"), QStringLiteral("vacation")};

QString textOf(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString emojiFor(const QString &key)
{
    if (key == QLatin1String("office"))
        return QStringLiteral("office");
    if (key == QLatin1String("home"))
        return QStringLiteral("house_with_garden");
    if (key == QLatin1String("sick"))
        return QStringLiteral("face_with_thermometer");
    return QStringLiteral("beach_with_umbrella");
}

// "0001-01-01T00:00:00Z" means it does not expire.
bool expired(const QJsonObject &status)
{
    const QDateTime expires = QDateTime::fromString(textOf(status, "expires_at"), Qt::ISODate);
    return expires.isValid() && expires.toMSecsSinceEpoch() > 0
           && expires < QDateTime::currentDateTimeUtc();
}

bool sameStatus(const QJsonObject &a, const QJsonObject &b)
{
    return textOf(a, "emoji") == textOf(b, "emoji") && textOf(a, "text") == textOf(b, "text");
}

QString stored(const QString &key)
{
    return QSettings(AccountStore::settingsPath(), QSettings::IniFormat).value(key).toString();
}

void store(const QString &key, const QString &value)
{
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat).setValue(key, value);
}

// The absence that Vacation was set for.
QString absenceKey(const QString &userId)
{
    return QStringLiteral("nextcloudStatus/%1/absence").arg(userId);
}

// The end of the meeting that In a meeting was set for.
QString meetingKey(const QString &userId)
{
    return QStringLiteral("meetingStatus/%1/until").arg(userId);
}

// The preset that was shown before that meeting.
QString beforeMeetingKey(const QString &userId)
{
    return QStringLiteral("meetingStatus/%1/before").arg(userId);
}

QString meetingId(const QDateTime &until)
{
    return until.isValid() ? QString::number(until.toMSecsSinceEpoch()) : QString();
}

} // namespace

CustomStatus::CustomStatus(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

bool CustomStatus::busy() const
{
    return m_pending > 0;
}

QString CustomStatus::errorText() const
{
    return m_errorText;
}

QString CustomStatus::emoji() const
{
    return textOf(m_current, "emoji");
}

QString CustomStatus::text() const
{
    return textOf(m_current, "text");
}

QString CustomStatus::imageUrl() const
{
    return EmojiData::instance().imageUrlForName(emoji());
}

QString CustomStatus::presetKey() const
{
    for (const QString &key : PresetKeys) {
        if (!m_current.isEmpty() && sameStatus(m_current, presetStatus(key)))
            return key;
    }
    return QString();
}

bool CustomStatus::meetingBlocked() const
{
    return m_meetingBlocked;
}

QVariantList CustomStatus::presets() const
{
    QVariantList list;
    for (const QString &key : PresetKeys) {
        const QJsonObject status = presetStatus(key);
        list.append(QVariantMap{
            {QStringLiteral("key"), key},
            {QStringLiteral("emoji"), textOf(status, "emoji")},
            {QStringLiteral("text"), textOf(status, "text")},
            {QStringLiteral("imageUrl"),
             EmojiData::instance().imageUrlForName(textOf(status, "emoji"))}});
    }
    return list;
}

QJsonObject CustomStatus::presetStatus(const QString &key) const
{
    QString label;
    if (key == QLatin1String("office"))
        label = tr("In office");
    else if (key == QLatin1String("home"))
        label = tr("Home Office");
    else if (key == QLatin1String("sick"))
        label = tr("Out sick");
    else
        label = tr("Vacation");
    // No duration: it stays until it is changed (Mattermost's "Don't clear").
    return QJsonObject{{QStringLiteral("emoji"), emojiFor(key)},
                       {QStringLiteral("text"), label}};
}

void CustomStatus::load()
{
    setErrorText(QString());
    fetchCurrent([]() {});
}

void CustomStatus::setPreset(const QString &key)
{
    if (PresetKeys.contains(key))
        put(presetStatus(key));
}

void CustomStatus::setCustom(const QString &emoji, const QString &text)
{
    const QString trimmed = text.trimmed();
    if (emoji.isEmpty() && trimmed.isEmpty()) {
        clear();
        return;
    }
    put(QJsonObject{{QStringLiteral("emoji"), emoji.isEmpty() ? QStringLiteral("speech_balloon")
                                                              : emoji},
                    {QStringLiteral("text"), trimmed}});
}

// The location may change In office and Home Office (and nothing).
bool CustomStatus::locationOwned() const
{
    const QString key = presetKey();
    return m_current.isEmpty() || key == QLatin1String("office") || key == QLatin1String("home");
}

void CustomStatus::clear()
{
    remove();
}

void CustomStatus::applyLocation(const QString &place)
{
    fetchCurrent([this, place]() {
        if (m_absent || m_meeting || !locationOwned())
            return; // absent, in a meeting, Out sick, Vacation or the user's own text
        if (place.isEmpty()) {
            if (!m_current.isEmpty())
                remove();
            return;
        }
        const QJsonObject wanted = presetStatus(place);
        if (!sameStatus(m_current, wanted))
            put(wanted);
    });
}

void CustomStatus::applyAbsence(const QString &userId, const QString &absence)
{
    m_absent = !absence.isEmpty();
    if (stored(absenceKey(userId)) == absence)
        return; // done; the user may have chosen otherwise since
    fetchCurrent([this, userId, absence]() {
        const auto done = [userId, absence]() { store(absenceKey(userId), absence); };
        const bool onVacation = presetKey() == QLatin1String("vacation");
        if (!absence.isEmpty() && (onVacation || locationOwned()))
            put(presetStatus(QStringLiteral("vacation")), done);
        else if (absence.isEmpty() && onVacation)
            remove(done);
        else if (absence.isEmpty())
            done();
    });
}

void CustomStatus::applyMeeting(const QString &userId, const QDateTime &until)
{
    m_meeting = until.isValid(); // at once, so that a location check under way stops
    if (!m_meeting)
        setMeetingBlocked(false);
    if (stored(meetingKey(userId)) == meetingId(until))
        return; // done; the user may have chosen otherwise since
    fetchCurrent([this, userId, until]() {
        if (until.isValid())
            startMeeting(userId, until);
        else
            endMeeting(userId);
    });
}

void CustomStatus::startMeeting(const QString &userId, const QDateTime &until)
{
    const bool nextMeeting = showsMeeting();
    setMeetingBlocked(m_absent || (!nextMeeting && !locationOwned()));
    if (m_meetingBlocked)
        return;
    const QString before = nextMeeting ? stored(beforeMeetingKey(userId)) : presetKey();
    put(meetingStatus(until), [userId, until, before]() {
        store(meetingKey(userId), meetingId(until));
        store(beforeMeetingKey(userId), before);
    });
}

void CustomStatus::endMeeting(const QString &userId)
{
    const QString before = m_absent ? QString() : stored(beforeMeetingKey(userId));
    const auto done = [userId]() {
        store(meetingKey(userId), QString());
        store(beforeMeetingKey(userId), QString());
    };
    if (showsMeeting() && PresetKeys.contains(before))
        put(presetStatus(before), done);
    else if (showsMeeting() && !m_current.isEmpty())
        remove(done);
    else
        done(); // hidden by Mattermost, or the user chose another one
}

void CustomStatus::setMeetingBlocked(bool blocked)
{
    if (m_meetingBlocked == blocked)
        return;
    m_meetingBlocked = blocked;
    emit meetingBlockedChanged();
}

QJsonObject CustomStatus::meetingStatus(const QDateTime &until) const
{
    return QJsonObject{{QStringLiteral("emoji"), QStringLiteral("calendar")},
                       {QStringLiteral("text"), tr("In a meeting")},
                       {QStringLiteral("duration"), QStringLiteral("date_and_time")},
                       {QStringLiteral("expires_at"), until.toUTC().toString(Qt::ISODate)}};
}

// Also when it has expired and nothing was set since.
bool CustomStatus::showsMeeting() const
{
    const QJsonObject meeting = meetingStatus(QDateTime());
    return sameStatus(m_current, meeting) || sameStatus(m_expired, meeting);
}

void CustomStatus::reset()
{
    m_expired = QJsonObject();
    m_absent = false;
    m_meeting = false;
    setMeetingBlocked(false);
    ++m_request;
    m_pending = 0;
    m_userId.clear();
    show(QJsonObject());
    setErrorText(QString());
    emit busyChanged();
}

void CustomStatus::refreshImages()
{
    emit changed();
    emit presetsChanged();
}

void CustomStatus::fetchCurrent(std::function<void()> then)
{
    const int request = m_request;
    ++m_pending;
    emit busyChanged();
    m_api->get(MePath, [this, request, then](const ApiResponse &response) {
        if (request != m_request)
            return;
        --m_pending;
        emit busyChanged();
        if (!response.ok())
            return;
        const QJsonObject me = response.json.object();
        m_userId = textOf(me, "id");
        const QJsonObject props = me.value(QStringLiteral("props")).toObject();
        QJsonObject current =
            QJsonDocument::fromJson(textOf(props, "customStatus").toUtf8()).object();
        m_expired = expired(current) ? current : QJsonObject();
        if (expired(current) || (textOf(current, "emoji").isEmpty()
                                 && textOf(current, "text").isEmpty()))
            current = QJsonObject();
        show(current);
        then();
    });
}

void CustomStatus::put(const QJsonObject &status, std::function<void()> then)
{
    const int request = m_request;
    ++m_pending;
    emit busyChanged();
    m_api->put(CustomStatusPath, status,
               [this, request, status, then](const ApiResponse &response) {
                   if (request != m_request)
                       return;
                   --m_pending;
                   emit busyChanged();
                   if (!response.ok()) {
                       setErrorText(tr("Could not set the custom status: %1")
                                        .arg(response.error.message));
                       return;
                   }
                   m_expired = QJsonObject();
                   show(status);
                   if (then)
                       then();
               });
}

void CustomStatus::remove(std::function<void()> then)
{
    const int request = m_request;
    ++m_pending;
    emit busyChanged();
    m_api->deleteResource(CustomStatusPath, [this, request, then](const ApiResponse &response) {
        if (request != m_request)
            return;
        --m_pending;
        emit busyChanged();
        if (!response.ok()) {
            setErrorText(tr("Could not clear the custom status: %1").arg(response.error.message));
            return;
        }
        m_expired = QJsonObject();
        show(QJsonObject());
        if (then)
            then();
    });
}

void CustomStatus::show(const QJsonObject &status)
{
    if (status == m_current)
        return;
    m_current = status;
    emit changed();
}

void CustomStatus::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
