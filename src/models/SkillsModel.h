// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0
//
// Running a skill follows Mattermost Agents' webapp (mattermost-plugin-agents,
// webapp/src/components/custom_prompts/custom_prompts_dropdown.tsx and
// api/api_custom_prompts.go, Apache-2.0; not its enterprise/ folder).

#ifndef FJORDTALK_SKILLSMODEL_H
#define FJORDTALK_SKILLSMODEL_H

#include "core/Skill.h"

#include <QAbstractListModel>
#include <QVariantList>

class ApiClient;
struct ApiResponse;

// The skills of Mattermost Agents that the user may run: their own, and the
// public ones of others (with an Enterprise license). Running one (render())
// gives its instructions with the chat, the agent and the user filled in, as
// text for the message being written. The list is filtered by "filter".
// "available" tells whether the server has skills at all.
// QML: "skills".
class SkillsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    // The pinned ones, whatever the filter: [{ skillId, name }].
    Q_PROPERTY(QVariantList pinned READ pinned NOTIFY countChanged)
    Q_PROPERTY(bool rendering READ rendering NOTIFY renderingChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        DescriptionRole,
        PinnedRole,
        OwnRole,
    };

    explicit SkillsModel(ApiClient *api, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool available() const;
    bool busy() const;
    QString errorText() const;
    QString filter() const;
    void setFilter(const QString &filter);
    QVariantList pinned() const;
    bool rendering() const;

    // Another user or server: forgets everything.
    void setUserId(const QString &userId);

    Q_INVOKABLE void load();
    // Answered by rendered() or renderFailed(). channelId is the chat it is
    // for, agentId the agent's bot user id.
    Q_INVOKABLE void render(const QString &skillId, const QString &channelId,
                            const QString &agentId);
    Q_INVOKABLE void cancelRender();

signals:
    void availableChanged();
    void busyChanged();
    void errorTextChanged();
    void filterChanged();
    void countChanged();
    void renderingChanged();
    void rendered(const QString &text);
    void renderFailed(const QString &message);

private:
    void onSkills(const ApiResponse &response, int generation);
    void onPins(const QJsonArray &skills, const ApiResponse &response);
    void show();
    void finishRender(const ApiResponse &response);
    void setAvailable(bool available);
    void setBusy(bool busy);
    void setRendering(bool rendering);
    void setErrorText(const QString &text);

    ApiClient *m_api;
    QString m_userId;
    QString m_filter;
    QString m_errorText;
    QVector<Skill> m_all;
    QVector<Skill> m_shown; // those that match the filter
    int m_generation = 0; // answers for an earlier user are ignored
    int m_render = 0;     // only the latest render() counts
    bool m_available = false;
    bool m_busy = false;
    bool m_rendering = false;
};

#endif // FJORDTALK_SKILLSMODEL_H
