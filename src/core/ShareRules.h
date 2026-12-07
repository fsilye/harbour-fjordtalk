// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_SHARERULES_H
#define FJORDTALK_SHARERULES_H

#include <QJsonObject>
#include <QList>

// What a Nextcloud server's administrator allows for public links.
struct ShareRules
{
    bool linksAllowed = false;
    bool passwordRequired = false;
    bool expiryRequired = false;
    int defaultDays = 0; // until a link expires; 0: never
    int maxDays = 0;     // when expiryRequired

    // "data" of /ocs/v2.php/cloud/capabilities.
    static ShareRules fromCapabilities(const QJsonObject &data);
    // After how many days a link may expire, for the user to choose from,
    // rising; 0 (never) comes first when it is allowed.
    QList<int> expiryChoices() const;
};

#endif // FJORDTALK_SHARERULES_H
