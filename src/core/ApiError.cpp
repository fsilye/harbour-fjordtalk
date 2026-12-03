// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ApiError.h"

#include <QJsonObject>
#include <QStringList>

namespace {

// Same ids as MFA_EXPECTED_ERRORS in Mattermost Mobile (app/screens/login/form.tsx).
const QStringList MfaErrorIds = {
    QStringLiteral("mfa.validate_token.authenticate.app_error"),
    QStringLiteral("ent.mfa.validate_token.authenticate.app_error"),
};

} // namespace

ApiError ApiError::fromReply(int status, const QJsonDocument &body, const QString &networkError)
{
    const QJsonObject object = body.object();
    ApiError error;
    error.failed = true;
    error.status = status;
    error.id = object.value(QStringLiteral("id")).toString();
    error.message = object.value(QStringLiteral("message")).toString();
    if (error.message.isEmpty())
        error.message = networkError;
    return error;
}

bool ApiError::isMfaRequired() const
{
    return MfaErrorIds.contains(id);
}
