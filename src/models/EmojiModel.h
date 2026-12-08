// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_EMOJIMODEL_H
#define FJORDTALK_EMOJIMODEL_H

#include "core/EmojiData.h"

#include <QAbstractListModel>
#include <QHash>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

// The emoji picker's grid: the emojis of one category, the frequently used
// ones (category FrequentCategory), or - while "filter" is set - every
// emoji whose short name contains it. pick() returns what to insert into
// the message (the Unicode characters, or :name: for Mattermost's own) and
// counts the use; the counts are kept in settings.conf. QML: "emojiModel".
class EmojiModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int category READ category WRITE setCategory NOTIFY categoryChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    // [{ index, key, imageUrl }]; index -1 is "frequently used".
    Q_PROPERTY(QVariantList categories READ categories NOTIFY categoriesChanged)

public:
    enum Roles { NameRole = Qt::UserRole + 1, ImageUrlRole };

    static constexpr int FrequentCategory = -1;
    static constexpr int FrequentCount = 32;

    explicit EmojiModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int category() const;
    void setCategory(int category);
    QString filter() const;
    void setFilter(const QString &filter);
    QVariantList categories() const;

    // The category to open the picker in: frequently used when there are any.
    Q_INVOKABLE int startCategory() const;
    Q_INVOKABLE QString pick(int row);
    // The same for an index into EmojiData::emojis().
    QString use(int emojiIndex);
    // The emoji's short name ("thumbsup"), as reactions use it.
    Q_INVOKABLE QString nameAt(int row) const;
    // Size of emoji pictures inside message text (pixels; Theme-based).
    Q_INVOKABLE void setInlineSize(int pixels);
    // The picture of an emoji by short name ("office"); empty when unknown.
    Q_INVOKABLE QString imageFor(const QString &name) const;

public slots:
    // The emoji pictures come from the active server; call when it changes.
    void refreshImages();

signals:
    void categoryChanged();
    void filterChanged();
    void countChanged();
    void categoriesChanged();

private:
    static QVariantMap categoryEntry(int index, const QString &key, const QString &image);
    void rebuild();
    bool matches(const EmojiData::Emoji &emoji) const;
    QVector<int> frequent() const;
    void saveUsage() const;

    QVector<int> m_rows; // indices into EmojiData::emojis()
    QHash<QString, int> m_usage; // image -> times picked
    int m_category = 0;
    QString m_filter;
};

#endif // FJORDTALK_EMOJIMODEL_H
