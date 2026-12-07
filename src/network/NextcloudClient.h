// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDCLIENT_H
#define FJORDTALK_NEXTCLOUDCLIENT_H

#include <QByteArray>
#include <QJsonObject>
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
    // What went wrong, for the user.
    QString problem() const;
    // Likewise, with the message of an OCS reply when there is one.
    QString ocsProblem() const;
    // "data" of an OCS reply.
    QJsonObject ocsData() const;
};

// The only place that talks HTTP to Nextcloud: the login flow (forms),
// CalDAV and WebDAV (PROPFIND, REPORT) and the OCS API (JSON). It keeps
// nothing: the server and the Authorization header come with each call, cookies are off so that
// only that header counts, and redirects are not followed.
class NextcloudClient : public QObject
{
    Q_OBJECT

public:
    using Handler = std::function<void(const NextcloudReply &)>;
    using Form = QList<QPair<QString, QString>>;

    explicit NextcloudClient(QObject *parent = nullptr);

    // Paths start at the server root, e.g. "/remote.php/dav/".
    void postForm(const QUrl &server, const QString &path, const Form &form, Handler handler);
    void propfind(const QUrl &server, const QString &path, const QByteArray &authorization,
                  int depth, const QByteArray &xml, Handler handler);
    void report(const QUrl &server, const QString &path, const QByteArray &authorization,
                const QByteArray &xml, Handler handler);
    void getOcs(const QUrl &server, const QString &path, const QByteArray &authorization,
                Handler handler);
    void postOcs(const QUrl &server, const QString &path, const QByteArray &authorization,
                 const Form &form, Handler handler);
    void deleteOcs(const QUrl &server, const QString &path, const QByteArray &authorization,
                   Handler handler);

private:
    void sendXml(const QByteArray &verb, QNetworkRequest request, int depth,
                 const QByteArray &xml, Handler handler);
    QNetworkRequest buildRequest(const QUrl &server, const QString &path,
                                 const QByteArray &authorization) const;
    QNetworkRequest buildOcsRequest(const QUrl &server, const QString &path,
                                    const QByteArray &authorization) const;
    void track(QNetworkReply *reply, Handler handler);

    QNetworkAccessManager *m_network;
};

#endif // FJORDTALK_NEXTCLOUDCLIENT_H
