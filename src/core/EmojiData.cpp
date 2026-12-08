// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "EmojiData.h"

#include <QDir>
#include <QFile>
#include <QUrl>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include <algorithm>

namespace {

const QChar VariationSelector(0xFE0F);

// "1f590-fe0f" -> the characters U+1F590 U+FE0F; empty for custom images.
QString textOf(const QString &image)
{
    QString text;
    for (const QString &hex : image.split(QLatin1Char('-'))) {
        bool ok = false;
        const uint codePoint = hex.toUInt(&ok, 16);
        if (!ok)
            return QString();
        text += QString::fromUcs4(&codePoint, 1);
    }
    return text;
}

bool mayStartEmoji(QChar c)
{
    return c.unicode() >= 0x2000 || c.isSurrogate() || c.unicode() == 0x00A9
           || c.unicode() == 0x00AE;
}

} // namespace

EmojiData &EmojiData::instance()
{
    static EmojiData data;
    return data;
}

bool EmojiData::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    loadCategories(root.value(QStringLiteral("categories")).toArray());
    loadEmojis(root.value(QStringLiteral("emojis")).toArray());
    buildIndex();
    return !m_emojis.isEmpty();
}

void EmojiData::loadCategories(const QJsonArray &categories)
{
    for (const QJsonValue &value : categories) {
        const QJsonObject category = value.toObject();
        m_categories.append({category.value(QStringLiteral("key")).toString(),
                             category.value(QStringLiteral("image")).toString()});
    }
}

// Each emoji is [image, category index, [short names]].
void EmojiData::loadEmojis(const QJsonArray &emojis)
{
    for (const QJsonValue &value : emojis) {
        const QJsonArray fields = value.toArray();
        Emoji emoji;
        emoji.image = fields.at(0).toString();
        emoji.category = fields.at(1).toInt();
        for (const QJsonValue &name : fields.at(2).toArray())
            emoji.names.append(name.toString());
        emoji.text = textOf(emoji.image);
        m_emojis.append(emoji);
    }
}

void EmojiData::buildIndex()
{
    for (const Emoji &emoji : m_emojis) {
        for (const QString &name : emoji.names)
            m_imageByName.insert(name, emoji.image);
        if (emoji.text.isEmpty())
            continue;
        QString bare = emoji.text;
        bare.remove(VariationSelector); // "❤" as well as "❤️"
        for (const QString &text : {emoji.text, bare}) {
            m_imageByText.insert(text, emoji.image);
            m_longestText = qMax(m_longestText, text.size());
        }
    }
}

const QVector<EmojiData::Emoji> &EmojiData::emojis() const
{
    return m_emojis;
}

const QVector<EmojiData::Category> &EmojiData::categories() const
{
    return m_categories;
}

void EmojiData::setServer(const QString &server)
{
    m_server = server;
}

void EmojiData::setInlineSize(int pixels)
{
    m_inlineSize = pixels;
}

QString EmojiData::server() const
{
    return m_server;
}

void EmojiData::setCacheFolder(const QString &folder)
{
    m_cacheFolder = folder;
    m_cached.clear();
    for (const QString &file : QDir(folder).entryList({QStringLiteral("*.png")}, QDir::Files))
        m_cached.insert(file.left(file.size() - 4));
}

QString EmojiData::cacheFolder() const
{
    return m_cacheFolder;
}

bool EmojiData::isCached(const QString &image) const
{
    return m_cached.contains(image);
}

void EmojiData::markCached(const QString &image)
{
    m_cached.insert(image);
}

// The phone's copy when there is one, else the server's picture.
QString EmojiData::imageUrl(const QString &image) const
{
    if (m_cached.contains(image))
        return QUrl::fromLocalFile(m_cacheFolder + QLatin1Char('/') + image
                                   + QStringLiteral(".png")).toString();
    if (m_server.isEmpty())
        return QString();
    return m_server + QStringLiteral("/static/emoji/") + image + QStringLiteral(".png");
}

QString EmojiData::imageUrlForName(const QString &name) const
{
    const QString image = m_imageByName.value(name);
    return image.isEmpty() ? QString() : imageUrl(image);
}

QVector<int> EmojiData::search(const QString &term) const
{
    const auto starts = [&term](const QString &name) { return name.startsWith(term); };
    const auto contains = [&term](const QString &name) { return name.contains(term); };
    QVector<int> first;
    QVector<int> rest;
    for (int i = 0; i < m_emojis.size(); ++i) {
        const QStringList &names = m_emojis.at(i).names;
        if (std::any_of(names.cbegin(), names.cend(), starts))
            first.append(i);
        else if (std::any_of(names.cbegin(), names.cend(), contains))
            rest.append(i);
    }
    return first + rest;
}

QString EmojiData::toStyledText(const QString &escaped) const
{
    if (m_server.isEmpty() && m_cached.isEmpty())
        return escaped;
    return unicodeToHtml(shortcodesToHtml(escaped));
}

QString EmojiData::shortcodesToHtml(const QString &text) const
{
    static const QRegularExpression shortcode(QStringLiteral(":([a-z0-9_+\\-]+):"));
    QString out;
    int pos = 0;
    QRegularExpressionMatchIterator it = shortcode.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        const QString image = m_imageByName.value(match.captured(1));
        if (image.isEmpty() || imageUrl(image).isEmpty())
            continue; // unknown, or no picture to show: keep the text
        out += text.mid(pos, match.capturedStart() - pos) + imgTag(image);
        pos = match.capturedEnd();
    }
    return out + text.mid(pos);
}

// At every character that may start an emoji, the longest known emoji
// sequence there is replaced.
QString EmojiData::unicodeToHtml(const QString &text) const
{
    QString out;
    int i = 0;
    while (i < text.size()) {
        int length = mayStartEmoji(text.at(i)) ? qMin(m_longestText, text.size() - i) : 0;
        for (; length > 0; --length) {
            const QString image = m_imageByText.value(text.mid(i, length));
            if (!image.isEmpty() && !imageUrl(image).isEmpty()) {
                out += imgTag(image);
                break;
            }
        }
        out += length > 0 ? QString() : QString(text.at(i));
        i += qMax(length, 1);
    }
    return out;
}

QString EmojiData::imgTag(const QString &image) const
{
    return QStringLiteral("<img src=\"%1\" width=\"%2\" height=\"%2\">")
        .arg(imageUrl(image))
        .arg(m_inlineSize);
}
