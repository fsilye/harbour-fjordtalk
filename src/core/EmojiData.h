// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_EMOJIDATA_H
#define FJORDTALK_EMOJIDATA_H

#include <QHash>
#include <QJsonArray>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

// Mattermost's emoji set: the data comes from emoji/emoji.json (built from
// Mattermost Mobile's emoji data by tools/build-emoji-data.py); the pictures
// are served by the user's Mattermost server at /static/emoji/<image>.png,
// so they look exactly as in the other Mattermost apps. EmojiCache keeps a
// copy of every picture on the phone; once there, the local file is used,
// so emoji work offline. One shared instance (instance()), loaded once.
class EmojiData
{
public:
    struct Emoji
    {
        QString image;       // e.g. "1f600" or "mattermost"
        int category = 0;
        QStringList names;   // short names, the first is the main one
        QString text;        // the Unicode characters; empty for custom ones
    };

    struct Category
    {
        QString key;   // e.g. "smileys-emotion"
        QString image; // the emoji that stands for it
    };

    static EmojiData &instance();

    bool load(const QString &path);
    const QVector<Emoji> &emojis() const;
    const QVector<Category> &categories() const;

    // The server whose pictures are used ("https://chat.example.com").
    void setServer(const QString &server);
    QString server() const;
    // The folder with the downloaded pictures (<image>.png).
    void setCacheFolder(const QString &folder);
    QString cacheFolder() const;
    bool isCached(const QString &image) const;
    void markCached(const QString &image);
    void setInlineSize(int pixels);
    QString imageUrl(const QString &image) const;
    // By short name ("thumbsup"); empty when it is not in the set.
    QString imageUrlForName(const QString &name) const;

    // The emojis (indices into emojis()) with a short name that contains the
    // term, those with one that starts with it first.
    QVector<int> search(const QString &term) const;

    // Replaces :short_names: and Unicode emoji in already HTML-escaped text
    // with <img> tags for Qt StyledText.
    QString toStyledText(const QString &escaped) const;

private:
    EmojiData() = default;
    void loadCategories(const QJsonArray &categories);
    void loadEmojis(const QJsonArray &emojis);
    void buildIndex();
    QString shortcodesToHtml(const QString &text) const;
    QString unicodeToHtml(const QString &text) const;
    QString imgTag(const QString &image) const;

    QVector<Emoji> m_emojis;
    QVector<Category> m_categories;
    QHash<QString, QString> m_imageByName;
    QHash<QString, QString> m_imageByText;
    int m_longestText = 0;
    QString m_server;
    QString m_cacheFolder;
    QSet<QString> m_cached;
    int m_inlineSize = 32;
};

#endif // FJORDTALK_EMOJIDATA_H
