// neo9 用のできごとの配り係。待つときは、画面のスレッドが増やす 1 つの数 (n9_qt_wake) の上で眠る
#ifndef QEVENTDISPATCHER_NEO9_P_H
#define QEVENTDISPATCHER_NEO9_P_H
#include <QtCore/qabstracteventdispatcher.h>
#include <QtCore/private/qabstracteventdispatcher_p.h>
#include <QtCore/private/qtimerinfo_unix_p.h>
extern "C" int n9_qt_wake;
QT_BEGIN_NAMESPACE
class QEventDispatcherNeo9Private;
class Q_CORE_EXPORT QEventDispatcherNeo9 : public QAbstractEventDispatcherV2
{
    Q_OBJECT
    Q_DECLARE_PRIVATE(QEventDispatcherNeo9)
public:
    explicit QEventDispatcherNeo9(QObject *parent = nullptr);
    ~QEventDispatcherNeo9();
    bool processEvents(QEventLoop::ProcessEventsFlags flags) override;
    void registerSocketNotifier(QSocketNotifier *) final {}
    void unregisterSocketNotifier(QSocketNotifier *) final {}
    void registerTimer(Qt::TimerId timerId, Duration interval, Qt::TimerType timerType, QObject *object) final;
    bool unregisterTimer(Qt::TimerId timerId) final;
    bool unregisterTimers(QObject *object) final;
    QList<TimerInfoV2> timersForObject(QObject *object) const final;
    Duration remainingTime(Qt::TimerId timerId) const final;
    void wakeUp() override;
    void interrupt() final;
protected:
    virtual bool pump(QEventLoop::ProcessEventsFlags) { return false; }   // 窓のできごとを取り込む (画面つきのときに使う)
};
class Q_CORE_EXPORT QEventDispatcherNeo9Private : public QAbstractEventDispatcherPrivate
{
    Q_DECLARE_PUBLIC(QEventDispatcherNeo9)
public:
    QTimerInfoList timers;
    bool interrupted = false;
};
QT_END_NAMESPACE
#endif
