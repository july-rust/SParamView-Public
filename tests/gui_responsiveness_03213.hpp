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
  void observe() {
    if(traced) {
      const auto current=mapping03217a::now();
      mapping03217a::record("heartbeat_gap",traceLast,current);
      traceLast=current;
    }
    const auto now = clock.nsecsElapsed();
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
      (stage=="batch_open_scripted_mapping" || stage=="batch_mapping_cancel");
    if(traced) { mapping03217a::begin(); traceStart=traceLast=mapping03217a::now(); }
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
    maximum=std::max(maximum,workNs-last);
    QCoreApplication::processEvents();
    // Do not reset last until a real timer callback or the final sample.
    observe();
    timer.stop();
    const double gapMs=maximum/1e6, dispatchMs=dispatch/1e6;
    const bool valid=dispatch>=0;
    const bool pass=valid && gapMs<=budgetMs && dispatchMs<=budgetMs;
    withinBudget &= pass;
    std::cerr<<"032_13_GUI stage="<<stage
             <<" qt_platform="<<QGuiApplication::platformName().toStdString()
             <<" heartbeat_max_gap_ms="<<gapMs
             <<" queued_dispatch_ms="<<(valid?dispatchMs:-1.0)
             <<" work_ms="<<workNs/1e6
             <<" ticks="<<ticks<<" scripted_modal="<<scriptedModal
             <<" verdict="<<(pass?"PASS":valid?"OVER_200_MS":"UNMEASURED")
             <<std::endl;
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
