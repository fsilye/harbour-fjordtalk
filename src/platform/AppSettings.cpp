// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AppSettings.h"
#include "auth/AccountStore.h"

#include <QSettings>

namespace {

const QString UnifiedUnreadsKey = QStringLiteral("settings/unifiedUnreads");

} // namespace

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_unifiedUnreads(QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
                           .value(UnifiedUnreadsKey, false)
                           .toBool())
{
}

bool AppSettings::unifiedUnreads() const
{
    return m_unifiedUnreads;
}

void AppSettings::setUnifiedUnreads(bool enabled)
{
    if (m_unifiedUnreads == enabled)
        return;
    m_unifiedUnreads = enabled;
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat)
        .setValue(UnifiedUnreadsKey, enabled);
    emit unifiedUnreadsChanged();
}
