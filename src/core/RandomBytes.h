// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_RANDOMBYTES_H
#define FJORDTALK_RANDOMBYTES_H

#include <QByteArray>

// Random bytes for keys and challenges (PKCE, WebSocket handshake and
// masks). std::random_device throws when the system's random source cannot
// be opened, which a sandbox may cause; then random UUIDs (QUuid, from
// /dev/urandom or Qt's own generator) are used instead. Never throws.
QByteArray randomBytes(int count);

#endif // FJORDTALK_RANDOMBYTES_H
