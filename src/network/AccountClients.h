// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_ACCOUNTCLIENTS_H
#define FJORDTALK_ACCOUNTCLIENTS_H

#include "auth/Account.h"

#include <QHash>
#include <QObject>

class ApiClient;

// One ApiClient per account, for asking every server the user is logged in
// to without disturbing the active one (Unified Unreads, the cover).
class AccountClients : public QObject
{
    Q_OBJECT

public:
    explicit AccountClients(QObject *parent = nullptr);

    // The account's client, set to its server and token.
    ApiClient *clientFor(const Account &account);

private:
    QHash<QString, ApiClient *> m_clients;
};

#endif // FJORDTALK_ACCOUNTCLIENTS_H
