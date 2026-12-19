#include "si/core.hpp"
#include <chrono>
#include <charconv>
#include <string_view>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <system_error>
#include <cerrno>
#ifndef _WIN32
#include <sys/stat.h>
#endif
using namespace si;
namespace {
// Counts include the executable and command, plus an optional trailing argument.
bool validArgumentCount(std::string_view command, int count) {
  if (command == "inspect" || command == "benchmark") return count == 3 || count == 4;
  if (command == "trace") return count == 6 || count == 7;
  if (command == "channel") return count == 9 || count == 10;
  return false;
}

// Public CLI ports are one-based decimal integers. Only the channel
// command's optional endpoints may use 0 (internal sentinel -1).
int parsePort(std::string_view token, bool optional) {
  unsigned int value = 0;
  const auto parsed = std::from_chars(token.data(), token.data()+token.size(), value);
  if (token.empty() || parsed.ec != std::errc() || parsed.ptr != token.data()+token.size() ||
      value > static_cast<unsigned int>(std::numeric_limits<int>::max()) ||
      (!optional && value == 0))
    throw Error("Invalid CLI port: " + std::string(token));
  return value == 0 ? -1 : static_cast<int>(value)-1;
}
struct CommandCache {
  fs::path directory;
  CommandCache() {
    const auto base = fs::temp_directory_path();
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    for (int n = 0; n < 64; ++n) {
      auto candidate = base / ("SParamView-cli-session-" + std::to_string(nonce) + "-" + std::to_string(n));
#ifdef _WIN32
      std::error_code ec;
      if (fs::create_directory(candidate, ec)) {
        directory = std::move(candidate);
        return;
      }
      if (ec && ec != std::errc::file_exists)
        throw std::runtime_error("Cannot create private CLI cache");
#else
      // The cache contains source-derived engineering data. Create the
      // directory atomically with owner-only access; chmod-after-create would
      // leave a window in which another local account could read the cache.
      if (::mkdir(candidate.c_str(), 0700) == 0) {
        directory = std::move(candidate);
        return;
      }
      if (errno != EEXIST)
        throw std::runtime_error("Cannot create private CLI cache");
#endif
    }
    throw std::runtime_error("Cannot allocate unique CLI cache directory");
  }
  ~CommandCache() {
    if (!directory.empty()) {
      std::error_code ec;
      fs::remove_all(directory, ec);
    }
  }
};
}
int main(int argc, char **argv) {
  try {
    // Dispatch one operation per process. Help needs no source, and a bad
    // argument count must fail before we index command-specific arguments.
    if (argc == 1 || (argc == 2 && (std::string_view(argv[1]) == "--help" ||
                                    std::string_view(argv[1]) == "-h"))) {
      std::cout
          << "SParamView " << version
          << "\ninspect file.sNp [cache-dir]\ntrace file.sNp response-port "
             "stimulus-port output.csv [cache-dir]\nchannel file.sNp NearP "
             "NearN FarP FarN RL|IL|TDR output.csv [reference|resistor|split|open|short]\n"
          << "Ports are positive decimal integers; 0 means an absent optional channel endpoint.\n";
      return 0;
    }
    std::string command = argv[1];
    if (!validArgumentCount(command, argc)) throw Error("Invalid command/arguments");
    // Only commands with a cache argument can reuse a caller's directory.
    // Keep the private cache owner alive until all trace reads have finished.
    auto src = pathFromUtf8(argv[2]);
    std::unique_ptr<CommandCache> commandCache;
    fs::path dir;
    if ((command == "inspect" || command == "benchmark") && argc > 3)
      dir = pathFromUtf8(argv[3]);
    else if (command == "trace" && argc > 6)
      dir = pathFromUtf8(argv[6]);
    else {
      commandCache = std::make_unique<CommandCache>();
      dir = commandCache->directory;
    }
    auto cache = Cache::open(src, dir);
    auto &m = cache->meta();
    if (command == "inspect") {
      std::cout << "version=" << m.version << "\nports=" << m.ports
                << "\npoints=" << m.points
                << "\ncache_reused=" << cache->reused()
                << "\nsha256=" << m.sha256 << "\n";
      return 0;
    }
    if (command == "benchmark") {
      for (int count : {1, 32, 64}) {
        auto begin = std::chrono::steady_clock::now();
        std::vector<std::vector<Complex>> traces;
        for (int i = 0; i < count; ++i) {
          int j = i % int(m.ports);
          traces.push_back(cache->trace(
              {{(j + int(m.ports) / 2) % int(m.ports), 1}}, {{j, 1}}));
        }
        double ms = std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - begin)
                        .count();
        std::cout << count << "_trace_read_ms=" << ms << "\n";
      }
      return 0;
    }
    if (command == "trace" && argc >= 6) {
      int i = parsePort(argv[3], false), j = parsePort(argv[4], false);
      auto f = cache->frequencies();
      auto s = cache->trace({{i, 1}}, {{j, 1}});
      auto outputPath = pathFromUtf8(argv[5]);
      if (outputPath.extension() != ".csv")
        throw Error("Trace output must be a separate .csv file");
      writeTraceCsv(outputPath, f, s, {src});
      return 0;
    }
    if (command == "channel" && argc >= 9) {
      const auto outputPath = pathFromUtf8(argv[8]);
      if (outputPath.extension() != ".csv")
        throw Error("Channel output must be a separate .csv file");
      requireSafeOutput(outputPath, {src});
      Channel c;
      c.id = c.name = "Test";
      c.nearP = parsePort(argv[3], false);
      c.nearN = parsePort(argv[4], true);
      c.farP = parsePort(argv[5], true);
      c.farN = parsePort(argv[6], true);
      validateMapping({c}, m);
      std::string kind = argv[7];
      if (kind != "RL" && kind != "IL" && kind != "TDR")
        throw Error("CLI channel metric must be RL, IL or TDR");
      Metric metric = kind == "IL"    ? Metric::IL
                      : kind == "TDR" ? Metric::TDR
                                      : Metric::RL;
      Settings settings;
      Termination term=Termination::Reference;
      if(argc>9) {
        std::vector<std::string> names{"reference","resistor","split","open","short"};
        auto it=std::find(names.begin(),names.end(),argv[9]);
        if(it==names.end()||metric!=Metric::TDR)throw Error("Invalid TDR termination argument");
        term=Termination(it-names.begin());
      }
      settings.tdrStopSeconds=3e-9;
      auto t=loadTrace(*cache,c,metric,settings,nullptr,nullptr,term);
      auto r = analyze(t, metric, settings);
      if (r.quality == "UNSUITABLE" || r.plotX.empty())
        throw Error("Analysis has no usable result: " + r.note);
      exportRawCsv(outputPath, t, metric, settings, nullptr, {src});
      std::cout << std::setprecision(17) << "worst=" << r.worst
                << "\nworst_x=" << r.worstX << "\nquality=" << r.quality
                << "\nstatus=" << r.status << "\nreference=" << r.referenceOhm
                << "\n";
      return 0;
    }
    throw Error("Invalid command/arguments");
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
