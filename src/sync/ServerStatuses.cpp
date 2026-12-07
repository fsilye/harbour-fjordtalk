// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ServerStatuses.h"
#include "AutoAway.h"
#include "models/AccountsModel.h"
#include "models/CustomStatus.h"
#include "network/ApiClient.h"

#include <QStringList>

#include <algorithm>

namespace {

template<typename T>
bool anyBusy(const QHash<QString, T *> &statuses)
{
    return std::any_of(statuses.cbegin(), statuses.cend(),
                       [](const T *status) { return status->busy(); });
}

} // namespace

ServerStatuses::ServerStatuses(AccountsModel *accounts, ApiClient *activeApi,
                               CustomStatus *activeStatus, QObject *parent)
    : QObject(parent)
    , m_accounts(accounts)
    , m_activeApi(activeApi)
    , m_activeStatus(activeStatus)
{
    connect(accounts, &AccountsModel::countsChanged, this, &ServerStatuses::serversChanged);
    connect(accounts, &AccountsModel::countsChanged, this, &ServerStatuses::updateErrorText);
    connect(activeStatus, &CustomStatus::busyChanged, this, &ServerStatuses::onBusyChanged);
    connect(activeStatus, &CustomStatus::errorTextChanged, this,
            &ServerStatuses::updateErrorText);
}

bool ServerStatuses::hasServers() const
{
    return m_accounts->loggedInCount() > 0;
}

bool ServerStatuses::busy() const
{
    return m_activeStatus->busy() || anyBusy(m_customStatuses) || anyBusy(m_autoAways);
}

QString ServerStatuses::serverNames() const
{
    QStringList names;
    for (const Account &account : m_accounts->loggedInAccounts())
        names.append(account.displayName());
    return names.join(QStringLiteral(", "));
}

QString ServerStatuses::errorText() const
{
    return m_errorText;
}

void ServerStatuses::applyTimeOff(const QString &offPeriod, bool absent)
{
    for (const Account &account : m_accounts->loggedInAccounts()) {
        customStatusFor(account)->applyAbsence(account.userId, absent ? offPeriod : QString());
        autoAwayFor(account)->apply(offPeriod);
    }
    updateErrorText();
}

void ServerStatuses::applyMeeting(const QDateTime &until)
{
    for (const Account &account : m_accounts->loggedInAccounts())
        customStatusFor(account)->applyMeeting(account.userId, until);
}

// The shared client is compared too: while the user changes servers it can
// still be on the previous one.
CustomStatus *ServerStatuses::customStatusFor(const Account &account)
{
    if (account.id == m_accounts->activeId() && m_activeApi->token() == account.token)
        return m_activeStatus;
    ApiClient *client = m_clients.clientFor(account);
    CustomStatus *&status = m_customStatuses[account.userId];
    if (!status) {
        status = new CustomStatus(client, this);
        connect(status, &CustomStatus::busyChanged, this, &ServerStatuses::onBusyChanged);
        connect(status, &CustomStatus::errorTextChanged, this,
                &ServerStatuses::updateErrorText);
    }
    return status;
}

AutoAway *ServerStatuses::autoAwayFor(const Account &account)
{
    ApiClient *client = m_clients.clientFor(account);
    AutoAway *&autoAway = m_autoAways[account.userId];
    if (!autoAway) {
        autoAway = new AutoAway(client, account.userId, this);
        connect(autoAway, &AutoAway::busyChanged, this, &ServerStatuses::onBusyChanged);
    }
    return autoAway;
}

QStringList ServerStatuses::errorsOf(const Account &account) const
{
    const CustomStatus *status = account.id == m_accounts->activeId()
                                     ? m_activeStatus
                                     : m_customStatuses.value(account.userId);
    const AutoAway *autoAway = m_autoAways.value(account.userId);
    QStringList errors;
    if (autoAway && !autoAway->errorText().isEmpty())
        errors.append(autoAway->errorText());
    if (status && !status->errorText().isEmpty())
        errors.append(status->errorText());
    return errors;
}

void ServerStatuses::onBusyChanged()
{
    updateErrorText();
    if (!busy())
        emit settled();
}

void ServerStatuses::updateErrorText()
{
    QStringList lines;
    for (const Account &account : m_accounts->loggedInAccounts()) {
        for (const QString &error : errorsOf(account))
            lines.append(QStringLiteral("%1: %2").arg(account.displayName(), error));
    }
    const QString text = lines.join(QLatin1Char('\n'));
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
