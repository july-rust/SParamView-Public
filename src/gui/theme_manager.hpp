#pragma once

#include <QColor>
#include <QPalette>
#include <QString>
#include <array>
#include <optional>
#include <cstddef>

class QApplication;
class QMenu;

namespace sparamview::theme {
enum class Id { Light, Graphite, Navy, Forest };

// Copy into a render request. No widget, application palette or settings lookup.
struct Colors {
  Id id;
  QColor window, base, alt, hover;
  QColor ink, muted, edge, divider;
  QColor accent, onAccent, ngRow, ok, ng, warning;
  QColor canvas, grid, readout, missing;
  std::array<QColor, 12> traces;

  [[nodiscard]] QColor trace(std::size_t logicalIndex) const {
    return traces[logicalIndex % traces.size()];
  }
  [[nodiscard]] QColor readoutText() const {
    return id == Id::Light ? onAccent : ink;
  }
  [[nodiscard]] QColor readoutBorder() const {
    return id == Id::Light ? QColor(0x79, 0x94, 0xaa) : edge;
  }
};

class ThemeManager final {
public:
  ThemeManager() = delete;
  [[nodiscard]] static Colors colors(Id id = Id::Light);
  [[nodiscard]] static QPalette palette(const Colors &colors);
  [[nodiscard]] static QString styleSheet(const Colors &colors);
  // GUI thread only. Application initialization is separate from style changes.
  [[nodiscard]] static Id saved();
  [[nodiscard]] static Id current();
  // Empty selects the original report palette, even on a Light screen.
  [[nodiscard]] static std::optional<Colors> pngColors();
  static void initialize(QApplication &app, Id id);
  static void installMenu(QMenu &view);
  static void apply(QApplication &app, Id id);
};
} // namespace sparamview::theme
