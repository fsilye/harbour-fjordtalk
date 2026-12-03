// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELSMODEL_H
#define FJORDTALK_CHANNELSMODEL_H

#include "core/Channel.h"

#include <QAbstractListModel>
#include <QStringList>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// The channels of one team the logged-in user is a member of, plus their
// most recent direct and group messages (at most MaxDirectMessages),
// grouped into the sections Public channels, Private channels and Direct
// messages (the "section" role). Direct messages are named after the other
// user and carry their profile picture ("avatarUrl", empty when none).
class ChannelsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        DisplayNameRole,
        TypeRole,
        SectionRole,
        AvatarUrlRole,
    };

    static constexpr int MaxDirectMessages = 10;

    ChannelsModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;

    // Whose direct messages these are; needed to name them after the partner.
    void setUserId(const QString &userId);

    Q_INVOKABLE void load(const QString &teamId);

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();

private:
    void onChannelsReply(const ApiResponse &response, int request);
    void onMembersReply(const ApiResponse &response, QVector<Channel> channels, int request);
    void fetchPartnerNames(QVector<Channel> channels, int request);
    QStringList partnerIds(const QVector<Channel> &channels) const;
    void applyPartnerNames(QVector<Channel> &channels) const;
    QString sectionTitle(const Channel &channel) const;
    void finish(QVector<Channel> channels);
    void setChannels(QVector<Channel> channels);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVector<Channel> m_channels;
    QString m_teamId;
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // replies to an older load() are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_CHANNELSMODEL_H
