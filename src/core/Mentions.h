// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_MENTIONS_H
#define FJORDTALK_MENTIONS_H

#include <QJsonObject>
#include <QString>
#include <QStringList>

// What counts as a mention in the text of a message.
namespace Mentions {

// "@all", "@here" and "@channel".
QStringList everyone();

// The user's keywords: the mention keys of their notification settings
// (/users/me), without the username, which is mentioned anyway.
QStringList keywords(const QJsonObject &me);

// The first of the words in the message, as written there, or empty. Only as
// a word of its own: not part of an e-mail address or a longer word or
// username. Case does not matter, as in Mattermost.
QString find(const QStringList &words, const QString &message);

} // namespace Mentions

#endif // FJORDTALK_MENTIONS_H
