// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "FreezeWatcher.h"
#include "auth/AccountStore.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>

#include <cerrno>
#include <csignal>
#include <execinfo.h>
#include <pthread.h>
#include <unistd.h>

namespace {

const int StackSignal = SIGUSR2;
const int MaxFrames = 64;
const int WriteStackMs = 1000;

pthread_t mainThread;
volatile sig_atomic_t logFile = -1;

// Runs on the main thread, in the middle of whatever it is doing: only what
// is safe in a signal handler.
void writeStack(int)
{
    const int savedErrno = errno;
    void *frames[MaxFrames];
    const int count = backtrace(frames, MaxFrames);
    backtrace_symbols_fd(frames, count, STDERR_FILENO);
    if (logFile >= 0)
        backtrace_symbols_fd(frames, count, logFile);
    errno = savedErrno;
}

void installHandler()
{
    void *frame[1];
    backtrace(frame, 1); // the first call loads a library, not safe in the handler
    struct sigaction action = {};
    action.sa_handler = writeStack;
    action.sa_flags = SA_RESTART;
    sigemptyset(&action.sa_mask);
    sigaction(StackSignal, &action, nullptr);
}

} // namespace

FreezeWatcher::FreezeWatcher(const QString &logPath, int patienceMs, QObject *parent)
    : QThread(parent)
    , m_logPath(logPath)
    , m_patienceMs(patienceMs)
{
    mainThread = pthread_self();
    installHandler();
}

FreezeWatcher::~FreezeWatcher()
{
    {
        QMutexLocker locker(&m_mutex);
        m_stopping = true;
    }
    m_wake.wakeAll();
    wait();
}

QString FreezeWatcher::defaultLogPath()
{
    return QFileInfo(AccountStore::settingsPath()).path() + QStringLiteral("/freeze.log");
}

void FreezeWatcher::run()
{
    bool reported = false;
    askMainThread();
    while (sleepUnlessStopped()) {
        if (m_answered.load()) {
            reported = false;
            askMainThread();
        } else if (!reported) {
            reported = true;
            report();
        }
    }
}

bool FreezeWatcher::sleepUnlessStopped()
{
    QMutexLocker locker(&m_mutex);
    if (!m_stopping)
        m_wake.wait(&m_mutex, m_patienceMs);
    return !m_stopping;
}

// This object lives on the main thread, so answer() runs there.
void FreezeWatcher::askMainThread()
{
    m_answered.store(0);
    QMetaObject::invokeMethod(this, "answer", Qt::QueuedConnection);
}

void FreezeWatcher::answer()
{
    m_answered.store(1);
}

void FreezeWatcher::report() const
{
    QFile file(m_logPath);
    const bool tooLarge = file.size() > MaxLogBytes;
    const bool open = file.open(tooLarge ? QIODevice::WriteOnly | QIODevice::Truncate
                                         : QIODevice::WriteOnly | QIODevice::Append);
    const QByteArray title =
        QStringLiteral("\nFjordTalk %1 does not respond, %2:\n")
            .arg(QCoreApplication::applicationVersion(),
                 QDateTime::currentDateTime().toString(Qt::ISODate))
            .toUtf8();
    if (open) {
        file.write(title);
        file.flush();
    }
    const ssize_t written = write(STDERR_FILENO, title.constData(), size_t(title.size()));
    Q_UNUSED(written)
    logFile = open ? file.handle() : -1;
    pthread_kill(mainThread, StackSignal);
    msleep(WriteStackMs);
    logFile = -1;
}
