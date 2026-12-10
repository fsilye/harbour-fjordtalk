// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CustomStatus.h"
#include "auth/AccountStore.h"
#include "core/EmojiData.h"
#include "core/EndTime.h"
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

// Invalid when it does not expire ("0001-01-01T00:00:00Z" or none).
QDateTime expiresAt(const QJsonObject &status)
{
    const QDateTime expires = QDateTime::fromString(textOf(status, "expires_at"), Qt::ISODate);
    return expires.isValid() && expires.toMSecsSinceEpoch() > 0 ? expires : QDateTime();
}

bool expired(const QJsonObject &status)
{
    const QDateTime expires = expiresAt(status);
    return expires.isValid() && expires <= QDateTime::currentDateTimeUtc();
}

// The status with Mattermost's duration and expires_at; none for "".
QJsonObject timed(QJsonObject status, const QString &duration)
{
    const QDateTime end = EndTime::endFor(duration, QDateTime::currentDateTime());
    if (!end.isValid())
        return status;
    status.insert(QStringLiteral("duration"), duration);
    status.insert(QStringLiteral("expires_at"), end.toUTC().toString(Qt::ISODate));
    return status;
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
    m_expiry.setSingleShot(true);
    connect(&m_expiry, &QTimer::timeout, this, &CustomStatus::expire);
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

QString CustomStatus::duration() const
{
    return expiresAt(m_current).isValid() ? textOf(m_current, "duration") : QString();
}

QString CustomStatus::until() const
{
    return EndTime::untilText(expiresAt(m_current), QDateTime::currentDateTime());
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

void CustomStatus::setPreset(const QString &key, const QString &duration)
{
    if (PresetKeys.contains(key))
        put(timed(presetStatus(key), duration));
}

void CustomStatus::setCustom(const QString &emoji, const QString &text, const QString &duration)
{
    const QString trimmed = text.trimmed();
    if (emoji.isEmpty() && trimmed.isEmpty()) {
        clear();
        return;
    }
    put(timed(QJsonObject{{QStringLiteral("emoji"), emoji.isEmpty()
                                                        ? QStringLiteral("speech_balloon")
                                                        : emoji},
                          {QStringLiteral("text"), trimmed}},
              duration));
}

void CustomStatus::setDuration(const QString &duration)
{
    if (m_current.isEmpty())
        return;
    put(timed(QJsonObject{{QStringLiteral("emoji"), emoji()}, {QStringLiteral("text"), text()}},
              duration));
}

// What Nextcloud may replace: nothing, In office and Home Office.
bool CustomStatus::replaceable() const
{
    const QString key = presetKey();
    return m_current.isEmpty() || key == QLatin1String("office") || key == QLatin1String("home");
}

void CustomStatus::clear()
{
    remove();
}

void CustomStatus::applyAbsence(const QString &userId, const QString &absence)
{
    m_absent = !absence.isEmpty();
    if (stored(absenceKey(userId)) == absence)
        return; // done; the user may have chosen otherwise since
    fetchCurrent([this, userId, absence]() {
        const auto done = [userId, absence]() { store(absenceKey(userId), absence); };
        const bool onVacation = presetKey() == QLatin1String("vacation");
        if (!absence.isEmpty() && (onVacation || replaceable()))
            put(presetStatus(QStringLiteral("vacation")), done);
        else if (absence.isEmpty() && onVacation)
            remove(done);
        else if (absence.isEmpty())
            done();
    });
}

void CustomStatus::applyMeeting(const QString &userId, const QDateTime &until)
{
    if (!until.isValid())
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
    setMeetingBlocked(m_absent || (!nextMeeting && !replaceable()));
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

// Busy until then() has sent its request, if any: no gap in between.
void CustomStatus::fetchCurrent(std::function<void()> then)
{
    const int request = m_request;
    beginRequest();
    m_api->get(MePath, [this, request, then](const ApiResponse &response) {
        if (request != m_request)
            return;
        if (response.ok()) {
            takeUser(response.json.object());
            then();
        }
        endRequest();
    });
}

void CustomStatus::takeUser(const QJsonObject &me)
{
    m_userId = textOf(me, "id");
    const QJsonObject props = me.value(QStringLiteral("props")).toObject();
    const QJsonObject current =
        QJsonDocument::fromJson(textOf(props, "customStatus").toUtf8()).object();
    m_expired = expired(current) ? current : QJsonObject();
    const bool none = textOf(current, "emoji").isEmpty() && textOf(current, "text").isEmpty();
    show(none || expired(current) ? QJsonObject() : current);
}

void CustomStatus::put(const QJsonObject &status, std::function<void()> then)
{
    const int request = m_request;
    beginRequest();
    m_api->put(CustomStatusPath, status,
               [this, request, status, then](const ApiResponse &response) {
                   if (request != m_request)
                       return;
                   if (response.ok())
                       accepted(status, then);
                   else
                       setErrorText(tr("Could not set the custom status: %1")
                                        .arg(response.error.message));
                   endRequest();
               });
}

void CustomStatus::remove(std::function<void()> then)
{
    const int request = m_request;
    beginRequest();
    m_api->deleteResource(CustomStatusPath, [this, request, then](const ApiResponse &response) {
        if (request != m_request)
            return;
        if (response.ok())
            accepted(QJsonObject(), then);
        else
            setErrorText(tr("Could not clear the custom status: %1").arg(response.error.message));
        endRequest();
    });
}

void CustomStatus::accepted(const QJsonObject &status, const std::function<void()> &then)
{
    m_expired = QJsonObject();
    setErrorText(QString());
    show(status);
    if (then)
        then();
}

void CustomStatus::beginRequest()
{
    ++m_pending;
    emit busyChanged();
}

void CustomStatus::endRequest()
{
    --m_pending;
    emit busyChanged();
}

void CustomStatus::show(const QJsonObject &status)
{
    if (status == m_current)
        return;
    m_current = status;
    watchExpiry();
    emit changed();
}

void CustomStatus::watchExpiry()
{
    m_expiry.stop();
    const QDateTime expires = expiresAt(m_current);
    if (!expires.isValid())
        return;
    const qint64 left = QDateTime::currentDateTimeUtc().msecsTo(expires);
    m_expiry.start(static_cast<int>(qBound<qint64>(0, left + 500, 24 * 60 * 60 * 1000)));
}

// The timer's limit is a day: a later end just looks again.
void CustomStatus::expire()
{
    if (!expired(m_current)) {
        watchExpiry();
        return;
    }
    m_expired = m_current;
    show(QJsonObject());
}

void CustomStatus::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
