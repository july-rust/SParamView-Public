#pragma once
#include "gui/theme_manager.hpp"
#include <QApplication>
#include <QElapsedTimer>
#include <QTemporaryFile>
#include <stdexcept>

namespace plot_test {
using namespace sparamview::theme;

// An empty entry selects the imported variant immediately after its Navy base.
inline auto cases(Id last) {
  return std::array<std::optional<Id>, 5>{Id::Graphite, Id::Navy, std::nullopt, Id::Forest, last};
}

// Exercise INI parsing, storage and live selection without persisting preferences.
// The randomized name prevents reuse of another test's identical stored copy.
inline Colors applyCase(QApplication &app, std::optional<Id> base) {
  if (base) {
    ThemeManager::apply(app, *base);
    return ThemeManager::colors(*base);
  }
  QTemporaryFile file;
  const QByteArray ini = QByteArray("[Theme]\nFormatVersion=1\nBase=Navy\nName=") +
      QUuid::createUuid().toByteArray() +
      "\n[Graph]\nCanvas=#211432\nReadout=#482966\nMissing=#544763\n"
      "[Text]\nPrimary=#FEEAD4\n[Result]\nNg=#FF5898\n"
      "[Trace]\nT01=#27FFBD\nT03=#FFCA57\nT04=#4FF1FB\nT12=#E297FF\n";
  if (!file.open() || file.write(ini) != ini.size())
    throw std::runtime_error("Cannot write custom graph fixture");
  file.close();
  QString error;
  ThemeStore store;
  const auto user = store.importIni(file.fileName(), error);
  if (!user) throw std::runtime_error("Custom graph import failed");
  const auto automated = app.property("sparamview.automated");
  app.setProperty("sparamview.automated", true);
  const bool selected = ThemeManager::selectUser(user->id, error);
  app.setProperty("sparamview.automated", automated);
  const auto &colors = user->definition.colors;
  if (!store.remove(user->id, error) || !selected || ThemeManager::currentUser() != user->id ||
      colors.canvas != QColor("#211432") || colors.trace(0) != QColor("#27ffbd") ||
      ThemeManager::activeColors() != colors)
    throw std::runtime_error("Custom graph palette selection or cleanup failed");
  return colors;
}
} // namespace plot_test
