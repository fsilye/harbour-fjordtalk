// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_REACTIONSMODEL_H
#define FJORDTALK_REACTIONSMODEL_H

#include <QAbstractListModel>
#include <QJsonObject>
#include <QStringList>
#include <QVariantList>
#include <QVector>

class ApiClient;
class UserDirectory;
struct ApiResponse;

// Who reacted with which emoji on one message, for ReactionsPage: a row
// per person and emoji, the emojis in the order they were first used and
// the people oldest first. The names come from POST /api/v4/users/ids
// (kept in UserDirectory too). "emojis" lists each emoji with its count;
// "filter" shows only one emoji ("" = all). QML: "reactionsModel".
class ReactionsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int total READ total NOTIFY emojisChanged)
    Q_PROPERTY(QVariantList emojis READ emojis NOTIFY emojisChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)

public:
    enum Roles {
        UserIdRole = Qt::UserRole + 1,
        UsernameRole,
        FullNameRole,
        AvatarUrlRole,
        EmojiNameRole,
        EmojiUrlRole,
    };

    ReactionsModel(ApiClient *api, UserDirectory *users, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const;
    QString errorText() const;
    int total() const;
    QVariantList emojis() const;
    QString filter() const;
    void setFilter(const QString &emojiName);

    // reactions: [{ emojiName, userId }] oldest first, as
    // PostsModel::reactionUsers gives them.
    Q_INVOKABLE void load(const QVariantList &reactions);

public slots:
    void clear();

signals:
    void busyChanged();
    void errorTextChanged();
    void countChanged();
    void emojisChanged();
    void filterChanged();

private:
    struct Reaction
    {
        QString emojiName;
        QString userId;
        QString username;
        QString fullName;
        QString avatarUrl;
    };

    void onUsers(const ApiResponse &response, int request);
    void fillIn(const QHash<QString, QJsonObject> &users);
    void sortByEmoji();
    void showFiltered();
    void setBusy(bool busy);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    UserDirectory *m_users;
    QVector<Reaction> m_all;   // every reaction with a known name
    QVector<Reaction> m_shown; // those of the filter
    QStringList m_order;       // emoji names, first used first
    QString m_filter;
    QString m_errorText;
    int m_request = 0; // answers for an earlier message are ignored
    bool m_busy = false;
};

#endif // FJORDTALK_REACTIONSMODEL_H
