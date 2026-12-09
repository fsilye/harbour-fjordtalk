// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SlashCommand.h"

#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

namespace SlashCommand {

namespace {

const QChar Slash = QLatin1Char('/');

QString stringAt(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

// Hidden by Mattermost Mobile too: settings and searching of the web app,
// and logging out, which the app does itself.
bool hidden(const QString &trigger)
{
    static const QSet<QString> names{QStringLiteral("collapse"), QStringLiteral("expand"),
                                     QStringLiteral("logout"),   QStringLiteral("shortcuts"),
                                     QStringLiteral("search"),   QStringLiteral("settings")};
    return names.contains(trigger);
}

QString picture(const QString &icon)
{
    const bool usable = icon.startsWith(QLatin1String("http")) || icon.startsWith(QLatin1String("data:image/"));
    return usable ? icon : QString();
}

QString withHint(const QString &name, const QString &hint)
{
    if (hint.isEmpty())
        return name;
    return name.isEmpty() ? hint : name + QLatin1Char(' ') + hint;
}

} // namespace

bool isCommand(const QString &message)
{
    return message.startsWith(Slash);
}

QString trigger(const QString &message)
{
    static const QRegularExpression space(QStringLiteral("\\s"));
    const int end = message.indexOf(space);
    return message.left(end < 0 ? message.size() : end).toLower();
}

QString normalized(const QString &message)
{
    QString text = message;
    text.replace(QChar(0x2014), QStringLiteral("--"));
    const QString name = trigger(text);
    QString rest = text.mid(name.size());
    if (name == QLatin1String("/code")) {
        while (!rest.isEmpty() && rest.at(rest.size() - 1).isSpace())
            rest.chop(1);
        rest = rest.startsWith(QLatin1Char(' ')) ? rest.mid(1) : rest;
    } else {
        rest = rest.trimmed();
    }
    return name + QLatin1Char(' ') + rest;
}

QVector<Entry> listed(const QJsonArray &commands, const QString &term)
{
    QVector<Entry> rows;
    for (const QJsonValue &value : commands) {
        const QJsonObject command = value.toObject();
        const QString name = stringAt(command, "trigger");
        if (!command.value(QLatin1String("auto_complete")).toBool() || hidden(name)
            || !(name.startsWith(term) || stringAt(command, "display_name").startsWith(term)))
            continue;
        const QString icon = stringAt(command, "icon_url");
        rows.append({withHint(Slash + name, stringAt(command, "auto_complete_hint")),
                     stringAt(command, "auto_complete_desc"),
                     picture(icon.isEmpty() ? stringAt(command, "autocomplete_icon_data") : icon),
                     Slash + name});
    }
    std::sort(rows.begin(), rows.end(),
              [](const Entry &a, const Entry &b) { return a.text < b.text; });
    rows.erase(std::unique(rows.begin(), rows.end(),
                           [](const Entry &a, const Entry &b) { return a.text == b.text; }),
               rows.end());
    return rows;
}

QVector<Entry> suggested(const QJsonArray &suggestions)
{
    QVector<Entry> rows;
    for (const QJsonValue &value : suggestions) {
        const QJsonObject suggestion = value.toObject();
        rows.append({withHint(stringAt(suggestion, "Suggestion"), stringAt(suggestion, "Hint")),
                     stringAt(suggestion, "Description"),
                     picture(stringAt(suggestion, "IconData")),
                     Slash + stringAt(suggestion, "Complete")});
    }
    return rows;
}

} // namespace SlashCommand
