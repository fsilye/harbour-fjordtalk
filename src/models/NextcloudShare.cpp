// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudShare.h"
#include "auth/NextcloudAccount.h"
#include "network/NextcloudClient.h"

#include <QDate>
#include <QJsonObject>

namespace {

const QString RulesPath = QStringLiteral("/ocs/v2.php/cloud/capabilities?format=json");
const QString SharesPath = QStringLiteral("/ocs/v2.php/apps/files_sharing/api/v1/shares");
const QString JsonFormat = QStringLiteral("?format=json");

// An empty date means "never": without one the server sets its usual date.
NextcloudClient::Form linkForm(const QString &path, const QString &password, int days)
{
    const QString expires =
        days > 0 ? QDate::currentDate().addDays(days).toString(Qt::ISODate) : QString();
    NextcloudClient::Form form{{QStringLiteral("path"), path},
                               {QStringLiteral("shareType"), QStringLiteral("3")}, // public link
                               {QStringLiteral("permissions"), QStringLiteral("1")}, // read
                               {QStringLiteral("expireDate"), expires}};
    if (!password.isEmpty())
        form.append({QStringLiteral("password"), password});
    return form;
}

} // namespace

NextcloudShare::NextcloudShare(NextcloudClient *client, NextcloudAccount *account,
                               QObject *parent)
    : QObject(parent)
    , m_client(client)
    , m_account(account)
{
}

bool NextcloudShare::busy() const
{
    return m_busy;
}

QString NextcloudShare::errorText() const
{
    return m_errorText;
}

bool NextcloudShare::ready() const
{
    return m_rules.linksAllowed;
}

bool NextcloudShare::passwordRequired() const
{
    return m_rules.passwordRequired;
}

QVariantList NextcloudShare::expiryChoices() const
{
    QVariantList choices;
    for (int days : m_rules.expiryChoices())
        choices.append(days);
    return choices;
}

int NextcloudShare::defaultDays() const
{
    return m_rules.defaultDays;
}

void NextcloudShare::prepare()
{
    cancel();
    setRules(ShareRules());
    setBusy(true);
    const int request = m_request;
    m_client->getOcs(m_account->server(), RulesPath, m_account->authorization(),
                     [this, request](const NextcloudReply &reply) {
                         if (request == m_request)
                             onRules(reply);
                     });
}

void NextcloudShare::create(const QString &path, const QString &password, int days)
{
    if (m_busy || !ready())
        return;
    setBusy(true);
    setErrorText(QString());
    const int request = m_request;
    m_client->postOcs(m_account->server(), SharesPath + JsonFormat, m_account->authorization(),
                      linkForm(path, password, days),
                      [this, request](const NextcloudReply &reply) {
                          if (request == m_request)
                              onCreated(reply);
                          else
                              deleteShare(reply);
                      });
}

void NextcloudShare::cancel()
{
    ++m_request;
    setBusy(false);
    setErrorText(QString());
}

void NextcloudShare::onRules(const NextcloudReply &reply)
{
    if (!accept(reply))
        return;
    const ShareRules rules = ShareRules::fromCapabilities(reply.ocsData());
    if (!rules.linksAllowed)
        setErrorText(tr("This Nextcloud server does not allow sharing with a link."));
    setRules(rules);
}

void NextcloudShare::onCreated(const NextcloudReply &reply)
{
    if (!accept(reply))
        return;
    const QString url = reply.ocsData().value(QStringLiteral("url")).toString();
    if (url.startsWith(QLatin1String("http")))
        emit created(url);
    else
        setErrorText(tr("Nextcloud did not give a link."));
}

// Best effort: the user can also delete it in Nextcloud.
void NextcloudShare::deleteShare(const NextcloudReply &reply)
{
    const QString id = reply.ocsData().value(QStringLiteral("id")).toVariant().toString();
    if (reply.ok() && !id.isEmpty() && m_account->loggedIn())
        m_client->deleteOcs(m_account->server(), SharesPath + QLatin1Char('/') + id + JsonFormat,
                            m_account->authorization(), [](const NextcloudReply &) {});
}

bool NextcloudShare::accept(const NextcloudReply &reply)
{
    setBusy(false);
    if (reply.status == 401) {
        m_account->reject();
        setErrorText(m_account->errorText());
    } else if (!reply.ok()) {
        setErrorText(tr("Could not share from Nextcloud: %1").arg(reply.ocsProblem()));
    }
    return reply.ok();
}

void NextcloudShare::setRules(const ShareRules &rules)
{
    m_rules = rules;
    emit rulesChanged();
}

void NextcloudShare::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void NextcloudShare::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
