// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELMEMBERSMODEL_H
#define FJORDTALK_CHANNELMEMBERSMODEL_H

#include <QAbstractListModel>
#include <QJsonArray>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// Every member of one channel, for ChannelInfoPage: administrators first
// (section "Administrators"), then the other members ("Members"), each by
// username. The members come from /channels/{id}/members, PageSize at a
// time up to MaxMembers; a member is an administrator when the server says
// scheme_admin or lists the channel_admin role. Names and profile pictures
// come from POST /users/ids. QML: "channelMembers".
class ChannelMembersModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        UserIdRole = Qt::UserRole + 1,
        UsernameRole,
        FullNameRole,
        AvatarUrlRole,
        AdminRole,
        SectionRole,
    };

    static constexpr int PageSize = 200;
    static constexpr int MaxMembers = 2000;

    ChannelMembersModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;

    Q_INVOKABLE void load(const QString &channelId);

public slots:
    void clear();

signals:
    void busyChanged();
    void countChanged();

private:
    struct Member
    {
        QString userId;
        QString username;
        QString fullName;
        QString avatarUrl;
        bool admin = false;
    };

    void fetchPage(int page, int request);
    void onMembersPage(const ApiResponse &response, int page, int request);
    void fetchUsers(int request);
    void onUsers(const ApiResponse &response, int request);
    void setBusy(bool busy);

    ApiClient *m_api;
    UserDirectory *m_users;
    QString m_channelId;
    QVector<Member> m_members;  // shown
    QVector<Member> m_incoming; // being loaded
    int m_request = 0;          // replies for an earlier channel are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_CHANNELMEMBERSMODEL_H
