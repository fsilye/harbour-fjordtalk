// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_SERVERURL_H
#define FJORDTALK_SERVERURL_H

#include <QString>
#include <QUrl>

// Pure helpers for turning what the user typed into a Mattermost server URL
// and for building REST endpoint URLs below it.
namespace ServerUrl {

// "chat.example.com/" -> "https://chat.example.com". Returns an invalid URL
// when the input cannot be a server address.
QUrl normalize(const QString &input);

// Server URL + "/api/v4/users/me" (the path may carry a "?query").
QUrl endpoint(const QUrl &server, const QString &path);

// True when both addresses normalize to the same server.
bool sameServer(const QString &a, const QString &b);

} // namespace ServerUrl

#endif // FJORDTALK_SERVERURL_H
