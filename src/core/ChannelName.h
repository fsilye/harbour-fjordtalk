// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELNAME_H
#define FJORDTALK_CHANNELNAME_H

#include <QString>

// A channel's URL name ("name") made from its display name, as Mattermost
// wants it: lower case a-z, 0-9 and "-", at most 64 characters, not
// starting or ending with "-". Letters with accents lose them (å -> a);
// other characters become "-". When too little is left (e.g. a name in
// another script), fallback is used, which must be valid itself.
QString channelNameFor(const QString &displayName, const QString &fallback);

#endif // FJORDTALK_CHANNELNAME_H
