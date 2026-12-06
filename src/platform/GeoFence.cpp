// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "GeoFence.h"
#include "auth/AccountStore.h"
#include "core/GeoText.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QGeoPositionInfo>
#include <QGeoPositionInfoSource>
#include <QSettings>
#include <QUrl>

namespace {

const QString ApplicationsDir = QStringLiteral("/usr/share/applications");

QString latitudeKey(const QString &kind)
{
    return QStringLiteral("geofence/%1Latitude").arg(kind);
}

QString longitudeKey(const QString &kind)
{
    return QStringLiteral("geofence/%1Longitude").arg(kind);
}

bool knownKind(const QString &kind)
{
    return kind == QLatin1String("office") || kind == QLatin1String("home");
}

} // namespace

GeoFence::GeoFence(QObject *parent)
    : QObject(parent)
    , m_source(QGeoPositionInfoSource::createDefaultSource(this))
{
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(FixTimeoutMs);
    connect(&m_timeout, &QTimer::timeout, this, &GeoFence::onTimeout);
    if (!m_source)
        return;
    m_source->setPreferredPositioningMethods(QGeoPositionInfoSource::AllPositioningMethods);
    connect(m_source, &QGeoPositionInfoSource::positionUpdated, this, &GeoFence::onPosition);
    // error is also a getter in Qt 5.6: pick the signal.
    connect(m_source,
            static_cast<void (QGeoPositionInfoSource::*)(QGeoPositionInfoSource::Error)>(
                &QGeoPositionInfoSource::error),
            this, [this](QGeoPositionInfoSource::Error error) { onError(int(error)); });
}

bool GeoFence::hasOffice() const
{
    return place(QStringLiteral("office")).isValid();
}

bool GeoFence::hasHome() const
{
    return place(QStringLiteral("home")).isValid();
}

QString GeoFence::officeText() const
{
    const QGeoCoordinate office = place(QStringLiteral("office"));
    return office.isValid() ? GeoText::format(office.latitude(), office.longitude()) : QString();
}

QString GeoFence::homeText() const
{
    const QGeoCoordinate home = place(QStringLiteral("home"));
    return home.isValid() ? GeoText::format(home.latitude(), home.longitude()) : QString();
}

QString GeoFence::lastPlace() const
{
    return m_lastPlace;
}

bool GeoFence::locating() const
{
    return m_locating;
}

bool GeoFence::mapsAvailable() const
{
    return !mapsDesktopFile().isEmpty();
}

void GeoFence::useCurrentPosition(const QString &kind)
{
    if (knownKind(kind))
        requestFix(kind);
}

bool GeoFence::usePlaceText(const QString &kind, const QString &text)
{
    const GeoText::Place parsed = GeoText::parse(text);
    if (!knownKind(kind) || !parsed.valid)
        return false;
    storePlace(kind, QGeoCoordinate(parsed.latitude, parsed.longitude));
    emit placeSaved(kind);
    return true;
}

void GeoFence::clearPlace(const QString &kind)
{
    if (!knownKind(kind))
        return;
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    settings.remove(latitudeKey(kind));
    settings.remove(longitudeKey(kind));
    emit placesChanged();
}

// Opened through its launcher, as the system's file opener does: Sailjail
// lets a sandboxed app do that, unlike calling the app over D-Bus.
bool GeoFence::openMaps()
{
    const QString desktopFile = mapsDesktopFile();
    return !desktopFile.isEmpty() && QDesktopServices::openUrl(QUrl::fromLocalFile(desktopFile));
}

void GeoFence::check()
{
    if (!hasOffice() && !hasHome()) {
        setLastPlace(QString());
        emit located(QString());
        emit finished();
        return;
    }
    requestFix(QString());
}

void GeoFence::requestFix(const QString &pinKind)
{
    if (!m_source) {
        emit failed(tr("This phone has no positioning."));
        emit finished();
        return;
    }
    if (m_locating) {
        if (!pinKind.isEmpty())
            m_pinKind = pinKind; // pinning wins over a running check
        return;
    }
    m_pinKind = pinKind;
    m_locating = true;
    emit locatingChanged();
    const QGeoPositionInfo recent = m_source->lastKnownPosition(false);
    if (recent.isValid() && recent.coordinate().isValid()
        && recent.timestamp().secsTo(QDateTime::currentDateTime()) <= RecentFixSeconds) {
        QTimer::singleShot(0, this, [this, recent]() { onPosition(recent); });
        return;
    }
    m_timeout.start();
    m_source->startUpdates();
}

void GeoFence::onPosition(const QGeoPositionInfo &info)
{
    const QGeoCoordinate here = info.coordinate();
    if (!m_locating || !here.isValid())
        return;
    const QString pinKind = m_pinKind;
    finishFix();
    if (!pinKind.isEmpty()) {
        storePlace(pinKind, here);
        emit placeSaved(pinKind);
        emit finished();
        return;
    }
    const QGeoCoordinate office = place(QStringLiteral("office"));
    const QGeoCoordinate home = place(QStringLiteral("home"));
    QString found;
    if (office.isValid() && here.distanceTo(office) <= RadiusMeters)
        found = QStringLiteral("office");
    else if (home.isValid() && here.distanceTo(home) <= RadiusMeters)
        found = QStringLiteral("home");
    setLastPlace(found.isEmpty() ? QStringLiteral("elsewhere") : found);
    emit located(found);
    emit finished();
}

void GeoFence::onTimeout()
{
    if (!m_locating)
        return;
    finishFix();
    emit failed(tr("Could not find the position. Is location turned on? Indoors it can take a while: try again near a window."));
    emit finished();
}

void GeoFence::onError(int error)
{
    if (!m_locating)
        return;
    finishFix();
    switch (error) {
    case QGeoPositionInfoSource::AccessError:
        emit failed(tr("FjordTalk may not use the location. Allow it in the phone's Settings → Apps → FjordTalk."));
        break;
    case QGeoPositionInfoSource::ClosedError:
        emit failed(tr("Location is turned off. Turn it on in the phone's Settings → Location."));
        break;
    default:
        emit failed(tr("Could not find the position."));
    }
    emit finished();
}

void GeoFence::finishFix()
{
    m_timeout.stop();
    if (m_source)
        m_source->stopUpdates();
    m_pinKind.clear();
    m_locating = false;
    emit locatingChanged();
}

QGeoCoordinate GeoFence::place(const QString &kind) const
{
    const QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    if (!settings.contains(latitudeKey(kind)))
        return QGeoCoordinate();
    return QGeoCoordinate(settings.value(latitudeKey(kind)).toDouble(),
                          settings.value(longitudeKey(kind)).toDouble());
}

void GeoFence::storePlace(const QString &kind, const QGeoCoordinate &coordinate)
{
    if (!coordinate.isValid())
        return;
    QSettings settings(AccountStore::settingsPath(), QSettings::IniFormat);
    settings.setValue(latitudeKey(kind), coordinate.latitude());
    settings.setValue(longitudeKey(kind), coordinate.longitude());
    emit placesChanged();
}

void GeoFence::setLastPlace(const QString &place)
{
    if (m_lastPlace == place)
        return;
    m_lastPlace = place;
    emit lastPlaceChanged();
}

// Organic Maps' launcher, whatever the package calls it.
QString GeoFence::mapsDesktopFile()
{
    const QStringList files = QDir(ApplicationsDir)
                                  .entryList({QStringLiteral("*organic*maps*.desktop")},
                                             QDir::Files); // not case-sensitive
    return files.isEmpty() ? QString() : ApplicationsDir + QLatin1Char('/') + files.first();
}
