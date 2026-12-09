// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Rewriter.h"
#include "models/AgentsModel.h"
#include "network/ApiClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

const QString RewritePath = QStringLiteral("/api/v4/posts/rewrite");

// Some models answer with the text as a JSON string, quotes and all.
QString unquoted(const QString &text)
{
    if (text.size() < 2 || !text.startsWith(QLatin1Char('"')) || !text.endsWith(QLatin1Char('"')))
        return text;
    const QJsonDocument inArray =
        QJsonDocument::fromJson(QByteArray("[") + text.toUtf8() + QByteArray("]"));
    const QJsonValue value = inArray.array().at(0);
    return value.isString() ? value.toString() : text;
}

} // namespace

Rewriter::Rewriter(ApiClient *api, AgentsModel *agents, QObject *parent)
    : QObject(parent)
    , m_api(api)
    , m_agents(agents)
{
}

bool Rewriter::busy() const
{
    return m_busy;
}

void Rewriter::rewrite(const QString &message, const QString &action, const QString &instruction)
{
    const bool writing = message.trimmed().isEmpty(); // a new message
    if (m_busy || (writing && instruction.trimmed().isEmpty()))
        return;
    QJsonObject body{{QStringLiteral("message"), writing ? QString() : message},
                     {QStringLiteral("action"), action}};
    if (!instruction.trimmed().isEmpty())
        body.insert(QStringLiteral("custom_prompt"), instruction.trimmed());
    if (!m_agents->chosenId().isEmpty())
        body.insert(QStringLiteral("agent_id"), m_agents->chosenId());
    setBusy(true);
    const int generation = m_generation;
    m_api->post(RewritePath, body, [this, generation](const ApiResponse &response) {
        if (generation == m_generation)
            onAnswer(response);
    });
}

void Rewriter::onAnswer(const ApiResponse &response)
{
    setBusy(false);
    const QString text = unquoted(
        response.json.object().value(QStringLiteral("rewritten_text")).toString());
    if (response.ok() && !text.trimmed().isEmpty())
        emit rewritten(text);
    else
        emit failed(tr("Could not rewrite the message: %1")
                        .arg(response.ok() ? tr("The agent gave no text.")
                                           : response.error.message));
}

void Rewriter::cancel()
{
    ++m_generation;
    setBusy(false);
}

void Rewriter::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
