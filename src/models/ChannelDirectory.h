// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CHANNELDIRECTORY_H
#define FJORDTALK_CHANNELDIRECTORY_H

#include <QAbstractListModel>
#include <QVector>

class ApiClient;
struct ApiResponse;

// The public channels of a team, for BrowseChannelsPage, by name. search()
// with no words lists them (GET /api/v4/teams/{id}/channels, at most
// PageSize), else asks the server (POST /api/v4/teams/{id}/channels/search).
// Archived channels are left out. Whether the user is a member already is
// for QML to ask channelsModel. QML: "channelDirectory".
class ChannelDirectory : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        DisplayNameRole,
        NameRole,
        PurposeRole,
    };

    static constexpr int PageSize = 200;

    explicit ChannelDirectory(ApiClient *api, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;

    Q_INVOKABLE void search(const QString &words, const QString &teamId);

public slots:
    // Forgets the channels; answers still to come are ignored.
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();

private:
    struct Entry
    {
        QString id;
        QString displayName;
        QString name;
        QString purpose;
    };

    void onFound(const ApiResponse &response, int request);
    void setEntries(const QVector<Entry> &entries);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    QVector<Entry> m_entries;
    int m_request = 0;
    bool m_busy = false;
    QString m_errorText;
};

#endif // FJORDTALK_CHANNELDIRECTORY_H
