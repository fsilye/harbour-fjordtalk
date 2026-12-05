// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AccountClients.h"
#include "ApiClient.h"

AccountClients::AccountClients(QObject *parent)
    : QObject(parent)
{
}

ApiClient *AccountClients::clientFor(const Account &account)
{
    ApiClient *&client = m_clients[account.id];
    if (!client)
        client = new ApiClient(this);
    client->setServer(QUrl(account.server));
    client->setToken(account.token);
    return client;
}
