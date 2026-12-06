// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_DAVXML_H
#define FJORDTALK_DAVXML_H

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

// One <response> of a WebDAV multistatus reply.
struct DavResource
{
    QString href;
    QHash<QString, QString> texts; // displayname, calendar-data, calendar-availability
    QStringList types;             // resourcetype, e.g. "collection", "calendar"
    QStringList components;        // supported-calendar-component-set, e.g. "VEVENT"
    QStringList addresses;         // calendar-user-address-set, e.g. "mailto:..."
};

namespace DavXml {

QList<DavResource> resources(const QByteArray &xml);

} // namespace DavXml

#endif // FJORDTALK_DAVXML_H
