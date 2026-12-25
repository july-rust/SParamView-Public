#pragma once
// 032_13: measure an explicitly bounded operation, including its terminal gap.
// A queued Qt callback is a dispatch probe, NOT a physical keyboard/mouse event.
#include <QCoreApplication>
#include "../src/gui/mapping_timing_03217a.hpp"
#include <QElapsedTimer>
#include <QTimer>
#include <QGuiApplication>
#include <algorithm>
#include <iostream>
#include <type_traits>
#include <utility>
#include <string>
#ifdef Q_OS_MACOS
#include <time.h>
#endif

namespace gui03213 {
inline bool withinBudget = true;
inline constexpr double budgetMs = 200.0;

class Sample {
  QElapsedTimer clock;
  QTimer timer;
  qint64 last = 0, maximum = 0, dispatch = -1;
  int ticks = 0;
  std::string stage;
  const bool scriptedModal;
  bool traced=false;
  std::int64_t traceLast=0, traceStart=0;
#ifdef Q_OS_MACOS
  // Compare wall and GUI-thread CPU over the same longest interval.
  // Off-CPU time includes OS waits and descheduling, not just runner load.
  qint64 lastCpu=-1, peakCpu=-1;
  static qint64 threadCpu() {
    timespec ts{};
    if(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&ts)!=0) return -1;
    return qint64(ts.tv_sec)*1000000000LL+ts.tv_nsec;
  }
#endif
  void observe() {
    if(traced) {
      const auto current=mapping03217a::now();
      mapping03217a::record("heartbeat_gap",traceLast,current);
      traceLast=current;
    }
    const auto now = clock.nsecsElapsed();
#ifdef Q_OS_MACOS
    if(traced) {
      const auto cpu=threadCpu();
      if(now-last>=maximum) peakCpu=lastCpu>=0 && cpu>=lastCpu ? cpu-lastCpu : -1;
      lastCpu=cpu;
    }
#endif
    maximum = std::max(maximum, now-last);
    last = now;
  }
public:
  explicit Sample(std::string label, bool modal=false)
      : stage(std::move(label)), scriptedModal(modal) {
    timer.setTimerType(Qt::PreciseTimer);
    timer.setInterval(5);
    QObject::connect(&timer, &QTimer::timeout, &timer, [this] {
      observe(); ++ticks;
      const auto queued=clock.nsecsElapsed();
      const auto traceQueued=traced?mapping03217a::now():0;
      QTimer::singleShot(0,&timer,[this,queued,traceQueued] {
        dispatch=std::max(dispatch,clock.nsecsElapsed()-queued);
        if(traced) mapping03217a::record("queued_dispatch",traceQueued,mapping03217a::now());
      });
    });
    traced=qEnvironmentVariableIsSet("SPARAMVIEW_MAPPING_TRACE") &&
      (stage=="file_new_save_scripted_dialog" || stage=="batch_open_scripted_mapping" || stage=="batch_mapping_cancel");
    if(traced) { mapping03217a::begin(); traceStart=traceLast=mapping03217a::now(); }
#ifdef Q_OS_MACOS
    if(traced) lastCpu=threadCpu();
#endif
    clock.start();
    timer.start();
    QTimer::singleShot(0, &timer, [this] {
      dispatch=std::max(dispatch,clock.nsecsElapsed());
      if(traced) mapping03217a::record("initial_dispatch",traceStart,mapping03217a::now());
    });
  }
  Sample(const Sample&) = delete;
  Sample& operator=(const Sample&) = delete;
  void finish() {
    const auto workNs=clock.nsecsElapsed();
    // Observe the final synchronous segment even if no timeout was delivered.
#ifdef Q_OS_MACOS
    if(traced && workNs-last>maximum) {
      const auto cpu=threadCpu();
      peakCpu=lastCpu>=0 && cpu>=lastCpu ? cpu-lastCpu : -1;
    }
#endif
    maximum=std::max(maximum,workNs-last);
    QCoreApplication::processEvents();
    // Do not reset last until a real timer callback or the final sample.
    observe();
    timer.stop();
    const double gapMs=maximum/1e6, dispatchMs=dispatch/1e6;
    const bool valid=dispatch>=0;
    // Keep recording scheduling jitter during native Cocoa modal transitions.
    const bool cocoaModal=scriptedModal && QGuiApplication::platformName()==QStringLiteral("cocoa");
    // Only the three-round native Windows suite checks recurrence across processes.
    const bool repeatedCsvProbe=(stage=="ild_csv" || stage=="icn_csv") &&
      QGuiApplication::platformName()==QStringLiteral("windows") &&
      qEnvironmentVariableIsSet("SPARAMVIEW_CSV_THREE_ROUNDS");
    const double limitMs=(cocoaModal || repeatedCsvProbe) ? 500.0 : budgetMs;
    const bool pass=valid && gapMs<=limitMs && dispatchMs<=limitMs;
    const bool aboveTarget=gapMs>budgetMs || dispatchMs>budgetMs;
    withinBudget &= pass;
    std::cerr<<"032_13_GUI stage="<<stage
             <<" qt_platform="<<QGuiApplication::platformName().toStdString()
             <<" heartbeat_max_gap_ms="<<gapMs
             <<" queued_dispatch_ms="<<(valid?dispatchMs:-1.0)
             <<" work_ms="<<workNs/1e6
             <<" ticks="<<ticks<<" scripted_modal="<<scriptedModal
             <<" limit_ms="<<limitMs<<" above_target="<<aboveTarget
             <<" verdict="<<(pass?"PASS":valid?"OVER_LIMIT":"UNMEASURED")
             <<std::endl;
#ifdef Q_OS_MACOS
    if(traced) std::cerr<<"033_10_PEAK stage="<<stage<<" wall_ms="<<gapMs
                        <<" gui_cpu_ms="<<(peakCpu<0?-1.0:peakCpu/1e6)<<'\n';
#endif
    if(traced) mapping03217a::end(stage);
  }
};

template<class F>
auto measure(std::string stage,F&& work,bool scriptedModal=false) {
  Sample sample(std::move(stage),scriptedModal);
  if constexpr(std::is_void_v<std::invoke_result_t<F>>) {
    std::forward<F>(work)();
    sample.finish();
  } else {
    auto result=std::forward<F>(work)();
    sample.finish();
    return result;
  }
}
} // namespace gui03213
