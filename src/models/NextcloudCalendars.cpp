// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudCalendars.h"
#include "auth/AccountStore.h"
#include "auth/NextcloudAccount.h"
#include "core/DavXml.h"
#include "network/NextcloudClient.h"

#include <QSettings>

#include <algorithm>

namespace {

const QString ChosenKey = QStringLiteral("meetingStatus/calendars");

const QByteArray CalendarsQuery = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
    "<d:propfind xmlns:d=\"DAV:\" xmlns:c=\"urn:ietf:params:xml:ns:caldav\">"
    "<d:prop><d:displayname/><d:resourcetype/><c:supported-calendar-component-set/></d:prop>"
    "</d:propfind>");

// Not the inbox, the trash bin, a deleted calendar or a task list.
bool holdsEvents(const DavResource &resource)
{
    return resource.types.contains(QStringLiteral("calendar"))
           && !resource.types.contains(QStringLiteral("deleted-calendar"))
           && (resource.components.isEmpty()
               || resource.components.contains(QStringLiteral("VEVENT")));
}

// "/remote.php/dav/calendars/jane/work/" -> "work"
QString folderName(const QString &href)
{
    return href.section(QLatin1Char('/'), -1, -1, QString::SectionSkipEmpty);
}

} // namespace

NextcloudCalendars::NextcloudCalendars(NextcloudClient *client, NextcloudAccount *account,
                                       QObject *parent)
    : QAbstractListModel(parent)
    , m_client(client)
    , m_account(account)
    , m_chosen(QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
                   .value(ChosenKey)
                   .toStringList())
{
}

int NextcloudCalendars::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_calendars.size();
}

QVariant NextcloudCalendars::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_calendars.size())
        return QVariant();
    const Calendar &calendar = m_calendars.at(index.row());
    switch (role) {
    case CalendarIdRole:
        return calendar.id;
    case NameRole:
        return calendar.name;
    case ChosenRole:
        return m_chosen.contains(calendar.id);
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> NextcloudCalendars::roleNames() const
{
    return {{CalendarIdRole, "calendarId"}, {NameRole, "name"}, {ChosenRole, "chosen"}};
}

bool NextcloudCalendars::busy() const
{
    return m_busy;
}

QString NextcloudCalendars::errorText() const
{
    return m_errorText;
}

QStringList NextcloudCalendars::chosen() const
{
    return m_chosen;
}

void NextcloudCalendars::load()
{
    if (!m_account->loggedIn())
        return;
    setBusy(true);
    setErrorText(QString());
    const int request = ++m_request;
    m_client->propfind(m_account->server(), m_account->calendarHomePath(),
                       m_account->authorization(), 1, CalendarsQuery,
                       [this, request](const NextcloudReply &reply) {
                           if (request == m_request)
                               onCalendars(reply);
                       });
}

void NextcloudCalendars::toggle(const QString &calendarId)
{
    QStringList chosen = m_chosen;
    if (chosen.removeAll(calendarId) == 0)
        chosen.append(calendarId);
    setChosen(chosen);
}

void NextcloudCalendars::clear()
{
    ++m_request;
    setBusy(false);
    setErrorText(QString());
    show(QVector<Calendar>());
    setChosen(QStringList());
}

void NextcloudCalendars::onCalendars(const NextcloudReply &reply)
{
    setBusy(false);
    if (reply.status == 401) {
        m_account->reject(); // which tells the user
        return;
    }
    if (!reply.ok()) {
        setErrorText(tr("Could not read the calendars from Nextcloud: %1").arg(reply.problem()));
        return;
    }
    QVector<Calendar> calendars;
    for (const DavResource &resource : DavXml::resources(reply.body)) {
        if (!holdsEvents(resource))
            continue;
        const QString id = folderName(resource.href);
        const QString name = resource.texts.value(QStringLiteral("displayname")).trimmed();
        calendars.append({id, name.isEmpty() ? id : name});
    }
    std::sort(calendars.begin(), calendars.end(), [](const Calendar &a, const Calendar &b) {
        return a.name.localeAwareCompare(b.name) < 0;
    });
    show(calendars);
}

void NextcloudCalendars::show(const QVector<Calendar> &calendars)
{
    beginResetModel();
    m_calendars = calendars;
    endResetModel();
    emit countChanged();
}

void NextcloudCalendars::setChosen(const QStringList &chosen)
{
    if (m_chosen == chosen)
        return;
    m_chosen = chosen;
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat).setValue(ChosenKey, chosen);
    if (!m_calendars.isEmpty())
        emit dataChanged(index(0), index(m_calendars.size() - 1), {ChosenRole});
    emit chosenChanged();
}

void NextcloudCalendars::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void NextcloudCalendars::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
