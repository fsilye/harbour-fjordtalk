// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELSMODEL_H
#define FJORDTALK_CHANNELSMODEL_H

#include "core/Channel.h"

#include <QAbstractListModel>
#include <QHash>
#include <QJsonArray>
#include <QVector>

class ApiClient;
struct ApiResponse;

// The channels of one team the logged-in user is a member of, plus their
// direct and group messages, grouped into the sections Public channels,
// Private channels and Direct messages (the "section" role). Direct
// messages are named after the other user.
class ChannelsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles { IdRole = Qt::UserRole + 1, DisplayNameRole, TypeRole, SectionRole };

    explicit ChannelsModel(ApiClient *api, QObject *parent = nullptr);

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
    void fetchPartnerNames(QVector<Channel> channels, int request);
    void onUsersReply(const ApiResponse &response, QVector<Channel> channels, int request);
    QJsonArray partnerIds(const QVector<Channel> &channels) const;
    void applyPartnerNames(QVector<Channel> &channels, const QHash<QString, QString> &names) const;
    QString sectionTitle(const Channel &channel) const;
    void finish(QVector<Channel> channels);
    void setChannels(QVector<Channel> channels);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    QVector<Channel> m_channels;
    QString m_userId;
    QString m_errorText;
    int m_request = 0; // replies to an older load() are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_CHANNELSMODEL_H
