#pragma once
#include "core_internal.hpp"

namespace si {
void atomicReplace(const fs::path &tmp, const fs::path &dest,
                   bool preserveOpenCache = false, bool retryExportSharing = false);

// A private, exclusively created staging directory on the destination
// filesystem. Never use a caller-owned fixed <destination>.tmp pathname.
class ExportTransaction {
  fs::path directory_, staged_, destination_;
  ProtectedPaths protected_;
public:
  explicit ExportTransaction(const fs::path &destination,
                             const ProtectedPaths &protectedPaths = {})
      : destination_(fs::absolute(destination)), protected_(protectedPaths) {
    requireSafeOutput(destination_, protected_);
    const auto parent = destination_.parent_path().empty()
                            ? fs::path(".") : destination_.parent_path();
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    for (int i = 0; i < 128; ++i) {
      const auto candidate = parent / (".sparamview-export-" +
          std::to_string(nonce) + "-" + std::to_string(i));
#ifdef _WIN32
      std::error_code ec;
      const bool created = fs::create_directory(candidate, ec);
      if (!created && ec && ec != std::errc::file_exists)
        throw Error("Cannot create private CSV staging directory: " + ec.message());
#else
      const bool created = ::mkdir(candidate.c_str(), 0700) == 0;
      if (!created && errno != EEXIST)
        throw Error("Cannot create private CSV staging directory");
#endif
      if (created) {
        directory_ = candidate;
        try {
          staged_ = directory_ / "data.csv";
        } catch (...) {
          std::error_code ec;
          fs::remove(directory_, ec);
          throw;
        }
        return;
      }
    }
    throw Error("Cannot allocate unique CSV staging directory");
  }
  ExportTransaction(const ExportTransaction &) = delete;
  ExportTransaction &operator=(const ExportTransaction &) = delete;
  ~ExportTransaction() {
    std::error_code ec;
    fs::remove(staged_, ec);
    fs::remove(directory_, ec);
  }
  const fs::path &path() const { return staged_; }
  void commit() {
    requireSafeOutput(destination_, protected_);
    [[maybe_unused]] const auto status = fs::symlink_status(destination_);
#ifndef _WIN32
    // Retain access permissions when replacing an existing regular CSV.
    if (fs::is_regular_file(status)) {
      constexpr auto access = fs::perms::owner_all | fs::perms::group_all |
                              fs::perms::others_all;
      fs::permissions(staged_, status.permissions() & access);
    }
#endif
    // No remove/truncate of destination and no non-atomic copy fallback.
    atomicReplace(staged_, destination_, false, true);
  }
};
} // namespace si
