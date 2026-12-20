#pragma once
#include "si/exact_value.hpp"
#include "si/core.hpp"
#include "atomic_output.hpp"
#include <array>
#include <bit>
#include <charconv>
#include <chrono>
#include <cerrno>
#ifdef __APPLE__
#include <locale.h>
#include <stdlib.h>
#endif
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <list>
#include <deque>
#include <map>
#include <mutex>
#include <numeric>
#include <regex>
#include <set>
#include <sstream>
#include <string_view>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef near
#undef far
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

// Private declarations shared by the core translation units.
namespace si {
inline constexpr double pi = 3.1415926535897932384626433832795;
void check(Control *c);
std::string trim(std::string s);
std::string lower(std::string s);
std::vector<std::string> words(const std::string &s);
uint64_t positiveInteger(const std::string &s);
uint64_t hashBytes(const void *p, size_t n, uint64_t h = 14695981039346656037ULL);
std::vector<std::pair<int, double>> endpoint(const Channel &c, bool far);
void terminateTrace(Trace &t,const Cache &cache,const Channel &ch,const Settings &set,Termination term,Control *control);
void validateTraceInput(const std::vector<double> &x, const std::vector<Complex> &s);
double severity(Metric metric, double value, double target);
uint64_t fingerprint(const fs::path &path);
} // namespace si
