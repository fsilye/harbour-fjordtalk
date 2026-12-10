// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// How the search is asked for follows Mattermost Mobile
// (app/actions/remote/search.ts, Copyright (c) 2015-present Mattermost,
// Inc., Apache-2.0).

#ifndef FJORDTALK_SEARCHMODEL_H
#define FJORDTALK_SEARCHMODEL_H

#include "MessageListModel.h"

struct ApiResponse;

// The messages found by a search in a team, newest first, with the chat
// each is in, for SearchPage. The server reads the terms: words (all must
// be there), "exact words", -left out, from:username, in:channel-name,
// on:, before: and after: a date (YYYY-MM-DD, in the phone's time zone).
// PageSize at a time from POST /teams/{id}/posts/search; loadMore() gets
// the next page while hasMore.
// QML: "messageSearch".
class SearchModel : public MessageListModel
{
    Q_OBJECT
    Q_PROPERTY(QString terms READ terms NOTIFY termsChanged)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY hasMoreChanged)

public:
    static constexpr int PageSize = 30;

    SearchModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    // What was last searched for; empty before a search.
    QString terms() const;
    bool hasMore() const;

    void setUserId(const QString &userId) override;

    // Blank terms only clear the list.
    Q_INVOKABLE void search(const QString &teamId, const QString &terms);
    Q_INVOKABLE void loadMore();

public slots:
    void clear();

signals:
    void termsChanged();
    void hasMoreChanged();

private:
    void fetchPage();
    void onPage(const ApiResponse &response, int request);
    void setHasMore(bool hasMore);

    QString m_teamId;
    QString m_terms;
    int m_page = 0;
    bool m_hasMore = false;
};

#endif // FJORDTALK_SEARCHMODEL_H
