// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "MessageAttachment.h"
#include "Markdown.h"
#include "SafeLink.h"

#include <QJsonArray>
#include <QJsonValue>

namespace {

QString valueOf(const QJsonObject &object, const char *key)
{
    const QJsonValue value = object.value(QLatin1String(key));
    if (value.isDouble())
        return QString::number(value.toDouble());
    return value.toString();
}

// The names the web app knows; anything else is used as it is.
QString colorOf(const QString &color)
{
    if (color == QLatin1String("good"))
        return QStringLiteral("#00c100");
    if (color == QLatin1String("warning"))
        return QStringLiteral("#dede01");
    if (color == QLatin1String("danger"))
        return QStringLiteral("#e40303");
    return color;
}

QVariantList optionsOf(const QJsonArray &options)
{
    QVariantList list;
    for (const QJsonValue &value : options) {
        const QJsonObject option = value.toObject();
        list.append(QVariantMap{{QStringLiteral("text"), valueOf(option, "text")},
                                {QStringLiteral("value"), valueOf(option, "value")}});
    }
    return list;
}

AttachmentField fieldOf(const QJsonObject &object)
{
    return {valueOf(object, "title"), Markdown::toStyledText(valueOf(object, "value")),
            object.value(QStringLiteral("short")).toBool()};
}

} // namespace

QVariantMap AttachmentAction::toVariant() const
{
    return {{QStringLiteral("id"), id},           {QStringLiteral("name"), name},
            {QStringLiteral("type"), type},       {QStringLiteral("style"), style},
            {QStringLiteral("cookie"), cookie},   {QStringLiteral("dataSource"), dataSource},
            {QStringLiteral("options"), options}, {QStringLiteral("defaultOption"), defaultOption},
            {QStringLiteral("disabled"), disabled}};
}

AttachmentAction AttachmentAction::fromJson(const QJsonObject &object)
{
    AttachmentAction action;
    action.id = valueOf(object, "id");
    action.name = valueOf(object, "name");
    action.type = valueOf(object, "type");
    if (action.type.isEmpty())
        action.type = QStringLiteral("button");
    action.style = valueOf(object, "style");
    action.cookie = valueOf(object, "cookie");
    action.dataSource = valueOf(object, "data_source");
    action.defaultOption = valueOf(object, "default_option");
    action.options = optionsOf(object.value(QStringLiteral("options")).toArray());
    action.disabled = object.value(QStringLiteral("disabled")).toBool();
    return action;
}

QString MessageAttachment::summary() const
{
    for (const QString &line : {fallback, title, authorName}) {
        if (!line.trimmed().isEmpty())
            return line;
    }
    return QString();
}

QVariantMap MessageAttachment::toVariant() const
{
    QVariantList fieldList;
    for (const AttachmentField &field : fields)
        fieldList.append(QVariantMap{{QStringLiteral("title"), field.title},
                                     {QStringLiteral("html"), field.html},
                                     {QStringLiteral("short"), field.isShort}});
    QVariantList actionList;
    for (const AttachmentAction &action : actions)
        actionList.append(action.toVariant());
    return {{QStringLiteral("color"), color},         {QStringLiteral("pretext"), pretext},
            {QStringLiteral("authorName"), authorName}, {QStringLiteral("title"), title},
            {QStringLiteral("titleLink"), titleLink}, {QStringLiteral("text"), text},
            {QStringLiteral("footer"), footer},       {QStringLiteral("imageUrl"), imageUrl},
            {QStringLiteral("fields"), fieldList},    {QStringLiteral("actions"), actionList}};
}

MessageAttachment MessageAttachment::fromJson(const QJsonObject &object)
{
    MessageAttachment attachment;
    attachment.fallback = valueOf(object, "fallback");
    attachment.color = colorOf(valueOf(object, "color"));
    attachment.pretext = Markdown::toStyledText(valueOf(object, "pretext"));
    attachment.authorName = valueOf(object, "author_name");
    attachment.title = valueOf(object, "title");
    const QString titleLink = valueOf(object, "title_link");
    attachment.titleLink = SafeLink::canOpen(titleLink) ? titleLink : QString();
    attachment.text = Markdown::toStyledText(valueOf(object, "text"));
    attachment.footer = valueOf(object, "footer");
    const QString imageUrl = valueOf(object, "image_url");
    attachment.imageUrl = SafeLink::isWebAddress(imageUrl) ? imageUrl : QString();
    for (const QJsonValue &value : object.value(QStringLiteral("fields")).toArray())
        attachment.fields.append(fieldOf(value.toObject()));
    for (const QJsonValue &value : object.value(QStringLiteral("actions")).toArray())
        attachment.actions.append(AttachmentAction::fromJson(value.toObject()));
    return attachment;
}

QVector<MessageAttachment> MessageAttachment::listFromPost(const QJsonObject &post)
{
    const QJsonObject props = post.value(QStringLiteral("props")).toObject();
    QVector<MessageAttachment> list;
    for (const QJsonValue &value : props.value(QStringLiteral("attachments")).toArray())
        list.append(fromJson(value.toObject()));
    return list;
}
