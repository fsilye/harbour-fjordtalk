// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "DavXml.h"

#include <QXmlStreamReader>

namespace {

const QStringList TextProperties{QStringLiteral("displayname"), QStringLiteral("calendar-data"),
                                 QStringLiteral("calendar-availability"),
                                 QStringLiteral("getcontenttype"),
                                 QStringLiteral("getlastmodified"), QStringLiteral("size"),
                                 QStringLiteral("permissions")};

QStringList childNames(QXmlStreamReader &reader)
{
    QStringList names;
    while (reader.readNextStartElement()) {
        names.append(reader.name().toString());
        reader.skipCurrentElement();
    }
    return names;
}

QStringList componentNames(QXmlStreamReader &reader)
{
    QStringList names;
    while (reader.readNextStartElement()) {
        names.append(reader.attributes().value(QStringLiteral("name")).toString().toUpper());
        reader.skipCurrentElement();
    }
    return names;
}

QStringList childTexts(QXmlStreamReader &reader)
{
    QStringList texts;
    while (reader.readNextStartElement())
        texts.append(reader.readElementText(QXmlStreamReader::SkipChildElements).trimmed());
    return texts;
}

void readElement(QXmlStreamReader &reader, DavResource &resource)
{
    const QString name = reader.name().toString();
    if (name == QLatin1String("href"))
        resource.href = reader.readElementText(QXmlStreamReader::SkipChildElements).trimmed();
    else if (name == QLatin1String("resourcetype"))
        resource.types = childNames(reader);
    else if (name == QLatin1String("supported-calendar-component-set"))
        resource.components = componentNames(reader);
    else if (name == QLatin1String("calendar-user-address-set"))
        resource.addresses = childTexts(reader);
    else if (TextProperties.contains(name))
        resource.texts.insert(name, reader.readElementText(QXmlStreamReader::SkipChildElements));
}

} // namespace

QList<DavResource> DavXml::resources(const QByteArray &xml)
{
    QList<DavResource> found;
    QXmlStreamReader reader(xml);
    while (!reader.atEnd()) {
        if (reader.readNext() != QXmlStreamReader::StartElement)
            continue;
        if (reader.name() == QLatin1String("response"))
            found.append(DavResource());
        else if (!found.isEmpty())
            readElement(reader, found.last());
    }
    return found;
}
