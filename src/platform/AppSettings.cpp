// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "AppSettings.h"
#include "auth/AccountStore.h"

#include <QSettings>

namespace {

const QString UnifiedUnreadsKey = QStringLiteral("settings/unifiedUnreads");
const QString RichTextEditorKey = QStringLiteral("settings/richTextEditor");

bool readFlag(const QString &key)
{
    return QSettings(AccountStore::settingsPath(), QSettings::IniFormat).value(key, false).toBool();
}

void writeFlag(const QString &key, bool value)
{
    QSettings(AccountStore::settingsPath(), QSettings::IniFormat).setValue(key, value);
}

} // namespace

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_unifiedUnreads(readFlag(UnifiedUnreadsKey))
    , m_richTextEditor(readFlag(RichTextEditorKey))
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
    writeFlag(UnifiedUnreadsKey, enabled);
    emit unifiedUnreadsChanged();
}

bool AppSettings::richTextEditor() const
{
    return m_richTextEditor;
}

void AppSettings::setRichTextEditor(bool enabled)
{
    if (m_richTextEditor == enabled)
        return;
    m_richTextEditor = enabled;
    writeFlag(RichTextEditorKey, enabled);
    emit richTextEditorChanged();
}
