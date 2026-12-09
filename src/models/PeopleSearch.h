// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_PEOPLESEARCH_H
#define FJORDTALK_PEOPLESEARCH_H

#include <QAbstractListModel>
#include <QJsonArray>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The people the user can start a direct or group message with, for
// NewChatPage: the people chosen so far on top ("chosen"), then those found.
// search() with no words lists the team's people (GET /api/v4/users,
// in_team), else asks the server (POST /api/v4/users/search) for anyone the
// user may see. The user, deactivated users and remote ones are left out.
// At most MaxChosen people can be chosen: Mattermost's group messages have
// at most 8 members. QML: "peopleSearch".
class PeopleSearch : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int chosenCount READ chosenCount NOTIFY chosenChanged)
    Q_PROPERTY(QStringList chosenIds READ chosenIds NOTIFY chosenChanged)

public:
    enum Roles {
        UserIdRole = Qt::UserRole + 1,
        UsernameRole,
        FullNameRole,
        AvatarUrlRole,
        BotRole,
        ChosenRole,
    };

    static constexpr int MaxChosen = 7;
    static constexpr int PageSize = 100;

    PeopleSearch(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;
    int chosenCount() const;
    QStringList chosenIds() const;

    void setUserId(const QString &userId);

    Q_INVOKABLE void search(const QString &words, const QString &teamId);
    // Chooses the person, or takes them out again. False when MaxChosen are
    // chosen already.
    Q_INVOKABLE bool toggle(const QString &userId);

public slots:
    // Forgets the people found and chosen; answers still to come are ignored.
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();
    void chosenChanged();

private:
    struct Person
    {
        QString userId;
        QString username;
        QString fullName;
        QString avatarUrl;
        bool bot = false;
    };

    void onFound(const ApiResponse &response, int request);
    bool wanted(const QJsonObject &user) const;
    Person personFrom(const QJsonObject &user);
    void show();
    int chosenRow(const QString &userId) const;
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QString m_userId;
    QVector<Person> m_chosen;
    QVector<Person> m_found; // in the server's order, chosen ones included
    QVector<Person> m_rows;  // m_chosen, then the rest of m_found
    int m_request = 0;
    bool m_busy = false;
    QString m_errorText;
};

#endif // FJORDTALK_PEOPLESEARCH_H
