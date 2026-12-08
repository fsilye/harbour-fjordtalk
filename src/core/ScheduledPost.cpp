// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "ScheduledPost.h"

#include <QDateTime>
#include <QHash>
#include <QJsonArray>
#include <QLocale>
#include <QStringList>

#include <algorithm>

namespace {

const int PreviewLength = 100;
const QString Separator = QStringLiteral(" · ");

} // namespace

ScheduledPost ScheduledPost::fromJson(const QJsonObject &object)
{
    const auto text = [&object](const char *key) {
        return object.value(QLatin1String(key)).toString();
    };
    ScheduledPost post;
    post.id = text("id");
    post.channelId = text("channel_id");
    post.message = text("message");
    post.files = PostFile::listFromJson(object);
    post.scheduledAt =
        static_cast<qint64>(object.value(QStringLiteral("scheduled_at")).toDouble());
    post.errorCode = text("error_code");
    post.weekly = text("repeat_type") == QLatin1String("weekly");
    return post;
}

QVector<ScheduledPost> ScheduledPost::listFromJson(const QJsonObject &object)
{
    QVector<ScheduledPost> posts;
    for (const QJsonValue &list : object) {
        for (const QJsonValue &value : list.toArray())
            posts.append(fromJson(value.toObject()));
    }
    std::sort(posts.begin(), posts.end(), [](const ScheduledPost &a, const ScheduledPost &b) {
        return a.scheduledAt != b.scheduledAt ? a.scheduledAt < b.scheduledAt : a.id < b.id;
    });
    return posts;
}

bool ScheduledPost::operator==(const ScheduledPost &other) const
{
    return id == other.id && message == other.message && scheduledAt == other.scheduledAt
           && errorCode == other.errorCode && weekly == other.weekly
           && files.size() == other.files.size();
}

QString ScheduledPost::summary() const
{
    return (errorCode.isEmpty() ? whenText() : errorText()) + Separator + contentText();
}

QString ScheduledPost::whenText() const
{
    const QDateTime at = QDateTime::fromMSecsSinceEpoch(scheduledAt);
    const QString time = QLocale().toString(at.time(), QLocale::ShortFormat);
    const qint64 days = QDate::currentDate().daysTo(at.date());
    if (weekly)
        return tr("Weekly, next %1 %2")
            .arg(QLocale().toString(at.date(), QLocale::ShortFormat), time);
    if (days == 0)
        return tr("Today %1").arg(time);
    if (days == 1)
        return tr("Tomorrow %1").arg(time);
    return QLocale().toString(at.date(), QLocale::ShortFormat) + QLatin1Char(' ') + time;
}

QString ScheduledPost::errorText() const
{
    static const QHash<QString, const char *> texts{
        {QStringLiteral("channel_archived"), QT_TR_NOOP("Not sent: the channel is archived")},
        {QStringLiteral("channel_not_found"), QT_TR_NOOP("Not sent: the channel is gone")},
        {QStringLiteral("no_channel_permission"),
         QT_TR_NOOP("Not sent: you may not write in the channel")},
        {QStringLiteral("no_channel_member"), QT_TR_NOOP("Not sent: you are not in the channel")},
        {QStringLiteral("thread_deleted"), QT_TR_NOOP("Not sent: the thread is deleted")},
        {QStringLiteral("post_send_success_delete_failed"),
         QT_TR_NOOP("Already sent, can be deleted")},
    };
    const char *text = texts.value(errorCode);
    return text ? tr(text) : tr("Not sent");
}

QString ScheduledPost::contentText() const
{
    const QString text = message.simplified().left(PreviewLength);
    if (!text.isEmpty())
        return text;
    QStringList names;
    for (const PostFile &file : files)
        names.append(file.name.isEmpty() ? tr("attachment") : file.name);
    return names.join(QStringLiteral(", "));
}
