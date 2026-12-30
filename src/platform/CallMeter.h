// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CALLMETER_H
#define FJORDTALK_CALLMETER_H

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

// Measurements for the Calls stop point (0.48, docs/CALLS-PLAN.md): while
// running, every IntervalSeconds the app's CPU (FjordTalk with its web
// view: Gecko runs in the app's own process), the phone's CPU, the app's
// memory and the battery. Only numbers: nothing about the call or the
// people in it. save() writes a report to Documents.
// QML: FjordTalk 1.0 CallMeter.
class CallMeter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(int seconds READ seconds NOTIFY measured)
    // % of one core, over the last interval and since start.
    Q_PROPERTY(double appCpu READ appCpu NOTIFY measured)
    Q_PROPERTY(double appCpuAverage READ appCpuAverage NOTIFY measured)
    // % of all cores together.
    Q_PROPERTY(double phoneCpu READ phoneCpu NOTIFY measured)
    Q_PROPERTY(double phoneCpuAverage READ phoneCpuAverage NOTIFY measured)
    Q_PROPERTY(int memoryMb READ memoryMb NOTIFY measured)
    Q_PROPERTY(int memoryPeakMb READ memoryPeakMb NOTIFY measured)
    // %, -1 when the phone does not tell.
    Q_PROPERTY(int batteryStart READ batteryStart NOTIFY measured)
    Q_PROPERTY(int batteryNow READ batteryNow NOTIFY measured)

public:
    static constexpr int IntervalSeconds = 2;

    explicit CallMeter(QObject *parent = nullptr);

    bool running() const;
    void setRunning(bool running);
    int seconds() const;
    double appCpu() const;
    double appCpuAverage() const;
    double phoneCpu() const;
    double phoneCpuAverage() const;
    int memoryMb() const;
    int memoryPeakMb() const;
    int batteryStart() const;
    int batteryNow() const;

    // Writes the text to ~/Documents/FjordTalk-calls-test-<time>.txt and
    // returns the file's path; empty when it could not.
    Q_INVOKABLE QString save(const QString &text) const;

signals:
    void runningChanged();
    void measured();

private:
    void sample();
    static qint64 processTicks();
    static void systemTicks(qint64 *busy, qint64 *total);
    static int residentMb();
    static int battery();

    QTimer m_timer;
    QElapsedTimer m_clock;
    qint64 m_ticksPerSecond = 100;
    int m_cores = 1;
    qint64 m_startProcess = 0, m_lastProcess = 0;
    qint64 m_startBusy = 0, m_startTotal = 0, m_lastBusy = 0, m_lastTotal = 0;
    qint64 m_lastMs = 0;
    double m_appCpu = 0, m_phoneCpu = 0;
    double m_appCpuAverage = 0, m_phoneCpuAverage = 0;
    int m_memoryMb = 0, m_memoryPeakMb = 0;
    int m_batteryStart = -1, m_batteryNow = -1;
};

#endif // FJORDTALK_CALLMETER_H
