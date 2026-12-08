// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// The priority of a message as Mattermost writes it in posts, drafts and
// scheduled messages: { priority, requested_ack, persistent_notifications }.
// FjordTalk only uses the first: "important", "urgent" or empty (standard).
// Follows Mattermost Mobile (app/constants/post.ts, app/screens/
// post_priority_picker, Copyright (c) 2015-present Mattermost, Inc.,
// Apache-2.0).

#ifndef FJORDTALK_POSTPRIORITY_H
#define FJORDTALK_POSTPRIORITY_H

#include <QJsonObject>
#include <QString>

namespace PostPriority {

// What the "priority" of an object says; empty also for anything unknown.
QString read(const QJsonObject &object);

// The object's "priority" with another one. A request for acknowledgement
// stays; persistent notifications were for the old one. All three are always
// there, as the server sends no scheduled message without them.
QJsonObject changed(const QJsonObject &object, const QString &priority);

} // namespace PostPriority

#endif // FJORDTALK_POSTPRIORITY_H
