// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "SearchModel.h"
#include "network/ApiClient.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>

namespace {

QJsonObject searchBody(const QString &terms, int page)
{
    return {
        {QStringLiteral("terms"), terms},
        {QStringLiteral("is_or_search"), false},
        {QStringLiteral("time_zone_offset"), QDateTime::currentDateTime().offsetFromUtc()},
        {QStringLiteral("include_deleted_channels"), false},
        {QStringLiteral("page"), page},
        {QStringLiteral("per_page"), SearchModel::PageSize},
    };
}

// Older servers do not say whether there is more; a full page may have.
bool moreAfter(const QJsonObject &answer)
{
    const QJsonValue hasNext = answer.value(QStringLiteral("has_next"));
    if (hasNext.isBool())
        return hasNext.toBool();
    return answer.value(QStringLiteral("order")).toArray().size() >= SearchModel::PageSize;
}

} // namespace

SearchModel::SearchModel(ApiClient *api, UserDirectory *users, QObject *parent)
    : MessageListModel(api, users, parent)
{
}

QString SearchModel::terms() const
{
    return m_terms;
}

bool SearchModel::hasMore() const
{
    return m_hasMore;
}

void SearchModel::setUserId(const QString &userId)
{
    clear();
    MessageListModel::setUserId(userId);
}

void SearchModel::search(const QString &teamId, const QString &terms)
{
    clear();
    if (terms.trimmed().isEmpty())
        return;
    m_teamId = teamId;
    m_terms = terms.trimmed();
    emit termsChanged();
    fetchPage();
}

void SearchModel::loadMore()
{
    if (!m_hasMore || busy())
        return;
    ++m_page;
    fetchPage();
}

void SearchModel::clear()
{
    ++m_request;
    m_page = 0;
    forgetChannels();
    setPosts(QVector<Post>());
    setHasMore(false);
    setBusy(false);
    setErrorText(QString());
    if (m_terms.isEmpty())
        return;
    m_terms.clear();
    emit termsChanged();
}

void SearchModel::fetchPage()
{
    setBusy(true);
    setErrorText(QString());
    const int request = ++m_request;
    const QString path = QStringLiteral("/api/v4/teams/%1/posts/search").arg(m_teamId);
    m_api->post(path, searchBody(m_terms, m_page), [this, request](const ApiResponse &response) {
        if (request == m_request)
            onPage(response, request);
    });
}

void SearchModel::onPage(const ApiResponse &response, int request)
{
    if (!response.ok()) {
        m_page = qMax(0, m_page - 1); // loadMore() can try again
        setBusy(false);
        setErrorText(response.error.message);
        return;
    }
    const QJsonObject answer = response.json.object();
    const QVector<Post> found = Post::listFromJson(answer);
    const bool more = moreAfter(answer);
    find(found, request, [this, found, more]() {
        appendPosts(found);
        setHasMore(more);
        setBusy(false);
    });
}

void SearchModel::setHasMore(bool hasMore)
{
    if (m_hasMore == hasMore)
        return;
    m_hasMore = hasMore;
    emit hasMoreChanged();
}
