// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "NextcloudFilesModel.h"
#include "auth/NextcloudAccount.h"
#include "core/DavXml.h"
#include "core/Post.h"
#include "network/NextcloudClient.h"

#include <QLocale>

#include <algorithm>

namespace {

const QString Top = QStringLiteral("/");

const QByteArray FolderQuery = QByteArrayLiteral(
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
    "<d:propfind xmlns:d=\"DAV:\" xmlns:oc=\"http://owncloud.org/ns\">"
    "<d:prop><d:resourcetype/><d:getcontenttype/><d:getlastmodified/>"
    "<oc:size/><oc:permissions/></d:prop></d:propfind>");

QString textOf(const DavResource &resource, const char *property)
{
    return resource.texts.value(QLatin1String(property)).trimmed();
}

// "Wed, 20 Jul 2022 05:12:23 GMT"
QDateTime httpDate(const QString &text)
{
    QDateTime date =
        QLocale::c().toDateTime(text, QStringLiteral("ddd, dd MMM yyyy hh:mm:ss 'GMT'"));
    date.setTimeSpec(Qt::UTC);
    return date;
}

QString decoded(const QString &href)
{
    QString path = QUrl::fromPercentEncoding(href.toUtf8());
    while (path.endsWith(QLatin1Char('/')))
        path.chop(1);
    return path;
}

// "R": the user may share it.
bool mayShare(const DavResource &resource)
{
    return textOf(resource, "permissions").contains(QLatin1Char('R'));
}

} // namespace

NextcloudFilesModel::NextcloudFilesModel(NextcloudClient *client, NextcloudAccount *account,
                                         QObject *parent)
    : QAbstractListModel(parent)
    , m_client(client)
    , m_account(account)
    , m_path(Top)
{
}

int NextcloudFilesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant NextcloudFilesModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return QVariant();
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case NameRole:
        return entry.name;
    case PathRole:
        return childPath(entry.name);
    case FolderRole:
        return entry.folder;
    case KindRole:
        return entry.kind;
    case SizeRole:
        return entry.size;
    case ModifiedAtRole:
        return entry.modifiedAt;
    case ShareableRole:
        return entry.shareable;
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> NextcloudFilesModel::roleNames() const
{
    return {{NameRole, "name"},   {PathRole, "path"},
            {FolderRole, "folder"}, {KindRole, "kind"},
            {SizeRole, "size"},   {ModifiedAtRole, "modifiedAt"},
            {ShareableRole, "shareable"}};
}

QString NextcloudFilesModel::path() const
{
    return m_path;
}

bool NextcloudFilesModel::shareable() const
{
    return m_shareable;
}

bool NextcloudFilesModel::busy() const
{
    return m_busy;
}

QString NextcloudFilesModel::errorText() const
{
    return m_errorText;
}

void NextcloudFilesModel::open(const QString &path)
{
    if (!m_account->loggedIn())
        return;
    setBusy(true);
    setErrorText(QString());
    const int request = ++m_request;
    const QString encodedPath = QString::fromLatin1(QUrl::toPercentEncoding(path, "/"));
    m_client->propfind(m_account->server(), m_account->filesPath() + encodedPath,
                       m_account->authorization(), 1, FolderQuery,
                       [this, request, path](const NextcloudReply &reply) {
                           if (request == m_request)
                               onFolder(reply, path);
                       });
}

void NextcloudFilesModel::openParent()
{
    const QString parent = m_path.section(QLatin1Char('/'), 0, -2);
    open(parent.isEmpty() ? Top : parent);
}

void NextcloudFilesModel::reload()
{
    open(m_path);
}

void NextcloudFilesModel::clear()
{
    ++m_request;
    setBusy(false);
    setErrorText(QString());
    show(Top, false, QVector<Entry>());
}

// The reply lists the folder itself too.
void NextcloudFilesModel::onFolder(const NextcloudReply &reply, const QString &path)
{
    setBusy(false);
    if (reply.status == 401) {
        m_account->reject(); // which tells the user
        return;
    }
    if (!reply.ok()) {
        setErrorText(tr("Could not read the folder from Nextcloud: %1").arg(reply.problem()));
        return;
    }
    const QString self = decoded(m_account->filesPath()
                                 + QString::fromLatin1(QUrl::toPercentEncoding(path, "/")));
    bool shareable = false;
    QVector<Entry> entries;
    for (const DavResource &resource : DavXml::resources(reply.body)) {
        const Entry entry = entryFrom(resource);
        if (decoded(resource.href).endsWith(self))
            shareable = path != Top && entry.shareable;
        else if (!entry.name.startsWith(QLatin1Char('.')))
            entries.append(entry);
    }
    std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        return a.folder != b.folder ? a.folder : a.name.localeAwareCompare(b.name) < 0;
    });
    show(path, shareable, entries);
}

NextcloudFilesModel::Entry NextcloudFilesModel::entryFrom(const DavResource &resource)
{
    Entry entry;
    entry.name = decoded(resource.href).section(QLatin1Char('/'), -1);
    entry.folder = resource.types.contains(QStringLiteral("collection"));
    PostFile file;
    file.name = entry.name;
    file.mimeType = textOf(resource, "getcontenttype");
    entry.kind = entry.folder ? QStringLiteral("folder") : file.kind();
    entry.size = textOf(resource, "size").toDouble();
    entry.modifiedAt = httpDate(textOf(resource, "getlastmodified"));
    entry.shareable = mayShare(resource);
    return entry;
}

QString NextcloudFilesModel::childPath(const QString &name) const
{
    return (m_path == Top ? QString() : m_path) + QLatin1Char('/') + name;
}

void NextcloudFilesModel::show(const QString &path, bool shareable,
                               const QVector<Entry> &entries)
{
    beginResetModel();
    m_path = path;
    m_shareable = shareable;
    m_entries = entries;
    endResetModel();
    emit pathChanged();
    emit countChanged();
}

void NextcloudFilesModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void NextcloudFilesModel::setErrorText(const QString &text)
{
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit errorTextChanged();
}
