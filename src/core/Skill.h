// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// The JSON of Mattermost Agents' skills (mattermost-plugin-agents,
// customprompts/store.go, Apache-2.0; not its enterprise/ folder).

#ifndef FJORDTALK_SKILL_H
#define FJORDTALK_SKILL_H

#include <QJsonArray>
#include <QSet>
#include <QString>
#include <QVector>

// A saved instruction for an AI agent (called "custom prompt" before). Its
// text is filled in by the server when it is run (render), so only the name
// and the description are kept here.
struct Skill
{
    QString id;
    QString name;
    QString description;
    QString creatorId;
    bool shared = false; // public: others may run it
    bool pinned = false; // by the user, shown first

    bool operator==(const Skill &other) const;
    bool matches(const QString &filter) const;

    // GET /custom-prompts, with the ids of GET /custom-prompts/pins: the
    // pinned ones first, else by name, as the server sorts them.
    static QVector<Skill> listFromJson(const QJsonArray &skills, const QJsonArray &pins);
};

#endif // FJORDTALK_SKILL_H
