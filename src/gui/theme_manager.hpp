#pragma once

#include <QByteArray>
#include <QColor>
#include <QUuid>
#include <QStringList>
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

  bool operator==(const Colors &) const = default;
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

struct Definition {
  QString name;
  Colors colors;
};

// User-owned copies only. A stable UUID survives display-name and color edits.
struct StoredTheme {
  QUuid id;
  Definition definition;
};

class ThemeStore final {
public:
  ThemeStore();
  explicit ThemeStore(const QString &directory);
  [[nodiscard]] QString directory() const { return root_; }
  [[nodiscard]] QList<StoredTheme> list(QStringList &errors) const;
  [[nodiscard]] std::optional<Definition> load(const QUuid &id, QString &error) const;
  [[nodiscard]] std::optional<StoredTheme> importIni(const QString &source, QString &error) const;
  [[nodiscard]] bool exportIni(const QUuid &id, const QString &destination, QString &error) const;
  [[nodiscard]] static bool exportBuiltin(Id id, const QString &destination, QString &error);
  [[nodiscard]] bool remove(const QUuid &id, QString &error) const;

private:
  QString root_;
  [[nodiscard]] QString pathFor(const QUuid &id, QString &error) const;
};

class ThemeManager final {
public:
  ThemeManager() = delete;
  [[nodiscard]] static Colors colors(Id id = Id::Light);
  // Pure import: a failed read never mutates the active theme or settings.
  [[nodiscard]] static std::optional<Definition> parseIni(const QByteArray &bytes, QString &error);
  [[nodiscard]] static std::optional<Definition> loadIni(const QString &path, QString &error);
  [[nodiscard]] static QPalette palette(const Colors &colors);
  [[nodiscard]] static QString styleSheet(const Colors &colors);
  // GUI thread only. Application initialization is separate from style changes.
  [[nodiscard]] static Id saved();
  [[nodiscard]] static Id current();
  [[nodiscard]] static Colors activeColors();
  [[nodiscard]] static QUuid currentUser();
  static bool selectUser(const QUuid &id, QString &error);
  static void restore(QApplication &app);
  // Empty selects the original report palette, even on a Light screen.
  [[nodiscard]] static std::optional<Colors> pngColors();
  static void initialize(QApplication &app, Id id, const std::optional<StoredTheme> &user = {});
  static void installMenu(QMenu &view);
  static void apply(QApplication &app, Id id);
};
} // namespace sparamview::theme
