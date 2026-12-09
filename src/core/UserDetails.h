// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_USERDETAILS_H
#define FJORDTALK_USERDETAILS_H

#include <QJsonObject>
#include <QVariantMap>

// A user (/api/v4/users/{id} or /users/me) for QML: username, fullName
// (first and last name), nickname, position, email (empty when the server
// does not show it), timeZone (an IANA name such as "Europe/Oslo", the
// automatic or the manual one as the user chose; empty when unknown) and
// bot (bool).
QVariantMap userDetails(const QJsonObject &user);

#endif // FJORDTALK_USERDETAILS_H
