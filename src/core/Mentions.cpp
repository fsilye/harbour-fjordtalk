// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Mentions.h"

#include <QRegularExpression>

QStringList Mentions::everyone()
{
    return {QStringLiteral("@all"), QStringLiteral("@here"), QStringLiteral("@channel")};
}

QStringList Mentions::keywords(const QJsonObject &me)
{
    const QString username = me.value(QStringLiteral("username")).toString();
    const QJsonObject notify = me.value(QStringLiteral("notify_props")).toObject();
    const QString keys = notify.value(QStringLiteral("mention_keys")).toString();
    QStringList words;
    for (const QString &key : keys.split(QLatin1Char(','))) {
        const QString word = key.trimmed();
        if (!word.isEmpty() && word.compare(username, Qt::CaseInsensitive) != 0
            && word.compare(QStringLiteral("@") + username, Qt::CaseInsensitive) != 0)
            words.append(word);
    }
    words.removeDuplicates();
    return words;
}

QString Mentions::find(const QStringList &words, const QString &message)
{
    QStringList escaped;
    for (const QString &word : words)
        escaped.append(QRegularExpression::escape(word));
    if (escaped.isEmpty())
        return QString();
    const QRegularExpression mention(
        QStringLiteral("(^|[^\\w.@-])(%1)(?![\\w-])").arg(escaped.join(QLatin1Char('|'))),
        QRegularExpression::CaseInsensitiveOption);
    return mention.match(message).captured(2);
}
