// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AgentAnswers.h"
#include "core/Agent.h"
#include "core/Markdown.h"
#include "core/Post.h"
#include "network/ApiClient.h"

#include <QDateTime>
#include <QStringList>
#include <QUrl>

namespace {

enum ToolStatus { Pending = 0, Rejected = 2, Failed = 3, Succeeded = 4 };

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

QString postPath(const QString &postId, const QString &action)
{
    return QStringLiteral("%1/post/%2/%3").arg(Agents::PluginPath, postId, action);
}

qint64 inSeconds(int seconds)
{
    return QDateTime::currentMSecsSinceEpoch() + seconds * 1000;
}

bool needsUser(const QJsonObject &tool)
{
    return tool.value(QStringLiteral("status")).toInt() == Pending
           && !tool.value(QStringLiteral("would_auto_execute")).toBool();
}

// The agent reads one of the user's skills (mattermost-plugin-agents,
// skills/skills.go, Apache-2.0).
bool readsSkill(const QJsonObject &tool)
{
    return tool.value(QStringLiteral("name")).toString() == QLatin1String("load_skill");
}

bool isDone(const QJsonObject &tool)
{
    const int status = tool.value(QStringLiteral("status")).toInt();
    return status == Rejected || status == Failed || status == Succeeded;
}

// The last part of the answer in this message decides.
bool waitsForUser(const QJsonObject &conversation, const QString &postId)
{
    QJsonObject last;
    for (const QJsonValue &value : conversation.value(QStringLiteral("turns")).toArray()) {
        const QJsonObject turn = value.toObject();
        const QString sequence = QStringLiteral("sequence");
        if (text(turn, "post_id") == postId && text(turn, "role") == QLatin1String("assistant")
            && (last.isEmpty() || turn.value(sequence).toInt() > last.value(sequence).toInt()))
            last = turn;
    }
    const QString state = text(last, "approval_state");
    return state == QLatin1String("call") || state == QLatin1String("result");
}

QString withNote(const QString &html, const QString &note)
{
    const QString line = QStringLiteral("<i>%1</i>").arg(note.toHtmlEscaped());
    return html.isEmpty() ? line : html + QStringLiteral("<br><br>") + line;
}

} // namespace

AgentAnswers::AgentAnswers(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
    m_refresh.setSingleShot(true);
    m_refresh.setInterval(RefreshMs);
    m_expire.setInterval(1000);
    connect(&m_refresh, &QTimer::timeout, this, &AgentAnswers::update);
    connect(&m_expire, &QTimer::timeout, this, &AgentAnswers::expire);
}

int AgentAnswers::revision() const
{
    return m_revision;
}

QString AgentAnswers::show(const QString &postId, const QString &html) const
{
    const auto it = m_answers.constFind(postId);
    if (it == m_answers.constEnd())
        return html.isEmpty() ? withNote(html, tr("This answer has no text.")) : html;
    switch (it->phase) {
    case Writing: return it->html;
    case UsingTool: return withNote(it->html, tr("Using a tool..."));
    case ReadingSkill: return withNote(it->html, tr("Reading a skill..."));
    case Waiting:
        return withNote(it->html.isEmpty() ? html : it->html,
                        tr("The agent waits for your approval or your answer. Give it in "
                           "Mattermost's web or desktop app."));
    default: return withNote(it->html, it->stopped ? tr("Stopping...") : tr("Thinking..."));
    }
}

bool AgentAnswers::isBusy(const QString &postId) const
{
    const auto it = m_answers.constFind(postId);
    return it != m_answers.constEnd() && it->phase != Waiting && !it->stopped;
}

bool AgentAnswers::isWaiting(const QString &postId) const
{
    const auto it = m_answers.constFind(postId);
    return it != m_answers.constEnd() && it->phase == Waiting;
}

void AgentAnswers::clear()
{
    ++m_generation;
    m_answers.clear();
    m_loopIns.clear();
    update();
}

void AgentAnswers::begin(const QString &postId)
{
    Answer answer;
    answer.until = inSeconds(SilenceSeconds);
    m_answers.insert(postId, answer);
    m_expire.start();
    m_refresh.start();
}

// The message has the whole text by then.
void AgentAnswers::finish(const QString &postId)
{
    if (!isWaiting(postId))
        forget(postId);
}

void AgentAnswers::forget(const QString &postId)
{
    if (m_answers.remove(postId) > 0)
        update();
}

void AgentAnswers::update()
{
    m_refresh.stop();
    ++m_revision;
    emit changed();
}

void AgentAnswers::takeEvent(const QJsonObject &data)
{
    const QString postId = text(data, "post_id");
    const QString control = text(data, "control");
    if (postId.isEmpty())
        return;
    if (control == QLatin1String("end") || control == QLatin1String("cancel")) {
        finish(postId);
        return;
    }
    const bool anew = control == QLatin1String("start") || control == QLatin1String("continue");
    if (anew || !m_answers.contains(postId))
        begin(postId);
    Answer &answer = m_answers[postId];
    answer.heard = true;
    answer.until = inSeconds(SilenceSeconds);
    if (!anew && !answer.stopped)
        takeContent(postId, data);
}

void AgentAnswers::takeContent(const QString &postId, const QJsonObject &data)
{
    Answer &answer = m_answers[postId];
    const QString control = text(data, "control");
    const QString next = text(data, "next"); // all of it, not only what is new
    if (control == QLatin1String("tool_call")) {
        takeTools(&answer, text(data, "tool_call"));
    } else if (control == QLatin1String("server_tool")) {
        answer.phase = UsingTool;
    } else if (control.startsWith(QLatin1String("reasoning_summary"))) {
        answer.phase = Thinking;
    } else if (!next.isEmpty()) {
        answer.phase = Writing;
        answer.text = next;
        answer.html = Markdown::toStyledText(next);
    }
    if (!m_refresh.isActive())
        m_refresh.start();
}

// After its tools an agent starts on a new text.
void AgentAnswers::takeTools(Answer *answer, const QString &json)
{
    const QJsonArray tools = QJsonDocument::fromJson(json.toUtf8()).array();
    bool done = !tools.isEmpty();
    bool waiting = false;
    bool skill = false;
    for (const QJsonValue &tool : tools) {
        done = done && isDone(tool.toObject());
        waiting = waiting || needsUser(tool.toObject());
        skill = skill || readsSkill(tool.toObject());
    }
    answer->phase = waiting ? Waiting : done ? Thinking : skill ? ReadingSkill : UsingTool;
    if (done) {
        answer->text.clear();
        answer->html.clear();
    }
}

// The agent's empty message comes before the first event about it.
void AgentAnswers::takePost(const QString &event, const QJsonObject &object)
{
    const Post post = Post::fromJson(object);
    if (event == QLatin1String("post_deleted"))
        forget(post.id);
    else if (event == QLatin1String("posted") && post.agent && post.message.isEmpty()
             && !m_answers.contains(post.id))
        begin(post.id);
}

void AgentAnswers::reconnected()
{
    const qint64 soon = inSeconds(SilenceAfterReconnectSeconds);
    for (Answer &answer : m_answers)
        answer.until = qMin(answer.until, soon);
}

// A wait for the user has no end, but may have had one while not connected.
void AgentAnswers::expire()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const int before = m_answers.size();
    bool running = false;
    for (auto it = m_answers.begin(); it != m_answers.end();) {
        const bool over = it->phase != Waiting && it->until <= now;
        running = running || (it->phase != Waiting && !over);
        it = over ? m_answers.erase(it) : it + 1;
    }
    if (!running)
        m_expire.stop();
    if (m_answers.size() != before)
        update();
}

void AgentAnswers::stop(const QString &postId)
{
    if (!isBusy(postId))
        return;
    Answer &answer = m_answers[postId];
    answer.stopped = true;
    answer.phase = answer.text.isEmpty() ? Thinking : Writing;
    update();
    const int generation = m_generation;
    m_api->postEmpty(postPath(postId, QStringLiteral("stop")),
                     [this, postId, generation](const ApiResponse &response) {
                         if (generation != m_generation || response.ok())
                             return;
                         if (m_answers.contains(postId))
                             m_answers[postId].stopped = false;
                         update();
                         emit failed(tr("Could not stop the answer: %1")
                                         .arg(response.error.message));
                     });
}

void AgentAnswers::regenerate(const QString &postId)
{
    if (postId.isEmpty() || isBusy(postId))
        return;
    begin(postId);
    update();
    const int generation = m_generation;
    m_api->postEmpty(postPath(postId, QStringLiteral("regenerate")),
                     [this, postId, generation](const ApiResponse &response) {
                         if (generation == m_generation && !response.ok())
                             onRegenerated(postId, response);
                     });
}

// The server may reply only when the whole answer is written: once that has
// begun, the live events tell how it goes.
void AgentAnswers::onRegenerated(const QString &postId, const ApiResponse &response)
{
    if (!m_answers.contains(postId) || m_answers.value(postId).heard)
        return;
    forget(postId);
    emit failed(tr("Could not write a new answer: %1").arg(response.error.message));
}

// As Mattermost Mobile (app/products/agents/actions/remote/loop_in_agent.ts,
// Copyright (c) 2015-present Mattermost, Inc., Apache-2.0).
void AgentAnswers::loopIn(const QString &replyId, const QString &agentUsername)
{
    const QString state = loopInState(replyId);
    if (replyId.isEmpty() || state == QLatin1String("busy") || state == QLatin1String("done"))
        return;
    m_loopIns.insert(replyId, QStringLiteral("busy"));
    update();
    const QString path = postPath(replyId, QStringLiteral("loop_in_agent"))
                         + QStringLiteral("?botUsername=")
                         + QString::fromLatin1(QUrl::toPercentEncoding(agentUsername));
    const int generation = m_generation;
    m_api->postEmpty(path, [this, replyId, generation](const ApiResponse &response) {
        if (generation == m_generation)
            onLoopedIn(replyId, response);
    });
}

void AgentAnswers::onLoopedIn(const QString &replyId, const ApiResponse &response)
{
    m_loopIns.insert(replyId, response.ok() ? QStringLiteral("done") : QStringLiteral("failed"));
    update();
    if (!response.ok())
        emit failed(tr("Could not bring in the agent: %1").arg(response.error.message));
}

QString AgentAnswers::loopInState(const QString &replyId) const
{
    return m_loopIns.value(replyId);
}

void AgentAnswers::check(const QString &postId, const QString &conversationId)
{
    if (isBusy(postId) || conversationId.isEmpty())
        return;
    const int generation = m_generation;
    m_api->get(Agents::PluginPath + QStringLiteral("/conversations/") + conversationId,
               [this, postId, generation](const ApiResponse &response) {
                   if (generation == m_generation && response.ok() && !isBusy(postId))
                       onConversation(postId, response.json.object());
               });
}

void AgentAnswers::onConversation(const QString &postId, const QJsonObject &conversation)
{
    if (!waitsForUser(conversation, postId)) {
        forget(postId);
        return;
    }
    m_answers[postId].phase = Waiting;
    update();
}
