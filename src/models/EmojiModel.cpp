// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "EmojiModel.h"
#include "auth/AccountStore.h"
#include "core/EmojiData.h"

#include <QSettings>
#include <QVariantMap>

#include <algorithm>

namespace {

const QString UsageKey = QStringLiteral("emoji/usage");

const EmojiData &emojiData()
{
    return EmojiData::instance();
}

} // namespace

EmojiModel::EmojiModel(QObject *parent)
    : QAbstractListModel(parent)
{
    const QVariantMap usage = QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
                                  .value(UsageKey).toMap();
    for (auto it = usage.constBegin(); it != usage.constEnd(); ++it)
        m_usage.insert(it.key(), it.value().toInt());
    rebuild();
}

int EmojiModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant EmojiModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return QVariant();
    const EmojiData::Emoji &emoji = emojiData().emojis().at(m_rows.at(index.row()));
    switch (role) {
    case NameRole: return emoji.names.value(0);
    case ImageUrlRole: return emojiData().imageUrl(emoji.image);
    default: return QVariant();
    }
}

QHash<int, QByteArray> EmojiModel::roleNames() const
{
    return {{NameRole, "name"}, {ImageUrlRole, "imageUrl"}};
}

int EmojiModel::category() const
{
    return m_category;
}

void EmojiModel::setCategory(int category)
{
    if (m_category == category)
        return;
    m_category = category;
    emit categoryChanged();
    rebuild();
}

QString EmojiModel::filter() const
{
    return m_filter;
}

void EmojiModel::setFilter(const QString &filter)
{
    const QString cleaned = filter.trimmed().toLower();
    if (m_filter == cleaned)
        return;
    m_filter = cleaned;
    emit filterChanged();
    rebuild();
}

QVariantList EmojiModel::categories() const
{
    QVariantList list{categoryEntry(FrequentCategory, QStringLiteral("frequent"),
                                    QStringLiteral("1f552"))}; // a clock
    const auto &categories = emojiData().categories();
    for (int i = 0; i < categories.size(); ++i)
        list.append(categoryEntry(i, categories.at(i).key, categories.at(i).image));
    return list;
}

QVariantMap EmojiModel::categoryEntry(int index, const QString &key, const QString &image)
{
    return {{QStringLiteral("index"), index},
            {QStringLiteral("key"), key},
            {QStringLiteral("imageUrl"), emojiData().imageUrl(image)}};
}

int EmojiModel::startCategory() const
{
    return m_usage.isEmpty() ? 0 : FrequentCategory;
}

QString EmojiModel::pick(int row)
{
    if (row < 0 || row >= m_rows.size())
        return QString();
    return use(m_rows.at(row));
}

QString EmojiModel::use(int emojiIndex)
{
    const EmojiData::Emoji &emoji = emojiData().emojis().at(emojiIndex);
    m_usage[emoji.image] += 1;
    saveUsage();
    if (emoji.text.isEmpty())
        return QLatin1Char(':') + emoji.names.value(0) + QLatin1Char(':');
    return emoji.text;
}

QString EmojiModel::nameAt(int row) const
{
    if (row < 0 || row >= m_rows.size())
        return QString();
    return emojiData().emojis().at(m_rows.at(row)).names.value(0);
}

void EmojiModel::setInlineSize(int pixels)
{
    EmojiData::instance().setInlineSize(pixels);
}

void EmojiModel::refreshImages()
{
    if (!m_rows.isEmpty())
        emit dataChanged(index(0), index(m_rows.size() - 1), {ImageUrlRole});
    emit categoriesChanged();
}

void EmojiModel::rebuild()
{
    beginResetModel();
    m_rows.clear();
    if (m_filter.isEmpty() && m_category == FrequentCategory) {
        m_rows = frequent();
    } else {
        const auto &emojis = emojiData().emojis();
        for (int i = 0; i < emojis.size(); ++i) {
            if (matches(emojis.at(i)))
                m_rows.append(i);
        }
    }
    endResetModel();
    emit countChanged();
}

// With a search: any short name contains it; without: the category.
bool EmojiModel::matches(const EmojiData::Emoji &emoji) const
{
    if (m_filter.isEmpty())
        return emoji.category == m_category;
    return std::any_of(emoji.names.cbegin(), emoji.names.cend(),
                       [this](const QString &name) { return name.contains(m_filter); });
}

// The most picked emojis, most picked first.
QVector<int> EmojiModel::frequent() const
{
    QVector<int> rows;
    const auto &emojis = emojiData().emojis();
    for (int i = 0; i < emojis.size(); ++i) {
        if (m_usage.contains(emojis.at(i).image))
            rows.append(i);
    }
    std::stable_sort(rows.begin(), rows.end(), [this, &emojis](int a, int b) {
        return m_usage.value(emojis.at(a).image) > m_usage.value(emojis.at(b).image);
    });
    if (rows.size() > FrequentCount)
        rows.resize(FrequentCount);
    return rows;
}

void EmojiModel::saveUsage() const
{
    QVariantMap usage;
    for (auto it = m_usage.constBegin(); it != m_usage.constEnd(); ++it)
        usage.insert(it.key(), it.value());
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat).setValue(UsageKey, usage);
}

QString EmojiModel::imageFor(const QString &name) const
{
    return EmojiData::instance().imageUrlForName(name);
}
