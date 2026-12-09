// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Which commands are listed, and how a command is sent, follows Mattermost
// Mobile (app/components/autocomplete/slash_suggestion and
// app/actions/remote/command.ts, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0).

#ifndef FJORDTALK_SLASHCOMMAND_H
#define FJORDTALK_SLASHCOMMAND_H

#include <QJsonArray>
#include <QString>
#include <QVector>

// Slash commands ("/away", "/invite @kari"): a message that starts with "/"
// is run by the server instead of being posted.
namespace SlashCommand {

// One row of suggestions.
struct Entry
{
    QString title;   // e.g. "/invite @[username]"
    QString detail;  // what it does
    QString iconUrl; // http(s) or data: URL, or empty
    QString text;    // to write, e.g. "/invite"
};

bool isCommand(const QString &message);
// "/Away" → "/away"; also from "/away now".
QString trigger(const QString &message);
// As the server wants it: the trigger in lowercase, one space, the rest
// trimmed (only at the end for /code), and an em dash as "--", which the
// keyboard may have made of it.
QString normalized(const QString &message);
// GET /api/v4/commands: those to be completed whose trigger or name starts
// with term, by trigger. Not those that make no sense on a phone.
QVector<Entry> listed(const QJsonArray &commands, const QString &term);
// GET .../commands/autocomplete_suggestions: the arguments of a command.
QVector<Entry> suggested(const QJsonArray &suggestions);

} // namespace SlashCommand

#endif // FJORDTALK_SLASHCOMMAND_H
