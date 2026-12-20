#include "core_internal.hpp"

namespace si {
std::vector<Result> runJobs(const std::vector<Job> &jobs,
                            const Settings &settings, Control *control,
                            const WorkerRunner &runner) {
  // Run each job against its own settings copy. Workers claim indices atomically,
  // so the output follows input order even when slow traces finish last.
  check(control);
  if (jobs.empty())
    return {};
  std::vector<Result> out(jobs.size());
  std::atomic_size_t next{0}, done{0};
  std::mutex progressMutex;
  size_t threads = workerLimit(settings.performance, jobs.size(),
                               std::thread::hardware_concurrency());
  auto work = [&]() {
    while (true) {
      size_t i = next.fetch_add(1);
      if (i >= jobs.size())
        return;
      if (control && control->cancelled)
        return;
      auto &j = jobs[i];
      Settings jobSettings = settings;
      if (j.reverse) jobSettings.reverse = *j.reverse;
      Result r;
      try {
        if (!j.cache)
          throw Error("Job has no cache");
        auto t = loadTrace(*j.cache, j.victim, j.metric, jobSettings,
                           j.aggressor ? &*j.aggressor : nullptr, control, j.termination);
        r = analyze(t, j.metric, jobSettings, control);
      } catch (const Cancelled &) {
        return;
      } catch (const Error &e) {
        // A domain error belongs to this row. Keep its identifiers and direction
        // so reports can explain a missing result alongside successful jobs.
        r.metric = j.metric;
        r.status = "N/A";
        r.note = e.what();
        r.termination = j.termination;
        r.reflection = j.metric == Metric::TDR && jobSettings.tdrReflection;
        if(j.metric==Metric::TDR) {
          r.quality="UNSUITABLE";
          r.parameter=std::string(j.victim.differential()?"Sdd":"S")+(jobSettings.reverse?"22":"11");
        }
      }
      r.channel = j.victim.name;
      r.channelId = j.victim.id;
      r.group = j.victim.group;
      r.revision = j.revision;
      r.reverse = jobSettings.reverse;
      r.direction = metricDirection(j.metric, jobSettings.reverse);
      if (j.aggressor) {
        r.aggressor = j.aggressor->name;
        r.aggressorId = j.aggressor->id;
      }
      if (jobs.size() > 128) {
        // Retain an immediate preview under a shared ~32 MiB point budget.
        size_t buckets = std::clamp<size_t>((32 * 1024 * 1024 / jobs.size()) / (4 * sizeof(double)), 8, 128);
        auto indices = envelope(r.plotX, r.plotY, buckets, r.start, r.stop);
        std::vector<double> x, y;
        for (auto k : indices) { x.push_back(r.plotX[k]); y.push_back(r.plotY[k]); }
        r.plotComplete = r.plotComplete && indices.size() == r.plotX.size();
        r.plotX = std::move(x); r.plotY = std::move(y);
      }
      if (jobs.size() > 512) {
        r.heatX.clear();
        r.heatRaw.clear();
        r.heatMargin.clear();
      }
      out[i] = std::move(r);
      {
        std::lock_guard lock(progressMutex);
        ++done;
        if (control && control->progress && !control->cancelled)
          control->progress(double(done) / std::max<size_t>(1, jobs.size()),
                            "Analyzing " + std::to_string(done) + " / " +
                                std::to_string(jobs.size()));
      }
      if (settings.performance == 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
  };
  std::exception_ptr failure;
  std::mutex failureMutex;
  auto guarded = [&] {
    try {
      work();
    } catch (...) {
      std::lock_guard lock(failureMutex);
      if (!failure)
        failure = std::current_exception();
    }
  };
  // A supplied runner must join its workers before returning. They borrow
  // the batch state, and only then can we rethrow the first worker failure.
  if (runner)
    runner(threads, guarded);
  else {
    std::vector<JoiningThread> pool;
    for (size_t i = 0; i < threads; ++i)
      pool.emplace_back(guarded);
  }
  if (failure)
    std::rethrow_exception(failure);
  check(control);
  return out;
}
} // namespace si
