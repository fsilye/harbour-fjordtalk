// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Notifications.h"
#include "AccountAlerts.h"
#include "models/AccountsModel.h"
#include "platform/AppSettings.h"

#include <QDateTime>

#include <algorithm>

namespace {

QString keyOf(const QString &accountId, const QString &channelId)
{
    return accountId + QLatin1Char('/') + channelId;
}

QString accountOf(const QString &key)
{
    return key.section(QLatin1Char('/'), 0, 0);
}

bool contains(const QVector<Alert> &alerts, const QString &postId)
{
    return std::any_of(alerts.cbegin(), alerts.cend(),
                       [&postId](const Alert &alert) { return alert.postId == postId; });
}

} // namespace

Notifications::Notifications(AccountsModel *accounts, AppSettings *settings, QObject *parent)
    : QObject(parent)
    , m_accounts(accounts)
    , m_settings(settings)
{
    connect(accounts, &AccountsModel::countsChanged, this, &Notifications::followAccounts);
    connect(settings, &AppSettings::notificationsChanged, this, &Notifications::followAccounts);
    connect(settings, &AppSettings::notifyFromServerChanged, this, [this]() {
        for (AccountAlerts *alerts : m_alerts)
            alerts->setFollowServer(m_settings->notifyFromServer());
    });
    followAccounts();
}

bool Notifications::busy() const
{
    return m_busy;
}

QString Notifications::shownChannelId() const
{
    return m_shownChannelId;
}

void Notifications::setShownChannelId(const QString &channelId)
{
    if (m_shownChannelId == channelId)
        return;
    m_shownChannelId = channelId;
    emit shownChannelIdChanged();
    if (!channelId.isEmpty())
        remove(keyOf(m_accounts->activeId(), channelId), [](const Alert &) { return true; });
}

// A server may not tell what is read elsewhere, hence the thorough check
// while there is something to take away.
void Notifications::check()
{
    m_checking = true;
    for (AccountAlerts *alerts : m_alerts) {
        const QStringList keys = m_chats.keys();
        const QString accountId = alerts->account().id;
        alerts->check(std::any_of(keys.cbegin(), keys.cend(), [&accountId](const QString &key) {
            return accountOf(key) == accountId;
        }));
    }
    onBusyChanged();
}

void Notifications::forget(const QString &key)
{
    m_chats.remove(key);
}

void Notifications::followAccounts()
{
    for (const QString &accountId : m_alerts.keys()) {
        const Account account = m_accounts->find(accountId);
        if (!m_settings->notifications() || !account.loggedIn()
            || account.token != m_alerts.value(accountId)->account().token)
            leave(accountId);
    }
    if (!m_settings->notifications())
        return;
    for (const Account &account : m_accounts->loggedInAccounts()) {
        if (!m_alerts.contains(account.id))
            connectTo(account.id);
    }
}

void Notifications::open(const QString &accountId, const QString &channelId, const QString &name,
                         const QString &type, const QString &postId, const QString &postAt)
{
    if (m_accounts->find(accountId).loggedIn())
        emit openRequested(accountId, channelId, name, type, postId, postAt.toDouble());
}

void Notifications::connectTo(const QString &accountId)
{
    auto *alerts = new AccountAlerts(
        m_accounts->find(accountId),
        [this, accountId](const Alert &alert) { return wanted(accountId, alert); }, this);
    m_alerts.insert(accountId, alerts);
    alerts->setFollowServer(m_settings->notifyFromServer());
    connect(alerts, &AccountAlerts::busyChanged, this, &Notifications::onBusyChanged);
    connect(alerts, &AccountAlerts::found, this,
            [this, accountId](const Alerts &found) { add(accountId, found); });
    connect(alerts, &AccountAlerts::channelRead, this,
            [this, accountId](const QString &channelId, qint64 until) {
                remove(keyOf(accountId, channelId),
                       [until](const Alert &alert) { return alert.createdAt <= until; });
            });
    connect(alerts, &AccountAlerts::threadRead, this,
            [this, accountId](const QString &rootId, qint64 until) {
                removeEverywhere(accountId, [rootId, until](const Alert &alert) {
                    return alert.rootId == rootId && alert.createdAt <= until;
                });
            });
    connect(alerts, &AccountAlerts::deleted, this,
            [this, accountId](const QString &postId) {
                removeEverywhere(accountId, [postId](const Alert &alert) {
                    return alert.postId == postId || alert.rootId == postId;
                });
            });
}

// May be called from a handler of an answer it got.
void Notifications::leave(const QString &accountId)
{
    AccountAlerts *alerts = m_alerts.take(accountId);
    alerts->disconnect(this);
    alerts->deleteLater();
    removeEverywhere(accountId, [](const Alert &) { return true; });
    onBusyChanged();
}

bool Notifications::wanted(const QString &accountId, const Alert &alert) const
{
    if (alert.channelId == m_shownChannelId && accountId == m_accounts->activeId())
        return false;
    switch (alert.kind) {
    case Alert::Direct: return m_settings->notifyDirect();
    case Alert::Everyone: return m_settings->notifyEveryone();
    case Alert::Keyword: return m_settings->notifyKeywords();
    case Alert::Activity:
    case Alert::Reply: return m_settings->notifyFromServer();
    default: return m_settings->notifyMentions();
    }
}

void Notifications::add(const QString &accountId, const Alerts &alerts)
{
    QStringList keys;
    for (const Alert &alert : alerts) {
        const QString key = keyOf(accountId, alert.channelId);
        // The chat may have been opened since it was asked about.
        if (!wanted(accountId, alert) || contains(m_chats.value(key), alert.postId))
            continue;
        m_chats[key].append(alert);
        keys.append(key);
    }
    keys.removeDuplicates();
    for (const QString &key : keys)
        publish(key, false);
}

void Notifications::remove(const QString &key, Done done)
{
    const auto chat = m_chats.find(key);
    if (chat == m_chats.end())
        return;
    const int before = chat->size();
    chat->erase(std::remove_if(chat->begin(), chat->end(), done), chat->end());
    if (chat->isEmpty()) {
        m_chats.erase(chat);
        emit withdrawn(key);
    } else if (chat->size() < before) {
        publish(key, true);
    }
}

void Notifications::removeEverywhere(const QString &accountId, Done done)
{
    for (const QString &key : m_chats.keys()) {
        if (accountOf(key) == accountId)
            remove(key, done);
    }
}

void Notifications::publish(const QString &key, bool quiet)
{
    const Alerts alerts = m_chats.value(key);
    const Alert latest = alerts.last();
    const QString accountId = accountOf(key);
    const QVariantList arguments{accountId,          latest.channelId,
                                 latest.channelName, latest.channelType,
                                 latest.postId,      QString::number(latest.createdAt)};
    emit published({{QStringLiteral("key"), key},
                    {QStringLiteral("summary"), summary(accountId, latest)},
                    {QStringLiteral("body"), body(latest)},
                    {QStringLiteral("count"), alerts.size()},
                    {QStringLiteral("time"), QDateTime::fromMSecsSinceEpoch(latest.createdAt)},
                    {QStringLiteral("arguments"), arguments}},
                   quiet);
}

// The server's name only when there are several.
QString Notifications::summary(const QString &accountId, const Alert &alert) const
{
    if (m_accounts->loggedInCount() < 2)
        return alert.channelName;
    return alert.channelName + QStringLiteral(" · ") + m_accounts->find(accountId).displayName();
}

QString Notifications::body(const Alert &alert) const
{
    const bool named = alert.channelType != QLatin1String("D"); // else the summary says who
    if (alert.kind == Alert::Reply)
        return replyBody(alert);
    if (!m_settings->notificationText())
        return named ? tr("New message from %1").arg(alert.author) : tr("New message");
    const QString text = alert.answering ? tr("Is writing an answer")
                         : alert.text.isEmpty() ? tr("Attachment") : alert.text;
    return named ? alert.author + QStringLiteral(": ") + text : text;
}

// A reply in a thread the user follows.
QString Notifications::replyBody(const Alert &alert) const
{
    if (!m_settings->notificationText())
        return tr("New reply from %1").arg(alert.author);
    return tr("%1 replied: %2").arg(alert.author,
                                    alert.text.isEmpty() ? tr("Attachment") : alert.text);
}

void Notifications::onBusyChanged()
{
    const bool busy = std::any_of(m_alerts.cbegin(), m_alerts.cend(),
                                  [](const AccountAlerts *alerts) { return alerts->busy(); });
    if (m_busy != busy) {
        m_busy = busy;
        emit busyChanged();
    }
    if (!busy && m_checking) {
        m_checking = false;
        emit finished();
    }
}
