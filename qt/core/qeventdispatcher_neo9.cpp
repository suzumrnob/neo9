#include "qeventdispatcher_neo9_p.h"
#include <QtCore/private/qcoreapplication_p.h>
#include <QtCore/private/qthread_p.h>
#include <chrono>
extern "C" {
int n9_qt_wake;
__attribute__((import_module("os9"), import_name("F$ID"))) int n9_F_ID(void);
}
QT_BEGIN_NAMESPACE
using namespace std::chrono;
__attribute__((target("atomics"))) static void sleepOn(int seen, long long ns) { __builtin_wasm_memory_atomic_wait32(&n9_qt_wake, seen, ns); }
__attribute__((target("atomics"))) static int wakeCount() { return __atomic_load_n(&n9_qt_wake, __ATOMIC_SEQ_CST); }
QEventDispatcherNeo9::QEventDispatcherNeo9(QObject *parent) : QAbstractEventDispatcherV2(*new QEventDispatcherNeo9Private, parent) {}
QEventDispatcherNeo9::~QEventDispatcherNeo9() { d_func()->timers.clearTimers(); }
bool QEventDispatcherNeo9::processEvents(QEventLoop::ProcessEventsFlags flags)
{
    Q_D(QEventDispatcherNeo9);
    d->interrupted = false;
    emit awake();
    int seen = wakeCount();
    n9_F_ID();
    QCoreApplicationPrivate::sendPostedEvents(nullptr, 0, d->threadData.loadRelaxed());
    if (d->interrupted)
        return false;
    bool did = pump(flags);
    const bool withTimers = !(flags & QEventLoop::X11ExcludeTimers);
    if (withTimers && !d->interrupted)
        did |= d->timers.activateTimers() > 0;
    if (did || d->interrupted || !(flags & QEventLoop::WaitForMoreEvents) || !d->threadData.loadRelaxed()->canWaitLocked())
        return did;
    emit aboutToBlock();
    while (!d->interrupted && wakeCount() == seen) {
        nanoseconds left = 100ms;                       // ときどき起きて、シグナル (Ctrl+C など) を受け取る
        bool due = false;
        if (withTimers) {
            if (auto t = d->timers.timerWait(); t && *t < left) {
                left = *t;
                due = true;
            }
        }
        if (left > 0ns)
            sleepOn(seen, left.count());
        n9_F_ID();
        if (due)
            break;
    }
    did = pump(flags);
    if (withTimers && !d->interrupted)
        did |= d->timers.activateTimers() > 0;
    return did;
}
void QEventDispatcherNeo9::registerTimer(Qt::TimerId id, Duration iv, Qt::TimerType type, QObject *obj) { d_func()->timers.registerTimer(id, iv, type, obj); }
bool QEventDispatcherNeo9::unregisterTimer(Qt::TimerId id) { return d_func()->timers.unregisterTimer(id); }
bool QEventDispatcherNeo9::unregisterTimers(QObject *obj) { return d_func()->timers.unregisterTimers(obj); }
QList<QAbstractEventDispatcher::TimerInfoV2> QEventDispatcherNeo9::timersForObject(QObject *obj) const { return d_func()->timers.registeredTimers(obj); }
QAbstractEventDispatcher::Duration QEventDispatcherNeo9::remainingTime(Qt::TimerId id) const { return d_func()->timers.remainingDuration(id); }
void QEventDispatcherNeo9::wakeUp() { ++n9_qt_wake; }
void QEventDispatcherNeo9::interrupt() { d_func()->interrupted = true; wakeUp(); }
QT_END_NAMESPACE
#include "moc_qeventdispatcher_neo9_p.cpp"
