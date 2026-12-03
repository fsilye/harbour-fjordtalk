// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_APIERROR_H
#define FJORDTALK_APIERROR_H

#include <QJsonDocument>
#include <QString>

// An error returned by the Mattermost REST API ({"id", "message",
// "status_code"}) or by the network layer.
struct ApiError
{
    bool failed = false;
    int status = 0;
    QString id;
    QString message;

    // Builds the error from an HTTP status, the response body and the
    // network layer's description (used when the body has no message).
    static ApiError fromReply(int status, const QJsonDocument &body, const QString &networkError);

    // True when the server wants a multi-factor authentication token.
    bool isMfaRequired() const;
};

#endif // FJORDTALK_APIERROR_H
