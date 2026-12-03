// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_TEAMSMODEL_H
#define FJORDTALK_TEAMSMODEL_H

#include <QAbstractListModel>
#include <QJsonArray>
#include <QVector>

class ApiClient;
struct ApiResponse;

struct Team
{
    QString id;
    QString name;
    QString displayName;
    QString description;
};

// The teams the logged-in user belongs to (/api/v4/users/me/teams),
// sorted by display name.
class TeamsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles { IdRole = Qt::UserRole + 1, NameRole, DisplayNameRole, DescriptionRole };

    explicit TeamsModel(ApiClient *api, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;

    Q_INVOKABLE void reload();

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();

private:
    void onTeamsReply(const ApiResponse &response);
    void setTeams(QVector<Team> teams);
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    QVector<Team> m_teams;
    QString m_errorText;
    bool m_busy = false;
};

#endif // FJORDTALK_TEAMSMODEL_H
