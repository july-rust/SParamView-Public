#pragma once
#include <filesystem>
#include <random>
#include <stdexcept>
#include <string>
// Declare before cache owners, so Windows handles close before file cleanup.
struct TestDirectoryCleanup {
  std::filesystem::path path;
  ~TestDirectoryCleanup(){std::error_code ec;std::filesystem::remove_all(path,ec);}
};

// A caller supplies a parent, not a directory owned by the test.
// Atomically create a new child before writing any fixture. Never remove
// the parent or reuse an existing child, even after a failed prior run.
// This is for ordinary local/CI scratch paths, not adversarial directories.
class OwnedTestDirectory {
  std::filesystem::path path_;
public:
  explicit OwnedTestDirectory(const std::filesystem::path &parent) {
    namespace fs = std::filesystem;
    const auto base = fs::absolute(parent);
    fs::create_directories(base);
    std::random_device random;
    for (int attempt = 0; attempt < 128; ++attempt) {
      auto candidate = base / ("sparamview-test-" + std::to_string(random()) +
                               "-" + std::to_string(random()));
      if (fs::create_directory(candidate)) {
        path_.swap(candidate);
        return;
      }
    }
    throw std::runtime_error("Could not allocate an owned test directory");
  }
  OwnedTestDirectory(const OwnedTestDirectory &) = delete;
  OwnedTestDirectory &operator=(const OwnedTestDirectory &) = delete;
  ~OwnedTestDirectory() {
    std::error_code ec;
    if (!path_.empty()) std::filesystem::remove_all(path_, ec);
  }
  const std::filesystem::path &path() const noexcept { return path_; }
};
