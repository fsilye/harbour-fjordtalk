// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Post.h"
#include "Markdown.h"
#include "PostPriority.h"

#include <QHash>
#include <QJsonArray>

#include <algorithm>

namespace {

QString stringValue(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

qint64 numberValue(const QJsonObject &object, const char *key)
{
    return static_cast<qint64>(object.value(QLatin1String(key)).toDouble());
}

// Post types and props as in Mattermost Mobile (app/products/agents/
// constants.ts, Copyright (c) 2015-present Mattermost, Inc., Apache-2.0). An
// answer is "edited" when it is finished, which tells nothing.
void readAgent(Post *post, const QJsonObject &object)
{
    const QString type = stringValue(object, "type");
    const QJsonObject props = object.value(QStringLiteral("props")).toObject();
    post->agent = type == QLatin1String("custom_llmbot")
                  || type == QLatin1String("custom_llm_postback");
    post->regenerable = post->agent && !props.contains(QStringLiteral("no_regen"));
    post->conversationId = stringValue(props, "conversation_id");
    post->requesterId = stringValue(props, "llm_requester_user_id");
    post->edited = post->edited && !post->agent;
}

// A call's post, as Mattermost Mobile reads its props.
void readCall(Post *post, const QJsonObject &object)
{
    if (stringValue(object, "type") != QLatin1String("custom_calls"))
        return;
    const QJsonObject props = object.value(QStringLiteral("props")).toObject();
    QStringList participants;
    for (const QJsonValue &id : props.value(QStringLiteral("participants")).toArray())
        participants.append(id.toString());
    post->call = QVariantMap{
        {QStringLiteral("title"), props.value(QStringLiteral("title")).toString()},
        {QStringLiteral("startAt"), props.value(QStringLiteral("start_at")).toDouble()},
        {QStringLiteral("endAt"), props.value(QStringLiteral("end_at")).toDouble()},
        {QStringLiteral("status"), props.value(QStringLiteral("call_status")).toString()},
        {QStringLiteral("participants"), participants},
    };
    // The text is for clients without Calls; the card says it all.
    post->message.clear();
    post->html.clear();
}

// The custom post type is a prop, since an ephemeral post has its own type
// (mattermost-plugin-agents, conversations/agent_mention_reminder.go,
// Apache-2.0).
void readReminder(Post *post, const QJsonObject &object)
{
    const QJsonObject props = object.value(QStringLiteral("props")).toObject();
    const QLatin1String type("custom_agent_mention_reminder");
    if (stringValue(props, "type") != type && stringValue(object, "type") != type)
        return;
    post->reminder = {stringValue(props, "bot_username"), stringValue(props, "bot_display_name"),
                      stringValue(props, "target_post_id")};
    post->system = !post->reminder.isValid();
}

PostFile fileFromJson(const QJsonObject &object)
{
    PostFile file;
    file.id = stringValue(object, "id");
    file.name = stringValue(object, "name");
    file.mimeType = stringValue(object, "mime_type");
    file.size = numberValue(object, "size");
    file.width = static_cast<int>(numberValue(object, "width"));
    file.height = static_cast<int>(numberValue(object, "height"));
    return file;
}

QVector<PostReaction> reactionsFromJson(const QJsonObject &post)
{
    QVector<PostReaction> reactions;
    const QJsonArray list = post.value(QStringLiteral("metadata")).toObject()
                                .value(QStringLiteral("reactions")).toArray();
    for (const QJsonValue &value : list) {
        const QJsonObject reaction = value.toObject();
        reactions.append({stringValue(reaction, "emoji_name"), stringValue(reaction, "user_id"),
                          numberValue(reaction, "create_at")});
    }
    std::sort(reactions.begin(), reactions.end(),
              [](const PostReaction &a, const PostReaction &b) { return a.createAt < b.createAt; });
    return reactions;
}

} // namespace

QVector<PostFile> PostFile::listFromJson(const QJsonObject &object)
{
    QVector<PostFile> files;
    const QJsonArray infos = object.value(QStringLiteral("metadata")).toObject()
                                 .value(QStringLiteral("files")).toArray();
    for (const QJsonValue &info : infos)
        files.append(fileFromJson(info.toObject()));
    if (!files.isEmpty())
        return files;
    for (const QJsonValue &id : object.value(QStringLiteral("file_ids")).toArray())
        files.append(PostFile{id.toString(), QString(), QString(), 0});
    return files;
}

QString PostFile::kind() const
{
    static const QHash<QString, QString> byExtension{
        {QStringLiteral("pdf"), QStringLiteral("pdf")},
        {QStringLiteral("md"), QStringLiteral("text")},
        {QStringLiteral("markdown"), QStringLiteral("text")},
        {QStringLiteral("txt"), QStringLiteral("text")},
        {QStringLiteral("log"), QStringLiteral("text")},
        {QStringLiteral("csv"), QStringLiteral("spreadsheet")},
        {QStringLiteral("xls"), QStringLiteral("spreadsheet")},
        {QStringLiteral("xlsx"), QStringLiteral("spreadsheet")},
        {QStringLiteral("ods"), QStringLiteral("spreadsheet")},
        {QStringLiteral("doc"), QStringLiteral("document")},
        {QStringLiteral("docx"), QStringLiteral("document")},
        {QStringLiteral("odt"), QStringLiteral("document")},
        {QStringLiteral("rtf"), QStringLiteral("document")},
        {QStringLiteral("ppt"), QStringLiteral("presentation")},
        {QStringLiteral("pptx"), QStringLiteral("presentation")},
        {QStringLiteral("odp"), QStringLiteral("presentation")},
        {QStringLiteral("zip"), QStringLiteral("archive")},
        {QStringLiteral("gz"), QStringLiteral("archive")},
        {QStringLiteral("tar"), QStringLiteral("archive")},
        {QStringLiteral("7z"), QStringLiteral("archive")},
        {QStringLiteral("rpm"), QStringLiteral("rpm")},
        {QStringLiteral("apk"), QStringLiteral("apk")},
    };
    const QString extension = name.section(QLatin1Char('.'), -1).toLower();
    if (name.contains(QLatin1Char('.')) && byExtension.contains(extension))
        return byExtension.value(extension);
    if (isImage())
        return QStringLiteral("image");
    if (isVideo())
        return QStringLiteral("video");
    if (mimeType.startsWith(QLatin1String("audio/")))
        return QStringLiteral("audio");
    if (mimeType.startsWith(QLatin1String("text/")))
        return QStringLiteral("text");
    return QStringLiteral("other");
}

QString PostFile::viewer() const
{
    const QString extension = name.section(QLatin1Char('.'), -1).toLower();
    if (extension == QLatin1String("pdf") || mimeType == QLatin1String("application/pdf"))
        return QStringLiteral("pdf");
    if (extension == QLatin1String("md") || extension == QLatin1String("markdown")
        || mimeType.startsWith(QLatin1String("text/markdown")))
        return QStringLiteral("markdown");
    return QString();
}

QString Post::snippet() const
{
    const int MaxLength = 80;
    QString line = message.simplified();
    if (line.isEmpty() && !messageAttachments.isEmpty())
        line = messageAttachments.first().summary().simplified();
    return line.size() > MaxLength ? line.left(MaxLength - 1) + QChar(0x2026) : line;
}

Post Post::fromJson(const QJsonObject &object)
{
    Post post;
    post.id = stringValue(object, "id");
    post.channelId = stringValue(object, "channel_id");
    post.userId = stringValue(object, "user_id");
    post.rootId = stringValue(object, "root_id");
    post.message = stringValue(object, "message");
    post.html = Markdown::toStyledText(post.message);
    // What the user wrote, when the server shows something else (proxied
    // picture addresses).
    const QString source = stringValue(object, "message_source");
    if (!source.isEmpty())
        post.message = source;
    post.createdAt = QDateTime::fromMSecsSinceEpoch(numberValue(object, "create_at"));
    post.system = stringValue(object, "type").startsWith(QLatin1String("system_"));
    post.ephemeral = stringValue(object, "type").startsWith(QLatin1String("system_ephemeral"));
    post.deleted = numberValue(object, "delete_at") != 0;
    post.updatedAt = numberValue(object, "update_at");
    post.edited = numberValue(object, "edit_at") != 0;
    post.replyCount = object.value(QStringLiteral("reply_count")).toInt();
    post.priority = PostPriority::read(object.value(QStringLiteral("metadata")).toObject());
    post.files = PostFile::listFromJson(object);
    post.reactions = reactionsFromJson(object);
    post.messageAttachments = MessageAttachment::listFromPost(object);
    readAgent(&post, object);
    readReminder(&post, object);
    readCall(&post, object);
    return post;
}

QVector<Post> Post::allFromJson(const QJsonObject &object)
{
    const QJsonArray order = object.value(QStringLiteral("order")).toArray();
    const QJsonObject byId = object.value(QStringLiteral("posts")).toObject();
    QVector<Post> posts;
    posts.reserve(order.size());
    for (const QJsonValue &id : order) {
        const Post post = fromJson(byId.value(id.toString()).toObject());
        if (!post.id.isEmpty())
            posts.append(post);
    }
    return posts;
}

QVector<Post> Post::listFromJson(const QJsonObject &object)
{
    QVector<Post> posts = allFromJson(object);
    posts.erase(std::remove_if(posts.begin(), posts.end(),
                               [](const Post &post) { return post.deleted; }),
                posts.end());
    return posts;
}

QVector<Post> Post::threadFromJson(const QJsonObject &object)
{
    QVector<Post> posts;
    for (const QJsonValue &value : object.value(QStringLiteral("posts")).toObject()) {
        const Post post = fromJson(value.toObject());
        if (!post.id.isEmpty() && !post.deleted)
            posts.append(post);
    }
    std::sort(posts.begin(), posts.end(), newerThan);
    return posts;
}

bool newerThan(const Post &a, const Post &b)
{
    return a.createdAt > b.createdAt;
}

QStringList authorIds(const QVector<Post> &posts)
{
    QStringList ids;
    for (const Post &post : posts)
        ids.append(post.userId);
    ids.removeDuplicates();
    return ids;
}
