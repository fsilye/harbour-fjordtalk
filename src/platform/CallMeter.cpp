// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "CallMeter.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QStringList>
#include <QTextStream>
#include <QThread>

#include <unistd.h>

namespace {

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

CallMeter::CallMeter(QObject *parent)
    : QObject(parent)
{
    const long ticks = sysconf(_SC_CLK_TCK);
    if (ticks > 0)
        m_ticksPerSecond = ticks;
    m_cores = qMax(1, QThread::idealThreadCount());
    m_timer.setInterval(IntervalSeconds * 1000);
    connect(&m_timer, &QTimer::timeout, this, &CallMeter::sample);
}

bool CallMeter::running() const
{
    return m_timer.isActive();
}

void CallMeter::setRunning(bool running)
{
    if (running == m_timer.isActive())
        return;
    if (running) {
        m_clock.start();
        m_lastMs = 0;
        m_startProcess = m_lastProcess = processTicks();
        systemTicks(&m_startBusy, &m_startTotal);
        m_lastBusy = m_startBusy;
        m_lastTotal = m_startTotal;
        m_appCpu = m_phoneCpu = m_appCpuAverage = m_phoneCpuAverage = 0;
        m_memoryMb = m_memoryPeakMb = residentMb();
        m_batteryStart = m_batteryNow = battery();
        m_timer.start();
        emit measured();
    } else {
        m_timer.stop();
    }
    emit runningChanged();
}

int CallMeter::seconds() const
{
    return m_clock.isValid() ? static_cast<int>(m_clock.elapsed() / 1000) : 0;
}

double CallMeter::appCpu() const { return m_appCpu; }
double CallMeter::appCpuAverage() const { return m_appCpuAverage; }
double CallMeter::phoneCpu() const { return m_phoneCpu; }
double CallMeter::phoneCpuAverage() const { return m_phoneCpuAverage; }
int CallMeter::memoryMb() const { return m_memoryMb; }
int CallMeter::memoryPeakMb() const { return m_memoryPeakMb; }
int CallMeter::batteryStart() const { return m_batteryStart; }
int CallMeter::batteryNow() const { return m_batteryNow; }

void CallMeter::sample()
{
    const qint64 nowMs = m_clock.elapsed();
    const qint64 process = processTicks();
    qint64 busy = 0, total = 0;
    systemTicks(&busy, &total);

    const double intervalSeconds = (nowMs - m_lastMs) / 1000.0;
    const double allSeconds = nowMs / 1000.0;
    if (intervalSeconds > 0)
        m_appCpu = 100.0 * (process - m_lastProcess) / m_ticksPerSecond / intervalSeconds;
    if (allSeconds > 0)
        m_appCpuAverage = 100.0 * (process - m_startProcess) / m_ticksPerSecond / allSeconds;
    if (total > m_lastTotal)
        m_phoneCpu = 100.0 * (busy - m_lastBusy) / (total - m_lastTotal);
    if (total > m_startTotal)
        m_phoneCpuAverage = 100.0 * (busy - m_startBusy) / (total - m_startTotal);

    m_lastMs = nowMs;
    m_lastProcess = process;
    m_lastBusy = busy;
    m_lastTotal = total;
    m_memoryMb = residentMb();
    m_memoryPeakMb = qMax(m_memoryPeakMb, m_memoryMb);
    m_batteryNow = battery();
    emit measured();
}

// utime + stime, fields 14 and 15 of /proc/self/stat; the name in
// parentheses may hold spaces, so counting starts after it.
qint64 CallMeter::processTicks()
{
    const QByteArray stat = readFile(QStringLiteral("/proc/self/stat"));
    const int end = stat.lastIndexOf(')');
    if (end < 0)
        return 0;
    const QList<QByteArray> fields = stat.mid(end + 2).split(' ');
    // After the name: state is field 3, so utime (14) is at index 11.
    if (fields.size() < 13)
        return 0;
    return fields.at(11).toLongLong() + fields.at(12).toLongLong();
}

// The first line of /proc/stat: user nice system idle iowait irq softirq steal.
void CallMeter::systemTicks(qint64 *busy, qint64 *total)
{
    const QByteArray stat = readFile(QStringLiteral("/proc/stat"));
    const QList<QByteArray> fields = stat.left(stat.indexOf('\n')).simplified().split(' ');
    *busy = 0;
    *total = 0;
    for (int i = 1; i < fields.size() && i <= 8; ++i) {
        const qint64 value = fields.at(i).toLongLong();
        *total += value;
        if (i != 4 && i != 5) // idle and iowait
            *busy += value;
    }
}

int CallMeter::residentMb()
{
    const QByteArray status = readFile(QStringLiteral("/proc/self/status"));
    for (const QByteArray &line : status.split('\n')) {
        if (line.startsWith("VmRSS:"))
            return static_cast<int>(line.mid(6).simplified().split(' ').value(0).toLongLong() / 1024);
    }
    return 0;
}

int CallMeter::battery()
{
    bool ok = false;
    const int value =
        readFile(QStringLiteral("/sys/class/power_supply/battery/capacity")).trimmed().toInt(&ok);
    return ok ? value : -1;
}

QString CallMeter::save(const QString &text) const
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (folder.isEmpty() || !QDir().mkpath(folder))
        return QString();
    const QString path = folder + QStringLiteral("/FjordTalk-calls-test-")
                         + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"))
                         + QStringLiteral(".txt");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return QString();
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << text;
    return path;
}
