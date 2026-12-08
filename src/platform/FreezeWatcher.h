// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_FREEZEWATCHER_H
#define FJORDTALK_FREEZEWATCHER_H

#include <QAtomicInt>
#include <QMutex>
#include <QString>
#include <QThread>
#include <QWaitCondition>

// Finds out why the app freezes: a thread of its own asks the main thread for
// a sign of life every PatienceMs. When none comes, it writes where the main
// thread is (its call stack: names of functions and libraries, nothing of the
// user's) to the terminal and to the log file, once per freeze.
// Create it on the main thread and call start().
class FreezeWatcher : public QThread
{
    Q_OBJECT

public:
    static constexpr int PatienceMs = 10000;
    static constexpr qint64 MaxLogBytes = 64 * 1024;

    explicit FreezeWatcher(const QString &logPath, int patienceMs = PatienceMs,
                           QObject *parent = nullptr);
    ~FreezeWatcher() override;

    // freeze.log next to the settings.
    static QString defaultLogPath();

protected:
    void run() override;

private:
    bool sleepUnlessStopped();
    void askMainThread();
    Q_INVOKABLE void answer();
    void report() const;

    const QString m_logPath;
    const int m_patienceMs;
    QAtomicInt m_answered;
    QMutex m_mutex;
    QWaitCondition m_wake;
    bool m_stopping = false;
};

#endif // FJORDTALK_FREEZEWATCHER_H
