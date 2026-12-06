// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_GEOFENCE_H
#define FJORDTALK_GEOFENCE_H

#include <QGeoCoordinate>
#include <QObject>
#include <QTimer>

class QGeoPositionInfo;
class QGeoPositionInfoSource;

// Where the phone is: at the office, at home (within RadiusMeters of the
// places the user pinned) or elsewhere. The places are kept on the phone
// (settings.conf); they are set from the current position (GPS), or from
// text the user copied in a map app (GeoText), e.g. after openMaps() has
// opened Organic Maps. check() finds the position and reports the result
// with located(place) - "office", "home" or "" - or failed().
//
// A position: a recent one the system already has (at most
// RecentFixSeconds old) is used at once; otherwise updates are started -
// satellites and network, whichever answers first - and stopped at the
// first fix, or after FixTimeoutMs.
// The app calls check() every 5 minutes (a background job) while
// Settings → Custom status by location is on. QML: "geoFence".
class GeoFence : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasOffice READ hasOffice NOTIFY placesChanged)
    Q_PROPERTY(bool hasHome READ hasHome NOTIFY placesChanged)
    Q_PROPERTY(QString officeText READ officeText NOTIFY placesChanged)
    Q_PROPERTY(QString homeText READ homeText NOTIFY placesChanged)
    // The last check: "office", "home", "elsewhere", or "" before any.
    Q_PROPERTY(QString lastPlace READ lastPlace NOTIFY lastPlaceChanged)
    Q_PROPERTY(bool locating READ locating NOTIFY locatingChanged)
    // A map app to pin a place in was found (Organic Maps).
    Q_PROPERTY(bool mapsAvailable READ mapsAvailable CONSTANT)

public:
    static constexpr int RadiusMeters = 100;
    static constexpr int FixTimeoutMs = 120 * 1000;
    static constexpr int RecentFixSeconds = 120;

    explicit GeoFence(QObject *parent = nullptr);

    bool hasOffice() const;
    bool hasHome() const;
    QString officeText() const;
    QString homeText() const;
    QString lastPlace() const;
    bool locating() const;
    bool mapsAvailable() const;

    // kind: "office" or "home".
    Q_INVOKABLE void useCurrentPosition(const QString &kind);
    // Returns false when the text holds no place.
    Q_INVOKABLE bool usePlaceText(const QString &kind, const QString &text);
    Q_INVOKABLE void clearPlace(const QString &kind);
    Q_INVOKABLE bool openMaps();
    Q_INVOKABLE void check();

signals:
    void placesChanged();
    void lastPlaceChanged();
    void locatingChanged();
    // place: "office", "home" or "" (neither).
    void located(const QString &place);
    void failed(const QString &message);
    // A place was pinned (kind: "office" or "home").
    void placeSaved(const QString &kind);
    // A check (or a place from the current position) is over.
    void finished();

private:
    void requestFix(const QString &pinKind);
    void onPosition(const QGeoPositionInfo &info);
    void onTimeout();
    void onError(int error);
    void finishFix();
    QGeoCoordinate place(const QString &kind) const;
    void storePlace(const QString &kind, const QGeoCoordinate &coordinate);
    void setLastPlace(const QString &place);
    static QString mapsDesktopFile();

    QGeoPositionInfoSource *m_source = nullptr;
    QTimer m_timeout;
    QString m_pinKind; // pinning a place instead of checking
    QString m_lastPlace;
    bool m_locating = false;
};

#endif // FJORDTALK_GEOFENCE_H
