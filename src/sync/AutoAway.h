// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_AUTOAWAY_H
#define FJORDTALK_AUTOAWAY_H

#include <QObject>
#include <QVariant>

class ApiClient;
struct ApiResponse;

// Online and Away on one Mattermost server by the user's time off. The
// server saves the status and tells every Mattermost app the user is logged
// in to there.
//
// - Time off: Online becomes Away, once per period, so a status the user
//   picks afterwards stays.
// - Back at work: an Away set here becomes Online again.
// Do Not Disturb and Offline are never changed.
class AutoAway : public QObject
{
    Q_OBJECT

public:
    AutoAway(ApiClient *api, const QString &userId, QObject *parent = nullptr);

    bool busy() const;
    QString errorText() const;

    // offPeriod names the time off that now belongs to; "" when it is none.
    void apply(const QString &offPeriod);

signals:
    void busyChanged();

private:
    void onStatus(const ApiResponse &response, const QString &offPeriod);
    void change(const QString &status, const QString &offPeriod);
    void onChanged(const ApiResponse &response, const QString &status, const QString &offPeriod);
    void finish(const QString &errorText = QString());
    QVariant stored(const QString &key) const;
    void store(const QString &key, const QVariant &value);

    ApiClient *m_api;
    QString m_userId;
    QString m_errorText;
    QString m_next; // the time off to apply after the request under way
    bool m_hasNext = false;
    bool m_busy = false;
};

#endif // FJORDTALK_AUTOAWAY_H
