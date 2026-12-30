// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_SAFELINK_H
#define FJORDTALK_SAFELINK_H

#include <QString>

// Which addresses from a server or an integration FjordTalk follows. A
// server's links are not trusted blindly (as Mattermost Desktop fixed for
// CVE-2026-1046 and CVE-2026-75025): no file:, no other apps' schemes, no
// addresses on the phone itself.
namespace SafeLink {

// A link the user may open in another app: http, https or mailto.
bool canOpen(const QString &url);
// A picture to load: http or https only.
bool isWebAddress(const QString &url);

} // namespace SafeLink

#endif // FJORDTALK_SAFELINK_H
