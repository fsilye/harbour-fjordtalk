// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CustomStatus.h"
#include "auth/AccountStore.h"
#include "core/EmojiData.h"
#include "network/ApiClient.h"

#include <QCryptographicHash>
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
        put(presetStatus(key), false);
}

void CustomStatus::clear()
{
    remove();
}

void CustomStatus::applyLocation(const QString &place)
{
    fetchCurrent([this, place]() {
        const bool free = m_current.isEmpty() || sameStatus(m_current, setByLocation());
        if (!free)
            return; // the user's own custom status
        if (place.isEmpty()) {
            if (!m_current.isEmpty())
                remove();
            return;
        }
        const QJsonObject wanted = presetStatus(place);
        if (!sameStatus(m_current, wanted))
            put(wanted, true);
    });
}

void CustomStatus::reset()
{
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
        if (expired(current) || (textOf(current, "emoji").isEmpty()
                                 && textOf(current, "text").isEmpty()))
            current = QJsonObject();
        show(current);
        then();
    });
}

void CustomStatus::put(const QJsonObject &status, bool byLocation)
{
    const int request = m_request;
    ++m_pending;
    emit busyChanged();
    m_api->put(CustomStatusPath, status,
               [this, request, status, byLocation](const ApiResponse &response) {
                   if (request != m_request)
                       return;
                   --m_pending;
                   emit busyChanged();
                   if (!response.ok()) {
                       setErrorText(tr("Could not set the custom status: %1")
                                        .arg(response.error.message));
                       return;
                   }
                   rememberByLocation(byLocation ? status : QJsonObject());
                   show(status);
               });
}

void CustomStatus::remove()
{
    const int request = m_request;
    ++m_pending;
    emit busyChanged();
    m_api->deleteResource(CustomStatusPath, [this, request](const ApiResponse &response) {
        if (request != m_request)
            return;
        --m_pending;
        emit busyChanged();
        if (!response.ok()) {
            setErrorText(tr("Could not clear the custom status: %1").arg(response.error.message));
            return;
        }
        rememberByLocation(QJsonObject());
        show(QJsonObject());
    });
}

void CustomStatus::show(const QJsonObject &status)
{
    if (status == m_current)
        return;
    m_current = status;
    emit changed();
}

QString CustomStatus::settingsKey() const
{
    const QByteArray who = m_api->server().toString().toUtf8() + '|' + m_userId.toUtf8();
    return QStringLiteral("customStatusByLocation/")
           + QString::fromLatin1(QCryptographicHash::hash(who, QCryptographicHash::Md5).toHex());
}

QJsonObject CustomStatus::setByLocation() const
{
    const QString json = QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
                             .value(settingsKey())
                             .toString();
    return QJsonDocument::fromJson(json.toUtf8()).object();
}

void CustomStatus::rememberByLocation(const QJsonObject &status)
{
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    if (status.isEmpty())
        settings.remove(settingsKey());
    else
        settings.setValue(settingsKey(),
                          QString::fromUtf8(QJsonDocument(status).toJson(QJsonDocument::Compact)));
}

void CustomStatus::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
