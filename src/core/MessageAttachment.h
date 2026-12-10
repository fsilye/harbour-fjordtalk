// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Message attachments (a post's props.attachments), as Mattermost's
// interactive messages describe them: what integrations such as polls
// (the Matterpoll plugin) post. The server strips each action's integration
// and gives it a cookie that is sent back when the action is used.

#ifndef FJORDTALK_MESSAGEATTACHMENT_H
#define FJORDTALK_MESSAGEATTACHMENT_H

#include <QJsonObject>
#include <QString>
#include <QVariantMap>
#include <QVector>

// A button, or a menu of options ("select").
struct AttachmentAction
{
    QString id;
    QString name;
    QString type; // "button" or "select"
    QString style; // "default", "primary", "success", "good", "warning", "danger"
    QString cookie;
    QString dataSource; // "users" or "channels": options the server knows
    QString defaultOption;
    QVariantList options; // [{text, value}]
    bool disabled = false;

    QVariantMap toVariant() const;
    static AttachmentAction fromJson(const QJsonObject &object);
};

struct AttachmentField
{
    QString title;
    QString html; // the value as Qt StyledText
    bool isShort = false;
};

struct MessageAttachment
{
    QString fallback;
    QString color; // "#rrggbb", or empty
    QString pretext; // StyledText
    QString authorName;
    QString title;
    QString titleLink;
    QString text; // StyledText
    QString footer;
    QString imageUrl;
    QVector<AttachmentField> fields;
    QVector<AttachmentAction> actions;

    // One line for lists and notifications: the fallback, else the title,
    // else the author's name.
    QString summary() const;
    // {color, pretext, authorName, title, titleLink, text, footer, imageUrl,
    //  fields: [{title, html, short}], actions: see AttachmentAction}
    QVariantMap toVariant() const;

    static MessageAttachment fromJson(const QJsonObject &object);
    // From a post's JSON (props.attachments).
    static QVector<MessageAttachment> listFromPost(const QJsonObject &post);
};

#endif // FJORDTALK_MESSAGEATTACHMENT_H
