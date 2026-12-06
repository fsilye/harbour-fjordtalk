// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDCLIENT_H
#define FJORDTALK_NEXTCLOUDCLIENT_H

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QPair>
#include <QString>
#include <QUrl>

#include <functional>

class QNetworkAccessManager;
class QNetworkReply;
class QNetworkRequest;

struct NextcloudReply
{
    int status = 0; // 0: no answer
    QByteArray body;
    QString errorText;

    bool ok() const { return status >= 200 && status < 300; }
};

// The only place that talks HTTP to Nextcloud: the OAuth2 token endpoint
// (a form), CalDAV (PROPFIND) and the OCS API (JSON). It keeps nothing:
// the server and the access token come with each call, cookies are off so
// that only the token counts, and redirects are not followed.
class NextcloudClient : public QObject
{
    Q_OBJECT

public:
    using Handler = std::function<void(const NextcloudReply &)>;
    using Form = QList<QPair<QString, QString>>;

    explicit NextcloudClient(QObject *parent = nullptr);

    // Paths start at the server root, e.g. "/remote.php/dav/".
    void postForm(const QUrl &server, const QString &path, const Form &form, Handler handler);
    void propfind(const QUrl &server, const QString &path, const QString &token,
                  const QByteArray &xml, Handler handler);
    void getOcs(const QUrl &server, const QString &path, const QString &token, Handler handler);

private:
    QNetworkRequest buildRequest(const QUrl &server, const QString &path,
                                 const QString &token) const;
    void track(QNetworkReply *reply, Handler handler);

    QNetworkAccessManager *m_network;
};

#endif // FJORDTALK_NEXTCLOUDCLIENT_H
