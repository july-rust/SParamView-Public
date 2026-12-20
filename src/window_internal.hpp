#pragma once
#include "si/exact_value.hpp"
#include "app.hpp"
#include "gui/mapping_timing_03217a.hpp"
#include <cmath>
#include <map>
#include <set>
#include <regex>
#include "si/mapping_policy.hpp"
#include "si/direction_policy.hpp"
#include <QCryptographicHash>
#include "ui_language.hpp"

// Compiler target macros describe this executable, not the host OS.
inline constexpr const char *architectureName() {
#if defined(_M_ARM64) || defined(__aarch64__)
  return "ARM64";
#elif defined(_M_X64) || defined(__x86_64__)
  return "x64";
#elif defined(_M_IX86) || defined(__i386__)
  return "x86";
#elif defined(_M_ARM) || defined(__arm__)
  return "ARM";
#else
  return "Unknown";
#endif
}

bool differentialTdrResult(const si::Result &r);
bool hasDifferentialChannels(const std::vector<si::Channel> &channels);
QString signalTypeForChannels(const std::vector<si::Channel> &channels);
std::vector<std::string> tdrViewIdentity(const std::vector<si::Result> &results);
bool mixedModeConfirmsDifferentialPairs(const si::Metadata &m, const std::vector<si::Channel> &channels);
bool sameAnalysisContext(const si::Settings &a, const si::Settings &b);
QPushButton *button(QString text, QLayout *l, std::function<void()> fn);
QString withExtension(QString path, QString ext);
void detectRevision(Revision &r);
