// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Integrations.h"
#include "core/Markdown.h"
#include "core/SafeLink.h"
#include "network/ApiClient.h"

#include <QJsonArray>

namespace {

const QString SubmitPath = QStringLiteral("/api/v4/actions/dialogs/submit");

QString textOf(const QJsonObject &object, const char *key)
{
    const QJsonValue value = object.value(QLatin1String(key));
    return value.isDouble() ? QString::number(value.toDouble()) : value.toString();
}

QVariantList optionsOf(const QJsonArray &options)
{
    QVariantList list;
    for (const QJsonValue &value : options) {
        const QJsonObject option = value.toObject();
        list.append(QVariantMap{{QStringLiteral("text"), textOf(option, "text")},
                                {QStringLiteral("value"), textOf(option, "value")}});
    }
    return list;
}

QVariantMap elementOf(const QJsonObject &e)
{
    return {{QStringLiteral("name"), textOf(e, "name")},
            {QStringLiteral("displayName"), textOf(e, "display_name")},
            {QStringLiteral("type"), textOf(e, "type")},
            {QStringLiteral("subtype"), textOf(e, "subtype")},
            {QStringLiteral("placeholder"), textOf(e, "placeholder")},
            {QStringLiteral("helpText"), textOf(e, "help_text")},
            {QStringLiteral("optional"), e.value(QStringLiteral("optional")).toBool()},
            {QStringLiteral("minLength"), e.value(QStringLiteral("min_length")).toInt()},
            {QStringLiteral("maxLength"), e.value(QStringLiteral("max_length")).toInt()},
            {QStringLiteral("options"), optionsOf(e.value(QStringLiteral("options")).toArray())},
            {QStringLiteral("dataSource"), textOf(e, "data_source")}};
}

// A switch's default may be true, "true" or missing.
QVariant defaultOf(const QJsonObject &e)
{
    const QJsonValue value = e.value(QStringLiteral("default"));
    if (textOf(e, "type") == QLatin1String("bool"))
        return value.toBool() || value.toString() == QLatin1String("true");
    return textOf(e, "default");
}

QJsonArray elementsOf(const QJsonObject &request)
{
    return request.value(QStringLiteral("dialog")).toObject()
        .value(QStringLiteral("elements")).toArray();
}

} // namespace

Integrations::Integrations(ApiClient *api, QObject *parent)
    : QObject(parent)
    , m_api(api)
{
}

QVariantMap Integrations::dialog() const
{
    return m_dialog;
}

QVariantMap Integrations::values() const
{
    return m_values;
}

QVariantMap Integrations::errors() const
{
    return m_errors;
}

QString Integrations::errorText() const
{
    return m_errorText;
}

bool Integrations::busy() const
{
    return m_busy;
}

void Integrations::setUserId(const QString &userId)
{
    clear();
    m_userId = userId;
}

void Integrations::setChat(const QString &channelId, const QString &teamId)
{
    m_channelId = channelId;
    m_teamId = teamId;
}

void Integrations::clear()
{
    ++m_generation;
    m_request = QJsonObject();
    m_dialog.clear();
    m_values.clear();
    m_errors.clear();
    m_errorText.clear();
    setBusy(false);
}

void Integrations::runAction(const QString &postId, const QString &actionId,
                             const QString &cookie, const QString &option)
{
    const QString path = QStringLiteral("/api/v4/posts/%1/actions/%2").arg(postId, actionId);
    const QJsonObject body{{QStringLiteral("selected_option"), option},
                           {QStringLiteral("cookie"), cookie}};
    m_api->post(path, body, [this](const ApiResponse &response) {
        if (!response.ok())
            emit failed(tr("Could not do that: %1").arg(response.error.message));
    });
}

void Integrations::openDialog(const QJsonObject &request)
{
    clear();
    m_request = request;
    const QJsonObject dialog = request.value(QStringLiteral("dialog")).toObject();
    QVariantList elements;
    for (const QJsonValue &value : elementsOf(request)) {
        elements.append(elementOf(value.toObject()));
        m_values.insert(textOf(value.toObject(), "name"), defaultOf(value.toObject()));
    }
    m_dialog = {{QStringLiteral("title"), textOf(dialog, "title")},
                {QStringLiteral("introduction"),
                 Markdown::toStyledText(textOf(dialog, "introduction_text"))},
                {QStringLiteral("submitLabel"), textOf(dialog, "submit_label")},
                {QStringLiteral("iconUrl"), SafeLink::isWebAddress(textOf(dialog, "icon_url"))
                                                ? textOf(dialog, "icon_url") : QString()},
                {QStringLiteral("elements"), elements}};
    emit dialogOpened();
}

void Integrations::submitDialog(const QVariantMap &values)
{
    if (!m_request.isEmpty())
        send(values, false);
}

// Only when the integration wants to know.
void Integrations::cancelDialog()
{
    const QJsonObject dialog = m_request.value(QStringLiteral("dialog")).toObject();
    if (dialog.value(QStringLiteral("notify_on_cancel")).toBool())
        send(QVariantMap(), true);
    clear();
}

void Integrations::send(const QVariantMap &values, bool cancelled)
{
    const QJsonObject dialog = m_request.value(QStringLiteral("dialog")).toObject();
    const QJsonObject body{{QStringLiteral("url"), m_request.value(QStringLiteral("url"))},
                           {QStringLiteral("callback_id"), dialog.value(QStringLiteral("callback_id"))},
                           {QStringLiteral("state"), dialog.value(QStringLiteral("state"))},
                           {QStringLiteral("user_id"), m_userId},
                           {QStringLiteral("channel_id"), m_channelId},
                           {QStringLiteral("team_id"), m_teamId},
                           {QStringLiteral("submission"), submission(values)},
                           {QStringLiteral("cancelled"), cancelled}};
    if (cancelled) {
        m_api->post(SubmitPath, body, [](const ApiResponse &) {});
        return;
    }
    setBusy(true);
    const int generation = m_generation;
    m_api->post(SubmitPath, body, [this, generation, values](const ApiResponse &response) {
        if (generation == m_generation)
            onSubmitted(response, values);
    });
}

// Numbers are sent as numbers, switches as true or false.
QJsonObject Integrations::submission(const QVariantMap &values) const
{
    QJsonObject result;
    for (const QJsonValue &value : elementsOf(m_request)) {
        const QJsonObject e = value.toObject();
        const QString name = textOf(e, "name");
        const QVariant given = values.value(name);
        bool number = false;
        const double n = given.toString().toDouble(&number);
        if (textOf(e, "type") == QLatin1String("bool"))
            result.insert(name, given.toBool());
        else if (textOf(e, "subtype") == QLatin1String("number") && number)
            result.insert(name, n);
        else
            result.insert(name, given.toString());
    }
    return result;
}

void Integrations::onSubmitted(const ApiResponse &response, const QVariantMap &values)
{
    setBusy(false);
    if (!response.ok()) {
        showAgain(values, QVariantMap(), response.error.message);
        return;
    }
    const QJsonObject answer = response.json.object();
    const QVariantMap errors = answer.value(QStringLiteral("errors")).toObject().toVariantMap();
    const QString error = answer.value(QStringLiteral("error")).toString();
    if (errors.isEmpty() && error.isEmpty()) {
        clear();
        emit dialogClosed();
        return;
    }
    showAgain(values, errors, error);
}

void Integrations::showAgain(const QVariantMap &values, const QVariantMap &errors,
                             const QString &text)
{
    m_values = values;
    m_errors = errors;
    m_errorText = text;
    emit dialogOpened();
}

void Integrations::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
