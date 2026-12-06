// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_NEXTCLOUDCALENDARS_H
#define FJORDTALK_NEXTCLOUDCALENDARS_H

#include <QAbstractListModel>
#include <QStringList>
#include <QVector>

class NextcloudAccount;
class NextcloudClient;
struct NextcloudReply;

// The user's calendars in Nextcloud - their own, shared ones and those
// subscribed to by link - and which of them count as meetings
// (MeetingStatus). The choice is kept on the phone (settings.conf); none is
// chosen at first. QML: "nextcloudCalendars".
class NextcloudCalendars : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        CalendarIdRole = Qt::UserRole + 1,
        NameRole,
        ChosenRole,
    };

    NextcloudCalendars(NextcloudClient *client, NextcloudAccount *account,
                       QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;
    // The ids of the chosen calendars: their folder names, as in the URL.
    QStringList chosen() const;

    Q_INVOKABLE void load();
    Q_INVOKABLE void toggle(const QString &calendarId);
    // Forgets the calendars and the choice (logged out).
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();
    void chosenChanged();

private:
    struct Calendar
    {
        QString id;
        QString name;
    };

    void onCalendars(const NextcloudReply &reply);
    void show(const QVector<Calendar> &calendars);
    void setChosen(const QStringList &chosen);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    NextcloudClient *m_client;
    NextcloudAccount *m_account;
    QVector<Calendar> m_calendars;
    QStringList m_chosen;
    QString m_errorText;
    int m_request = 0;
    bool m_busy = false;
};

#endif // FJORDTALK_NEXTCLOUDCALENDARS_H
