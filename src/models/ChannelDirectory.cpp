// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ChannelDirectory.h"
#include "network/ApiClient.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QUrl>

#include <algorithm>

namespace {

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString teamPart(const QString &teamId)
{
    return QStringLiteral("/api/v4/teams/")
           + QString::fromLatin1(QUrl::toPercentEncoding(teamId));
}

bool isOpen(const QJsonObject &channel)
{
    return text(channel, "type") == QLatin1String("O")
           && channel.value(QStringLiteral("delete_at")).toDouble() == 0;
}

} // namespace

ChannelDirectory::ChannelDirectory(ApiClient *api, QObject *parent)
    : QAbstractListModel(parent)
    , m_api(api)
{
}

int ChannelDirectory::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant ChannelDirectory::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return QVariant();
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case IdRole: return entry.id;
    case DisplayNameRole: return entry.displayName;
    case NameRole: return entry.name;
    case PurposeRole: return entry.purpose;
    default: return QVariant();
    }
}

QHash<int, QByteArray> ChannelDirectory::roleNames() const
{
    return {{IdRole, "channelId"}, {DisplayNameRole, "displayName"},
            {NameRole, "name"},    {PurposeRole, "purpose"}};
}

bool ChannelDirectory::busy() const
{
    return m_busy;
}

QString ChannelDirectory::errorText() const
{
    return m_errorText;
}

void ChannelDirectory::search(const QString &words, const QString &teamId)
{
    const int request = ++m_request;
    setBusy(true);
    auto handler = [this, request](const ApiResponse &response) { onFound(response, request); };
    const QString term = words.trimmed();
    if (term.isEmpty())
        m_api->get(teamPart(teamId) + QStringLiteral("/channels?page=0&per_page=%1").arg(PageSize),
                   handler);
    else
        m_api->post(teamPart(teamId) + QStringLiteral("/channels/search"),
                    QJsonObject{{QStringLiteral("term"), term}}, handler);
}

void ChannelDirectory::clear()
{
    ++m_request;
    setEntries({});
    setBusy(false);
    setErrorText(QString());
}

void ChannelDirectory::onFound(const ApiResponse &response, int request)
{
    if (request != m_request)
        return;
    setBusy(false);
    setErrorText(response.ok() ? QString() : response.error.message);
    QVector<Entry> entries;
    for (const QJsonValue &value : response.json.array()) {
        const QJsonObject channel = value.toObject();
        if (isOpen(channel))
            entries.append({text(channel, "id"), text(channel, "display_name"),
                            text(channel, "name"), text(channel, "purpose")});
    }
    setEntries(entries);
}

void ChannelDirectory::setEntries(const QVector<Entry> &entries)
{
    beginResetModel();
    m_entries = entries;
    std::sort(m_entries.begin(), m_entries.end(), [](const Entry &a, const Entry &b) {
        return QString::localeAwareCompare(a.displayName.toLower(), b.displayName.toLower()) < 0;
    });
    endResetModel();
    emit countChanged();
}

void ChannelDirectory::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void ChannelDirectory::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
