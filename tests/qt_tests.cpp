#include "app.hpp"
#include "gui/theme_manager.hpp"
#include "custom_plot_theme.hpp"
#include <QImage>
#include <QTemporaryFile>
#include <QTemporaryDir>
#include <QDir>
#include <QMenu>
#include <QToolTip>
#include <QToolButton>
#include <QFileDialog>
#include <QPainter>
#include "temp_directory.hpp"
#include <QImageReader>
#include <condition_variable>
#include <fstream>
#include <iostream>
#include <mutex>
#include <set>
static int checks = 0;
static void expect(bool ok, const char *message) {
  ++checks;
  if (!ok)
    throw std::runtime_error(message);
}
// Count opaque theme pixels without depending on platform font metrics.
static int themePixels(const QImage &image, const QColor &color) {
  int count = 0;
  for (int y = 0; y < image.height(); ++y)
    for (int x = 0; x < image.width(); ++x)
      if (image.pixel(x, y) == color.rgba()) ++count;
  return count;
}

// Render at 2x so even a 1.7 px line has opaque interior pixels.
static QImage plotRaster(const PlotSnapshot &snapshot,
                              const sparamview::theme::Colors &colors) {
  QImage image(2400, 1556, QImage::Format_RGB32);
  QPainter painter(&image);
  painter.scale(2, 2);
  paintGraph(painter, QRectF(0, 0, 1200, 778), snapshot, true, &colors);
  painter.end();
  return image;
}

// Verify electrical display conventions separately from the analysis engine.
static void testTdrHeatThemes(QApplication &app) {
  using namespace sparamview::theme;
  // Center time zero and 50 Ω in the viewport. The ±10% boundaries
  // then lie exactly one quarter of the plot height from each edge.
  PlotSnapshot tdr;
  tdr.metric = si::Metric::TDR;
  tdr.settings.tdrLimitEnabled = true;
  tdr.settings.tolerancePercent = 10;
  tdr.viewStart = -1e-9;
  tdr.viewStop = 1e-9;
  tdr.viewBottom = 40;
  tdr.viewTop = 60;
  si::Result trace;
  trace.metric = tdr.metric;
  trace.start = 0;
  trace.stop = 1e-9;
  trace.targetOhm = 50;
  trace.plotX = {0, 1e-9};
  trace.plotY = {50, 50};
  tdr.curves = {trace};
  // Leave limits enabled to test that ρ suppresses the impedance band.
  auto rho = tdr;
  rho.settings.tdrReflection = true;
  rho.viewBottom = -1;
  rho.viewTop = 1;
  rho.curves.front().plotY = {0, 0};
  auto unavailable = tdr;
  unavailable.curves.front().quality = "UNSUITABLE";
  unavailable.curves.front().plotX.clear();
  unavailable.curves.front().plotY.clear();

  PlotWidget heat;
  heat.resize(1200, 778);
  auto &s = heat.snapshot;
  s.heatmap = s.margin = true;
  si::Result row;
  row.start = 0;
  row.stop = 4e9;
  row.channel = "A";
  row.heatMargin = {-1, 0, 10, si::NaN};
  row.heatRaw = {-20, -10, 0, si::NaN};
  s.curves = {row};
  QString cursor;
  heat.cursorChanged = [&](const QString &text) { cursor = text; };
  heat.show();
  app.processEvents();
  const auto report = graphImage(s, QSize(1200, 700));
  const auto wave = graphImage(tdr, QSize(1200, 700));
  for (auto base : plot_test::cases(Id::Light)) {
    const auto colors = plot_test::applyCase(app, base);
    app.processEvents();
    expect(graphImage(tdr, wave.size(), &colors).pixelColor(3,3)==colors.canvas &&
           graphImage(s, report.size(), &colors).pixelColor(3,3)==colors.canvas,
           "TDR and heatmap PNG use the captured theme");
    const auto image = plotRaster(tdr, colors);
    const auto box = graphArea(QRectF(0, 0, 1200, 778), tdr);
    // Use narrow strips inside the doubled plot, excluding tick labels
    // and the legend so their colors cannot satisfy waveform assertions.
    auto band = [&](double fraction) {
      return QRect(200, qRound(2 * (box.top() + fraction * box.height())) - 4, 1700, 8);
    };
    expect(image.pixelColor(3, 3) == colors.canvas &&
           themePixels(image.copy(band(.5)), colors.trace(0)) > 300 &&
           themePixels(image.copy(QRect(qRound(2 * box.center().x()) - 3, 270, 6, 1000)), colors.muted) > 100,
           "TDR canvas, 50 ohm waveform and time zero");
    expect(themePixels(image.copy(band(.25)), colors.ng) > 100 &&
           themePixels(image.copy(band(.75)), colors.ng) > 100,
           "55 and 45 ohm tolerance lines");
    const auto reflection = plotRaster(rho, colors);
    expect(themePixels(reflection.copy(band(.5)), colors.trace(0)) > 300 &&
           themePixels(reflection.copy(band(.25)), colors.ng) == 0 &&
           themePixels(reflection.copy(band(.75)), colors.ng) == 0,
           "Reflection coefficient omits impedance limits");
    expect(themePixels(plotRaster(unavailable, colors), colors.warning) > 10,
           "Unsuitable TDR uses warning text");

    const auto cells = plotRaster(s, colors);
    // Four bins span 2166 raster pixels. The 80 px patches are inset
    // from the borders and cover multiple repeats of each hatch pattern.
    auto sample = [](const QImage &raster, int bin) {
      return raster.copy(300 + 540 * bin, 400, 80, 80);
    };
    expect(themePixels(sample(cells, 0), colors.ng) > 100 &&
           themePixels(sample(cells, 0), colors.canvas) > 100 &&
           themePixels(sample(cells, 3), colors.missing) > 100 &&
           themePixels(sample(cells, 3), colors.muted) > 100,
           "Negative margin and missing bins have distinct patterned fills");
    expect(sample(cells, 1).pixelColor(0, 0).green() == 153 &&
           sample(cells, 2).pixelColor(0, 0).green() >= 229,
           "Zero is passing and green increases with margin");
    auto raw = s;
    raw.margin = false;
    const auto rl = plotRaster(raw, colors);
    raw.metric = si::Metric::IL;
    const auto il = plotRaster(raw, colors);
    expect(sample(rl, 0).pixelColor(0, 0).green() > sample(rl, 2).pixelColor(0, 0).green() &&
           sample(rl, 0) == sample(il, 2) && sample(rl, 2) == sample(il, 0),
           "IL reverses the RL color scale");
    expect(heat.grab().toImage().pixelColor(3, 3) == colors.canvas,
           "Live heatmap follows theme");
    // Moving across the four bin centers should update only the overlay.
    const auto count = heat.graphRenderCount();
    const auto area = graphArea(heat.rect(), s);
    int bin = 0;
    for (const auto *expected : {"-1.000 dB  NG", "0.000 dB  OK", "+10.000 dB  OK", "N/A"}) {
      const QPointF pos(area.left() + (bin++ + .5) * area.width() / 4, area.center().y());
      QMouseEvent move(QEvent::MouseMove, pos, pos, Qt::NoButton, Qt::NoButton, Qt::NoModifier);
      QApplication::sendEvent(&heat, &move);
      expect(cursor.contains(expected), "Heatmap margin sign, unit and missing readout");
    }
    heat.repaint();
    expect(heat.graphRenderCount() == count, "Heatmap hover reuses its layer");
    expect(report == graphImage(s, QSize(1200, 700)) && wave == graphImage(tdr, QSize(1200, 700)),
           "Default heatmap and TDR reports stay unchanged across themes");
  }
}

// Exercise real cursor events and a cached plot across live theme changes.
static void testInteractionThemes(QApplication &app) {
  using namespace sparamview::theme;
  PlotWidget plot;
  plot.resize(1200, 778);
  plot.setBoxZoom(true);
  auto &s = plot.snapshot;
  s.metric = si::Metric::RL;
  s.settings.rl = {true, -10, {}};
  s.viewBottom = -30;
  s.viewTop = 0;
  si::Result curve;
  curve.channelId = curve.channel = "A";
  curve.start = 1e9;
  curve.stop = 3e9;
  curve.plotX = {1e9, 2e9, 3e9};
  curve.plotY = {-20, -10, -20};
  curve.peaks = {{2e9, -10, true}, {2.5e9, -15, false, true}};
  s.curves.push_back(curve);
  s.highlightChannelIds.insert("A");
  plot.show();
  app.processEvents();
  const auto box = graphArea(plot.rect(), s);
  const QPointF pos(box.left() + box.width() / 4, box.center().y());
  auto *label = plot.findChild<QLabel *>(QStringLiteral("plotReadout"));
  const auto report = graphImage(s, QSize(1200, 700));
  for (auto base : plot_test::cases(Id::Light)) {
    const auto colors = plot_test::applyCase(app, base);
    app.processEvents();
    const auto image = plotRaster(s, colors);
    const int y = qRound(2 * (box.top() + box.height() / 3));
    expect(image.pixelColor(qRound(2 * box.center().x()), y) == colors.trace(0) &&
           image.pixelColor(qRound(2 * (box.right() - box.width() / 4)),
                            qRound(2 * box.center().y())) == colors.canvas &&
           themePixels(image, colors.readout) > 100,
           "Global fill, hollow manual peak and opaque marker labels");
    expect(graphImage(s, QSize(1200, 700)) == report, "Stable default peak output");
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(&plot, &leave);
    const auto before = plot.grab().toImage();
    const auto dpr = before.devicePixelRatio();
    const auto region = [dpr](QPointF origin, QSizeF size) {
      return QRectF(origin * dpr, size * dpr).toAlignedRect();
    };
    const auto count = plot.graphRenderCount();
    QMouseEvent move(QEvent::MouseMove, pos, pos, Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(&plot, &move);
    const auto guide = region(pos - QPointF(2, 150), QSizeF(5, 120));
    expect(themePixels(plot.grab().toImage().copy(guide), colors.ink) > 10,
           "Cursor guide uses the active ink");
    expect(label && !label->isHidden() && label->text().contains("1.5 GHz") &&
           label->text().contains("-15.000 dB") && label->text().contains("Margin 5.000 dB"),
           "Theme changes preserve cursor coordinates, units and margin");
    expect(themePixels(label->grab().toImage(), colors.readout) > 100 &&
           label->palette().windowText().color() == colors.readoutText(),
           "Live readout background and text");
    QMouseEvent press(QEvent::MouseButtonPress, pos, pos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&plot, &press);
    const auto end = pos + QPointF(180, 100);
    QMouseEvent drag(QEvent::MouseMove, end, end, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&plot, &drag);
    const auto selection = plot.grab().toImage();
    expect(label->isHidden() && themePixels(selection, colors.accent) > 50 &&
           plot.graphRenderCount() == count, "Uncached drag outline over cached plot");
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(&plot, &escape);
    const auto interior = region(pos + QPointF(5, 5), QSizeF(170, 90));
    expect(before.copy(interior) == selection.copy(interior), "Drag preserves underlying pixels");
  }
}

// Fourteen rows include a reverse pair and a thirteenth logical channel.
static void testFrequencyThemes(QApplication &app) {
  using namespace sparamview::theme;
  PlotWidget widget;
  QMenu view;
  ThemeManager::installMenu(view);
  auto *png = view.findChild<QAction *>("pngFollowScreen");
  expect(png && !png->isChecked() && !ThemeManager::pngColors(), "PNG defaults to report colors");
  widget.resize(1200, 778);
  auto &s = widget.snapshot;
  s.viewBottom = -616;
  s.viewTop = 0;
  s.bothDirections = true;
  for (int row = 0; row < 14; ++row) {
    si::Result curve;
    curve.channelId = std::to_string(std::max(0, row - 1));
    curve.channel = curve.channelId;
    curve.reverse = row == 1;
    curve.start = 0;
    curve.stop = 1e9;
    curve.plotX = {curve.start, curve.stop};
    curve.worst = -22 - 44 * row;
    curve.plotY = {curve.worst, curve.worst};
    s.curves.push_back(curve);
  }
  const auto [lo, hi] = graphXRange(s);
  expect(std::abs(lo) < 1e-6 && std::abs(hi - 1e9) < 1e-6,
         "Frequency test must span the full 0 to 1 GHz data range");
  s.settings.rl = s.settings.il = {true, -44, {}};
  s.settings.next = s.settings.fext = {true, 0, {{0, -44}, {1e9, -44}}};
  // Hidden grabs can deliver a synthetic resize and invalidate the layer.
  widget.show();
  app.processEvents();
  const auto report = graphImage(s, QSize(1200, 700));
  for (auto base : plot_test::cases(Id::Light)) {
    QElapsedTimer transition;
    transition.start();
    const auto colors = plot_test::applyCase(app, base);
    app.processEvents();
    const auto live = widget.grab().toImage();
    expect(live.pixelColor(3, 3) == colors.canvas, "Refresh cached frequency canvas");
    if (!base) {
      const auto elapsed = transition.elapsed();
      std::cout << "041_04 INI to frequency frame (ms) " << elapsed << std::endl;
      expect(elapsed < 2000, "Custom frequency transition stalled");
    }
    const auto count = widget.graphRenderCount();
    widget.repaint();
    expect(count == widget.graphRenderCount(), "Reuse unchanged frequency layer");
    png->trigger();
    const auto frozen = ThemeManager::pngColors();
    expect(frozen && *frozen == colors, "PNG option captures the selected screen theme");
    png->trigger();
    expect(!ThemeManager::pngColors() && graphImage(s, report.size()) == report, "Stable default report palette");
    for (auto metric : {si::Metric::RL, si::Metric::IL, si::Metric::NEXT, si::Metric::FEXT}) {
      auto sample = s;
      sample.metric = metric;
      for (auto &curve : sample.curves) curve.metric = metric;
      const auto output = graphImage(sample, report.size(), &*frozen);
      expect(output.pixelColor(3,3)==colors.canvas && output!=graphImage(sample,report.size()),
             "Explicit PNG palette remains distinct from report colors including Light");
      const auto image = plotRaster(sample, colors);
      expect(themePixels(image.copy(200, 286, 1600, 4), colors.ng) > 100,
             "Constant and mask limits use the NG color");
      for (int row = 0; row < 14; ++row) {
        const auto expected = colors.trace(std::max(0, row - 1));
        const auto line = image.copy(200, 243 + 88 * row, 1600, 2);
        const auto key = image.copy(1986, 215 + 88 * row, 30, 2);
        // Measure the opaque center of each stroke, excluding antialiased edges.
        const int tracePixels = themePixels(line, expected);
        const int legendPixels = themePixels(key, expected);
        if (row < 2)
          std::cout << "Trace row " << row << " center pixels " << tracePixels
                    << " legend " << legendPixels << "\n";
        if (row == 1) {
          expect(tracePixels > 800 && tracePixels < 2900,
                 "Reverse trace has colored dashes separated by gaps");
          expect(legendPixels > 12 && legendPixels < 54,
                 "Reverse legend has colored dashes separated by gaps");
        } else {
          expect(tracePixels >= 3100 && legendPixels >= 58,
                 "Forward trace and legend are solid in the same logical color");
        }
      }
      sample.curves[2].aggressorId = "source";
      sample.highlightChannelIds.insert("source");
      const auto focus = plotRaster(sample, colors);
      expect(focus.pixelColor(300, 420) == colors.trace(1) &&
             focus.pixelColor(300, 244) != colors.trace(0) &&
             focus.pixelColor(1990, 216) != colors.trace(0),
             "Aggressor focus dims the other trace and legend");
    }
  }
}

// Exercise both indicator consumers while retaining the same live widgets.
static void testIndicators(const sparamview::theme::Colors &colors,
                           QCheckBox &box, QListWidget &list) {
  auto *item = list.item(0);
  for (bool enabled : {true, false}) {
    box.setEnabled(enabled);
    list.setEnabled(enabled);
    QImage previousBox, previousRow;
    for (auto state : {Qt::Checked, Qt::PartiallyChecked, Qt::Unchecked}) {
      box.setCheckState(state);
      item->setCheckState(state);
      QApplication::processEvents();
      const auto mark = box.grab().toImage();
      const auto row = list.viewport()->grab(list.visualItemRect(item)).toImage();
      expect(!mark.isNull() && !row.isNull() && mark != previousBox && row != previousRow,
             "Checkbox and channel list must distinguish check, dash and empty");
      if (colors.id != sparamview::theme::Id::Light) {
        const auto &expected = state == Qt::Unchecked ? colors.edge
                             : enabled ? colors.accent : colors.muted;
        expect(themePixels(mark, expected) >= 4 && themePixels(row, expected) >= 4,
               "Checkbox and channel indicator theme pixels");
      }
      previousBox = mark;
      previousRow = row;
    }
  }
}

// Check icon variants after switching themes with the file picker open.
static void testCommonControls(QApplication &app) {
  using namespace sparamview::theme;
  QFileDialog dialog;
  QCheckBox box;
  box.setTristate();
  QListWidget list;
  list.addItem(QStringLiteral("Channel"));
  list.setFocusPolicy(Qt::NoFocus);
  list.show();
  box.show();
  dialog.show();
  for (auto id : {Id::Graphite, Id::Navy, Id::Forest, Id::Light}) {
    ThemeManager::apply(app, id);
    QApplication::processEvents();
    const auto colors = ThemeManager::colors(id);
    const auto tip = QToolTip::palette();
    expect(tip.color(QPalette::Inactive, QPalette::ToolTipBase) == colors.base &&
           tip.color(QPalette::Inactive, QPalette::ToolTipText) == colors.ink,
           "Tooltip palette follows the theme");
    for (const auto *name : {"backButton","forwardButton","toParentButton",
                             "newFolderButton","listModeButton","detailModeButton"}) {
      auto *button = dialog.findChild<QToolButton *>(QString::fromLatin1(name));
      expect(button && button->iconSize() == QSize(24,24), "Navigation button geometry");
      const auto icon = button->icon();
      for (int ratio : {1,2,3}) {
        const auto pixels = [&](QIcon::Mode mode, QIcon::State state, const QColor &ink) {
          const auto image = icon.pixmap(QSize(24,24), ratio, mode, state).toImage();
          return image.width() == 24 * ratio && themePixels(image, ink) > 4;
        };
        expect(pixels(QIcon::Normal, QIcon::Off, colors.ink) &&
               pixels(QIcon::Normal, QIcon::On, colors.onAccent) &&
               pixels(QIcon::Disabled, QIcon::Off, colors.muted) &&
               pixels(QIcon::Disabled, QIcon::On, colors.muted), "Navigation icon colors");
      }
    }
    testIndicators(colors, box, list);
  }
}

// Use a disposable store, never the signed-in user's settings or files.
static void testThemeStore() {
  using namespace sparamview::theme;
  QTemporaryDir dir;
  expect(dir.isValid(), "Temporary store");
  const auto root = dir.filePath("Themes");
  const ThemeStore store(root);
  QString error;
  QStringList errors;
  expect(store.list(errors).isEmpty() && errors.isEmpty() && !QFileInfo::exists(root),
         "Listing does not create the store");
  const auto source = dir.filePath("original.ini");
  QFile file(source);
  const QByteArray bytes = QByteArray::fromHex("efbbbf") +
      "; preserve\r\n[Theme]\r\nFormatVersion=1\r\nName=../Sample\r\nBase=Navy\r\n";
  expect(file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size(), "Theme fixture");
  file.close();
  const auto first = store.importIni(source, error);
  expect(first && !first->id.isNull() && first->definition.name == "../Sample", "Opaque ID");
  const auto again = store.importIni(source, error);
  expect(again && again->id == first->id && store.list(errors).size() == 1, "Duplicate import");
  expect(file.open(QIODevice::Append) && file.write("[Graph]\nGrid=#123456\n") > 0, "Edit fixture");
  file.close();
  const auto second = store.importIni(source, error);
  expect(second && second->id != first->id && store.list(errors).size() == 2, "Same name retained");
  expect(file.remove(), "Remove external source");
  const ThemeStore reopened(root);
  const auto restored = reopened.load(first->id, error);
  expect(restored && restored->colors == ThemeManager::colors(Id::Navy), "Independent copy");
  const auto output = dir.filePath("saved.ini");
  expect(reopened.exportIni(first->id, output, error) &&
         !store.exportIni(second->id, output, error) && !error.isEmpty(), "No overwrite");
  QFile saved(output);
  expect(saved.open(QIODevice::ReadOnly) && saved.readAll() == bytes, "Lossless export");
  saved.close();
  expect(!store.exportIni(first->id, dir.filePath("missing/out.ini"), error) &&
         !error.isEmpty() && !store.exportIni(first->id, dir.filePath("wrong.txt"), error),
         "Reject missing directory and wrong suffix");
  expect(!ThemeStore(QString{}).importIni(output, error) && !error.isEmpty(),
         "Empty store cannot fall back to the working directory");
  int index = 0;
  for (const auto id : {Id::Light, Id::Graphite, Id::Navy, Id::Forest}) {
    const auto path = dir.filePath(QStringLiteral("base%1.ini").arg(++index));
    expect(ThemeStore::exportBuiltin(id, path, error), "Export embedded theme");
    const auto base = ThemeManager::loadIni(path, error);
    expect(base && base->colors == ThemeManager::colors(id), "Exported palette");
  }
  QFile bad(QDir(root).filePath(first->id.toString(QUuid::WithoutBraces) + ".ini"));
  expect(bad.open(QIODevice::WriteOnly) && bad.write("invalid") > 0, "Corrupt local file");
  bad.close();
  const auto remaining = reopened.list(errors);
  expect(errors.size() == 1 && remaining.size() == 1 && remaining.front().id == second->id,
         "Bad file isolated");
  expect(!store.importIni(bad.fileName(), error) && !store.exportIni(first->id, source, error) &&
         !QFileInfo::exists(source), "Reject invalid import and export");
  expect(!store.remove(QUuid{}, error) && store.remove(first->id, error) &&
         !store.remove(first->id, error) && store.remove(second->id, error) &&
         store.list(errors).isEmpty() && errors.isEmpty() && QFileInfo::exists(output),
         "Only managed copies removed");
  expect(!ThemeStore(output).importIni(output, error) && !error.isEmpty(), "Unusable directory");
}

// Verify packaged templates against the original palette, including every trace.
static void testThemeIni() {
  using namespace sparamview::theme;
  const auto before = ThemeManager::current();
  QString error;
  const struct { Id id; const char *name; } cases[] = {
      {Id::Light, "Light"}, {Id::Graphite, "Graphite"},
      {Id::Navy, "Navy"}, {Id::Forest, "Forest"}};
  for (const auto &item : cases) {
    const auto name = QString::fromLatin1(item.name);
    const auto path = QStringLiteral(":/themes/%1.ini").arg(name);
    const auto parsed = ThemeManager::loadIni(path, error);
    expect(parsed && error.isEmpty() && parsed->name == name &&
           parsed->colors == ThemeManager::colors(item.id), "Embedded theme parity");
    QFile file(path);
    expect(file.open(QIODevice::ReadOnly) && file.readAll().count("=#") == 30,
           "All 30 color keys supplied");
  }
  const QByteArray header = "[Theme]\nFormatVersion=1\nName=Custom\nBase=Navy\n";
  const QByteArray patch = "[Window]\nHover = #123abc\n[Trace]\nT12=#456DEF\n";
  auto expected = ThemeManager::colors(Id::Navy);
  expected.hover = QColor(0x123abc);
  expected.traces.back() = QColor(0x456def);
  QTemporaryFile file;
  QByteArray body = header + patch;
  body.replace("\n", "\r\n");
  const QByteArray bytes = QByteArray::fromHex("efbbbf") + "; comment\r\n" + body;
  expect(file.open() && file.write(bytes) == bytes.size(), "External theme fixture");
  file.close();
  const auto custom = ThemeManager::loadIni(file.fileName(), error);
  expect(custom && custom->colors == expected &&
         ThemeManager::styleSheet(custom->colors).contains("#123abc"), "Sparse INI inheritance");
  const auto invalid = [&error](const QByteArray &data) {
    expect(!ThemeManager::parseIni(data, error) && !error.isEmpty(), "Invalid theme rejected");
  };
  invalid(QByteArray(header).replace("Version=1", "Version=2"));
  invalid(QByteArray(header).replace("Navy", "Other"));
  invalid(QByteArray(header).replace("Custom", ""));
  invalid(header + "Name=Again");
  invalid(header + "[Theme]");
  invalid(header + "[Unknown]");
  invalid(header + "[Trace]\nT13=#123456");
  invalid(header + "[Graph]\nGrid=#12345z");
  invalid(header + "[Text]\nPrimary=#fff");
  invalid(header + "[Graph]\nGrid=#112233; url(test)");
  invalid(header + QByteArray(1, '\0'));
  invalid(header + ";\xc3");
  invalid(header + QByteArray(65536, ' '));
  expect(!ThemeManager::loadIni(":/themes/missing.ini", error) && !error.isEmpty(),
         "Missing file rejected");
  expect(ThemeManager::parseIni(header, error).has_value() && error.isEmpty() &&
         ThemeManager::current() == before, "Theme import is isolated");
}

static void testThemeManager(QApplication &app) {
  using namespace sparamview::theme;
  expect(ThemeManager::colors().id == Id::Light &&
         ThemeManager::colors(static_cast<Id>(99)).id == Id::Light,
         "Default and unknown themes recover to Light");
  const auto render = [](const Colors &snapshot) {
    QImage image(13, 1, QImage::Format_RGB32);
    image.fill(snapshot.canvas);
    QPainter painter(&image);
    for (int i = 0; i < 12; ++i)
      painter.fillRect(i + 1, 0, 1, 1, snapshot.trace(i));
    painter.end();
    return image;
  };
  const auto frozen = ThemeManager::colors(Id::Navy);
  const auto reference = render(frozen);
  expect(reference.pixelColor(0, 0) == QColor("#101e30") &&
         reference.pixelColor(12, 0) == QColor("#b1dc93"), "Navy render endpoints");
  for (auto id : {Id::Graphite, Id::Navy, Id::Forest, Id::Light}) {
    const auto colors = ThemeManager::colors(id);
    ThemeManager::apply(app, id);
    const auto palette = app.palette();
    const auto sheet = app.styleSheet();
    expect(colors.id == id && !sheet.contains('@') && !sheet.contains("%1") &&
           sheet.contains(colors.hover.name()) && sheet.contains(colors.onAccent.name()) &&
           sheet.contains(colors.edge.name()), "Resolved common style");
    for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
      const bool disabled = group == QPalette::Disabled;
      expect(palette.color(group, QPalette::Button) == (disabled ? colors.alt : colors.base) &&
             palette.color(group, QPalette::Text) == (disabled ? colors.muted : colors.ink) &&
             palette.color(group, QPalette::Highlight) == colors.accent &&
             palette.color(group, QPalette::HighlightedText) == colors.onAccent,
             "Theme palette groups and selection pair");
    }
    const auto image = render(colors);
    expect(image.pixelColor(0, 0) == colors.canvas && colors.trace(12) == colors.trace(0),
           "Independent canvas and trace wrap");
    for (int i = 0; i < 12; ++i)
      expect(image.pixelColor(i + 1, 0) == colors.trace(i), "Rendered trace order");
    expect(render(frozen) == reference && (image == reference) == (id == Id::Navy) &&
           app.palette() == palette && app.styleSheet() == sheet,
           "Frozen render request independent of current application theme");
  }
}

int main(int argc, char **argv) {
  // Use a real QApplication for event delivery and offscreen rendering.
  // Check file contents after refused and cancelled writes so an error
  // alone cannot hide damage to a source or an earlier export.
  QApplication app(argc, argv);
  try {
    {
      QTemporaryDir temp;
      expect(temp.isValid(),"020 Qt temporary directory");
      const auto src=temp.filePath("source.s2p"), dst=temp.filePath("output.png");
      {QFile file(src);expect(file.open(QIODevice::WriteOnly) && file.write("synthetic original")==18,"020 original fixture");}
      const auto before=si::sha256File(fp(src));
      const si::ProtectedPaths sources{fp(src)};
      QImage image(8,8,QImage::Format_ARGB32);image.fill(Qt::red);
      bool refused=false;
      try {savePngFile(src,image,nullptr,sources);} catch(const std::exception &){refused=true;}
      expect(refused && si::sha256File(fp(src))==before,"020 Qt PNG must preserve source");
      savePngFile(dst,image,nullptr,sources);
      const auto previous=si::sha256File(fp(dst));
      {ProtectedSaveFile staged(dst,sources);
       expect(staged.open(QIODevice::WriteOnly) && staged.write("partial")==7,"020 staging");
       staged.cancelWriting();expect(!staged.commit(),"020 cancelled Qt commit");}
      expect(si::sha256File(fp(dst))==previous,"020 Qt cancellation must preserve old PNG");
      std::cout<<"020 Qt SHA-256 source="<<before<<" old-output="<<previous<<std::endl;
    }
    QtWorkerPool pool;
    QThread *first = nullptr, *second = nullptr;
    pool.run(1, [&] { first = QThread::currentThread(); });
    pool.run(1, [&] { second = QThread::currentThread(); });
    expect(first == second && first != app.thread(),
           "Worker reuse outside GUI");
    for (size_t count : {size_t(1), size_t(2), size_t(8), size_t(1)}) {
      std::mutex mutex;
      std::condition_variable gate;
      size_t arrivals = 0;
      std::set<QThread *> identities;
      pool.run(count, [&] {
        std::unique_lock lock(mutex);
        identities.insert(QThread::currentThread());
        ++arrivals;
        gate.notify_all();
        if (!gate.wait_for(lock, std::chrono::seconds(5),
                           [&] { return arrivals == count; }))
          throw std::runtime_error("Worker rendezvous timeout");
      });
      expect(arrivals == count && identities.size() == count,
             "Bounded concurrency and reduction after Maximum");
    }
    // Inject failures into the pool. Both workers must finish before the
    // exception escapes, and the same pool must accept the next job.
    std::atomic_int finished = 0;
    bool threw = false;
    try {
      pool.run(2, [&] {
        ++finished;
        throw std::runtime_error("expected failure");
      });
    } catch (const std::runtime_error &) {
      threw = true;
    }
    expect(threw && finished == 2, "Join before failure propagation");
    pool.run(1, [&] { ++finished; });
    expect(finished == 3, "Pool usable after failure");
    bool allocationFailure = false;
    try { pool.run(2, [] { throw std::bad_alloc(); }); }
    catch (const std::bad_alloc &) { allocationFailure = true; }
    expect(allocationFailure, "Worker bad_alloc propagates after join");
    pool.run(1, [&] { ++finished; });
    expect(finished == 4, "Pool reusable after injected bad_alloc");
    auto dir = si::fs::temp_directory_path() / "si_qt_tests";
    si::fs::create_directories(dir);
    TestDirectoryCleanup cleanup{dir};
    auto source = dir / "input.s2p";
    std::ofstream(source)
        << "# Hz S RI R 50\n1 .1 0 .8 0 .6 0 .2 0\n2 .1 0 .8 0 .6 0 .2 0\n";
    auto cache = si::Cache::open(source, dir / "cache");
    si::Channel channel;
    channel.id = channel.name = "data";
    channel.nearP = 0;
    channel.farP = 1;
    std::vector<si::Job> jobs(
        48, {cache, channel, std::nullopt, si::Metric::RL, "test"});
    si::WorkerRunner runner = [&](size_t n, const std::function<void()> &work) {
      pool.run(n, work);
    };
    si::Settings settings;
    si::Control cancel;
    cancel.progress = [&](double, const std::string &) {
      cancel.cancelled = true;
    };
    threw = false;
    try {
      si::runJobs(jobs, settings, &cancel, runner);
    } catch (const si::Cancelled &) {
      threw = true;
    }
    expect(threw, "Qt job cancellation");
    si::Control callbackFailure;
    callbackFailure.progress = [](double, const std::string &) {
      throw std::runtime_error("callback failure");
    };
    threw = false;
    try {
      si::runJobs(jobs, settings, &callbackFailure, runner);
    } catch (const std::runtime_error &) {
      threw = true;
    }
    expect(threw, "Progress exception safely propagates");
    for (int mode : {0, 1, 2}) {
      settings.performance = mode;
      auto results = si::runJobs(jobs, settings, nullptr, runner);
      expect(results.size() == jobs.size() &&
                 std::all_of(results.begin(), results.end(),
                             [](const auto &r) {
                               return std::abs(r.worst + 20) < 1e-12 &&
                                      r.direction == "Near -> Near";
                             }),
             "All modes preserve ordered numerical results");
    }
    // Count timer callbacks while analysis runs on another thread. A correct
    // numerical answer alone would miss a blocked GUI event loop.
    int heartbeats = 0;
    QTimer heartbeat;
    QObject::connect(&heartbeat, &QTimer::timeout, [&] { ++heartbeats; });
    heartbeat.start(1);
    QThreadPool coordinator;
    coordinator.setMaxThreadCount(1);
    settings.performance = 0;
    auto future = QtConcurrent::run(
        &coordinator, [&] { si::runJobs(jobs, settings, nullptr, runner); });
    QEventLoop loop;
    QFutureWatcher<void> watcher;
    QObject::connect(&watcher, &QFutureWatcher<void>::finished, &loop,
                     &QEventLoop::quit);
    watcher.setFuture(future);
    loop.exec();
    future.waitForFinished();
    heartbeat.stop();
    expect(heartbeats >= 3, "GUI heartbeat during analysis");
    QImage picture(128, 64, QImage::Format_ARGB32);
    picture.fill(QColor("#008f91"));
    auto png = qs(si::utf8(dir / "roundtrip.png"));
    savePngFile(png, picture);
    QImage reread(png);
    expect(!reread.isNull() && reread.size() == picture.size() &&
               reread.pixel(64, 32) == picture.pixel(64, 32),
           "PNG committed pixel roundtrip");
    si::Control stopped;
    stopped.cancelled = true;
    threw = false;
    try {
      savePngFile(png, QImage(), &stopped);
    } catch (const si::Cancelled &) {
      threw = true;
    }
    expect(threw && QImage(png).pixel(64, 32) == picture.pixel(64, 32),
           "Cancelled PNG preserves previous file");
    PlotSnapshot snapshot;
    for (bool reverse : {false, true}) {
      snapshot.settings.reverse = reverse;
      for (auto metric : {si::Metric::RL, si::Metric::IL}) {
        snapshot.metric = metric;
        std::string suffix = metric == si::Metric::RL ? (reverse ? "22" : "11")
                                                      : (reverse ? "12" : "21");
        si::Result se, diff;
        se.parameter = "S" + suffix;
        diff.parameter = "Sdd" + suffix;
        snapshot.curves = {se, diff};
        auto label = graphParameterLabel(snapshot);
        expect(label.contains(qs(se.parameter) + " [dB]") &&
                   label.contains(qs(diff.parameter) + " [dB]"),
               "Mixed SE/differential parameter labels");
        snapshot.curves.clear();
        expect(graphParameterLabel(snapshot) == label,
               "Empty graph retains actual S parameter convention");
      }
    }
    snapshot.metric = si::Metric::RL;
    snapshot.settings.reverse = false;
    snapshot.curves.clear();
    for (const auto &languageCase : {
           std::pair<QString, QString>{"en", "Return Loss"},
           std::pair<QString, QString>{"ko", QString::fromUtf8("반사 손실")},
           std::pair<QString, QString>{"ja", QString::fromUtf8("反射損失")}}) {
      snapshot.displayLanguage = languageCase.first;
      const auto localizedTitle = graphTitleLabel(snapshot);
      expect(localizedTitle.startsWith(languageCase.second + "  ·  ") &&
             localizedTitle.contains("Sdd11 [dB]"),
             "Localized plot title preserves S-parameter identifier");
    }
    snapshot.displayLanguage = "en";
    snapshot.metric = si::Metric::TDR;
    si::Result good, limited, unsuitable;
    good.quality = "GOOD";
    limited.quality = "LIMITED";
    unsuitable.quality = "UNSUITABLE";
    snapshot.curves = {good, limited, unsuitable};
    expect(graphQualityLabel(snapshot) ==
               "TDR quality: GOOD 1  /  LIMITED 1  /  UNSUITABLE 1",
           "TDR graph quality counts");
    // Compare the same overlapping traces with and without a peak marker.
    // A leaked brush would fill the next curve and obscure the first.
    PlotSnapshot overlay;
    overlay.metric = si::Metric::RL;
    si::Result line, hump;
    line.parameter = hump.parameter = "S11";
    line.start = hump.start = 0;
    line.stop = hump.stop = 2;
    line.plotX = hump.plotX = {0, 1, 2};
    line.plotY = {-15, -15, -15};
    hump.plotY = {-5, -20, -5};
    overlay.curves = {line, hump};
    auto withoutMarker = graphImage(overlay, QSize(1200, 700));
    overlay.curves[0].peaks.push_back({0, -15, false});
    auto withMarker = graphImage(overlay, QSize(1200, 700));
    bool intact = true;
    for (int x = 200; x < 900; ++x)
      for (int y = 130; y < 600; ++y)
        intact =
            intact && (withoutMarker.pixel(x, y) == withMarker.pixel(x, y));
    expect(intact, "Adding remote marker cannot erase or fill other curves");
    QPalette simulatedDark;
    simulatedDark.setColor(QPalette::Window,Qt::black);
    simulatedDark.setColor(QPalette::Base,Qt::black);
    simulatedDark.setColor(QPalette::Text,Qt::white);
    app.setPalette(simulatedDark);
    applyLightTheme(app);

    // Render the real application stylesheet, not a mock of the indicator.
    for (const auto *name : {"unchecked", "checked", "partial", "disabled-unchecked", "disabled-checked", "disabled-partial"}) {
      QImageReader reader(QStringLiteral(":/checkbox/") + QString::fromLatin1(name) + QStringLiteral(".svg"));
      const auto asset = reader.read();
      if (asset.isNull()) qWarning() << "Checkbox asset load failed:" << name << reader.errorString();
      expect(!asset.isNull() && asset.size() == QSize(18,18), "Embedded checkbox SVG must be readable");
    }
    const auto checkboxEvidence = qEnvironmentVariable("SPARAMVIEW_CHECKBOX_EVIDENCE");
    if (!checkboxEvidence.isEmpty()) expect(QDir().mkpath(checkboxEvidence), "Checkbox evidence directory");
    // Use vector resources in ordinary and high-DPI offscreen paint devices.
    for (int dpr : {1, 2}) {
      for (bool labeled : {false, true}) {
        QCheckBox box(labeled ? QStringLiteral("Heatmap") : QString());
        box.setTristate(true);
        box.ensurePolished();
        box.resize(box.sizeHint().expandedTo(QSize(24, 24)));
        auto indicator = [&](Qt::CheckState state, bool enabled) {
          box.setEnabled(enabled);
          box.setCheckState(state);
          QStyleOptionButton opt;
          opt.initFrom(&box);
          opt.text = box.text();
          opt.state &= ~(QStyle::State_On | QStyle::State_Off | QStyle::State_NoChange);
          opt.state |= state == Qt::Checked ? QStyle::State_On :
                       state == Qt::PartiallyChecked ? QStyle::State_NoChange : QStyle::State_Off;
          const QRect rect = box.style()->subElementRect(QStyle::SE_CheckBoxIndicator, &opt, &box);
          expect(rect.width() >= 18 && rect.height() >= 18 &&
                 box.rect().contains(rect), "Checkbox indicator size and visibility");
          QImage image(box.size()*dpr, QImage::Format_ARGB32_Premultiplied);
          image.setDevicePixelRatio(dpr);
          image.fill(QColor("#f1f5f9"));
          box.render(&image);
          const auto cropped = image.copy(QRect(rect.topLeft()*dpr, rect.size()*dpr));
          if (!checkboxEvidence.isEmpty()) {
            const auto name = QStringLiteral("checkbox-%1x-%2-%3-%4.png").arg(dpr).arg(int(labeled)).arg(int(state)).arg(int(enabled));
            expect(cropped.save(QDir(checkboxEvidence).filePath(name)), "Save actual checkbox rendering");
          }
          return cropped;
        };
        auto count = [](const QImage &img, const QColor &color, int inset) {
          int n = 0;
          for (int y=inset; y<img.height()-inset; ++y)
            for (int x=inset; x<img.width()-inset; ++x)
              {
                const auto actual = img.pixelColor(x,y);
                // Allow bounded antialias rounding while requiring strong opaque color.
                if (actual.alpha() >= 240 && qAbs(actual.red()-color.red()) <= 20 &&
                    qAbs(actual.green()-color.green()) <= 20 && qAbs(actual.blue()-color.blue()) <= 20) ++n;
              }
          return n;
        };
        const auto off=indicator(Qt::Unchecked,true);
        const auto on=indicator(Qt::Checked,true);
        const auto partial=indicator(Qt::PartiallyChecked,true);
        const auto disabledOff=indicator(Qt::Unchecked,false);
        const auto disabledOn=indicator(Qt::Checked,false);
        const auto disabledPartial=indicator(Qt::PartiallyChecked,false);
        qInfo() << "Checkbox render DPR" << dpr << "labeled" << labeled
                 << "outline pixels" << count(off,QColor("#526579"),0)
                 << "disabled outline pixels" << count(disabledOff,QColor("#8b9aab"),0);
        expect(count(off,QColor("#526579"),0)>=24*dpr*dpr,
               "Unchecked indicator must have visible dark outline");
        expect(count(off,Qt::white,4*dpr)>16*dpr*dpr,
               "Unchecked indicator must have white interior");
        for (const auto &img : {on,partial}) {
          expect(count(img,QColor("#006c70"),3*dpr)>30*dpr*dpr,
                 "Selected indicator must have teal fill");
          expect(count(img,Qt::white,4*dpr)>=3*dpr,
                 "Selected indicator must have a visible white glyph");
        }
        expect(on!=partial,"Check and partial glyphs must differ");
        expect(count(disabledOff,QColor("#8b9aab"),0)>=24*dpr*dpr,
               "Disabled indicator must retain a visible outline");
        for (const auto &img : {disabledOn,disabledPartial}) {
          expect(count(img,QColor("#d4dce5"),3*dpr)>30*dpr*dpr &&
                 count(img,QColor("#526579"),4*dpr)>=3*dpr,
                 "Disabled selection must retain distinct fill and glyph");
        }
        expect(disabledOn!=disabledPartial && disabledOn!=on,
               "Disabled and enabled checkbox states must be distinct");
      }
    }
    {
      QListWidget channels;
      channels.resize(150,100);
      auto *item=new QListWidgetItem(QString(),&channels);
      item->setFlags(item->flags()|Qt::ItemIsUserCheckable);
      channels.ensurePolished();
      channels.show();
      QApplication::processEvents();
      auto renderItem=[&](Qt::CheckState state) {
        item->setCheckState(state);
        QApplication::processEvents();
        QImage img(channels.viewport()->size(),QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::white);
        channels.viewport()->render(&img);
        return img.copy(channels.visualItemRect(item));
      };
      auto colorCount=[](const QImage &img,const QColor &color) {
        int n=0;
        for(int y=0;y<img.height();++y)
          for(int x=0;x<img.width();++x)
            {
              const auto actual=img.pixelColor(x,y);
              if(actual.alpha()>=240 && qAbs(actual.red()-color.red())<=20 &&
                 qAbs(actual.green()-color.green())<=20 && qAbs(actual.blue()-color.blue())<=20) ++n;
            }
        return n;
      };
      channels.clearSelection();
      channels.clearFocus();
      const auto off=renderItem(Qt::Unchecked);
      const auto on=renderItem(Qt::Checked);
      if (!checkboxEvidence.isEmpty()) {
        expect(off.save(QDir(checkboxEvidence).filePath("channel-unchecked.png")), "Save channel unchecked rendering");
        expect(on.save(QDir(checkboxEvidence).filePath("channel-checked.png")), "Save channel checked rendering");
      }
      expect(colorCount(off,QColor("#526579"))>=24 &&
             colorCount(on,QColor("#006c70"))>40 && off!=on,
             "Channel-list indicators must visibly distinguish checked and unchecked");
      channels.hide();
    }
    for (auto group : {QPalette::Active,QPalette::Inactive,QPalette::Disabled}) {
      auto palette=app.palette();
      expect(palette.color(group,QPalette::Base)==QColor("#ffffff") &&
             palette.color(group,QPalette::Text).lightness()<140,
             "Dark host palette cannot leak into light popup text/background");
      expect(palette.color(group,QPalette::HighlightedText)==QColor("#ffffff") &&
             palette.color(group,QPalette::Highlight)==QColor("#006c70"),
             "Selected item foreground/background are specified together");
    }
    testThemeIni();
    testThemeStore();
    testThemeManager(app);
    testCommonControls(app);
    testFrequencyThemes(app);
    testInteractionThemes(app);
    testTdrHeatThemes(app);
    PlotWidget navigation;
    navigation.resize(1200,700);
    navigation.snapshot.metric=si::Metric::TDR;
    si::Result trace;
    trace.start=0;trace.stop=3e-9;trace.plotX={0,1e-9,3e-9};trace.plotY={100,105,100};
    trace.quality="LIMITED";trace.parameter="Sdd11";
    navigation.snapshot.curves={trace};
    auto full=graphXRange(navigation.snapshot);
    expect(std::abs(full.first + .1e-9) < 1e-20 &&
               std::abs(full.second - 1.5e-9) < 1e-20,
           "TDR default view keeps pre-zero margin and limits the initial tail");
    navigation.zoomBy(.5);
    auto zoomed=graphXRange(navigation.snapshot);
    expect(std::abs((zoomed.second-zoomed.first)/(full.second-full.first)-.5)<1e-12,
           "Toolbar zoom changes the visible X range");
    navigation.previousView();
    expect(graphXRange(navigation.snapshot)==full,"Previous view restores pre-zoom extent");
    navigation.setView(0,1e-9,90,110);
    expect(graphYRange(navigation.snapshot)==std::pair(90.,110.),"Manual Y axis overrides auto range");
    navigation.fitView();
    expect(graphXRange(navigation.snapshot)==std::pair(0.0,3e-9) &&
               std::isnan(navigation.snapshot.viewBottom),
           "Fit All restores the full computed TDR range and automatic Y axis");
    navigation.resetView();
    expect(graphXRange(navigation.snapshot)==full,
           "Reset restores the -0.1 ns to 1.5 ns initial TDR review window");
    PlotSnapshot terminationScale;
    terminationScale.metric = si::Metric::TDR;
    terminationScale.settings.tdrReflection = false;
    si::Result terminated;
    terminated.metric = si::Metric::TDR;
    terminated.termination = si::Termination::Open;
    terminated.targetOhm = 50;
    terminated.start = 0;
    terminated.stop = 99e-12;
    for (int i = 0; i < 100; ++i) {
      terminated.plotX.push_back(i * 1e-12);
      terminated.plotY.push_back(50.0 + 2.0 * std::sin(i * .17));
    }
    terminated.plotY.back() = 5000; // termination endpoint singularity
    terminationScale.curves = {terminated};
    auto terminationRange = graphYRange(terminationScale);
    expect(terminationRange.second < 100 && terminationRange.first > 0,
           "TDR termination autoscale ignores endpoint singularity for observation");
    terminationScale.fitAll = true;
    auto terminationFullRange = graphYRange(terminationScale);
    expect(terminationFullRange.second > 1000,
           "Explicit Fit All restores termination singularity visibility");
    terminationScale.fitAll = false;
    terminationScale.curves.front().termination = si::Termination::Reference;
    auto referenceRange = graphYRange(terminationScale);
    expect(referenceRange.second > 1000,
           "Reference TDR autoscale still honors full visible extrema");
    PlotSnapshot reviewScale;
    reviewScale.metric = si::Metric::TDR;
    si::Result reviewCurve;
    reviewCurve.metric = si::Metric::TDR;
    reviewCurve.termination = si::Termination::Reference;
    reviewCurve.targetOhm = 50;
    reviewCurve.start = 0;
    reviewCurve.stop = 20e-9;
    for (int i = 0; i <= 200; ++i) {
      const double x = i * .1e-9;
      reviewCurve.plotX.push_back(x);
      reviewCurve.plotY.push_back(i >= 25 && i <= 35 ? 62.0 : 50.0);
    }
    reviewScale.curves = {reviewCurve};
    auto reviewRange = graphXRange(reviewScale);
    expect(std::abs(reviewRange.first + .1e-9) < 1e-20 &&
               std::abs(reviewRange.second - 1.5e-9) < 1e-20,
           "TDR Review Fit uses the stable -0.1 ns to 1.5 ns initial window");
    reviewScale.curves.front().start = 1e-9;
    reviewScale.curves.front().stop = 3e-9;
    auto shiftedReviewRange = graphXRange(reviewScale);
    expect(std::abs(shiftedReviewRange.first - .9e-9) < 1e-20 &&
               std::abs(shiftedReviewRange.second - 2.5e-9) < 1e-20,
           "Nonzero TDR start keeps 0.1 ns pre-roll instead of forcing zero-based review");
    reviewScale.curves.front().start = 0;
    reviewScale.curves.front().stop = 20e-9;
    reviewScale.fitAll = true;
    auto fitAllRange = graphXRange(reviewScale);
    expect(std::abs(fitAllRange.first) < 1e-20 &&
               std::abs(fitAllRange.second - 20e-9) < 1e-20,
           "TDR Fit All restores the full computed time range");
    reviewScale.fitAll = false;
    reviewScale.viewStart = 2e-9;
    reviewScale.viewStop = 4e-9;
    expect(graphXRange(reviewScale) == std::pair(2e-9, 4e-9),
           "Manual TDR viewport overrides Review Fit without being reset");
    // TDR display interpolation is paint-only: it should create enough
    // screen vertices to remove the visibly angular line without overshooting
    // the original impedance envelope.
    std::vector<double> displayX{0, 1e-9, 2e-9, 3e-9, 4e-9, 5e-9};
    std::vector<double> displayY{50, 50, 64, 47, 55, 55};
    auto smoothSegments = tdrDisplaySegments(
        displayX, displayY, 0, 5e-9, 40, 70, QRectF(0, 0, 1000, 400), .08);
    expect(smoothSegments.size() == 1 &&
               smoothSegments.front().size() > qsizetype(displayX.size()),
           "Visible TDR interpolation adds paint resolution");
    bool insideEnvelope = true;
    for (const auto &point : smoothSegments.front())
      insideEnvelope = insideEnvelope && point.y() >= 0 && point.y() <= 400;
    expect(insideEnvelope,
           "Monotone TDR display interpolation cannot overshoot source envelope");

    // A long flat/dummy tail must collapse in pixel space instead of receiving
    // the same dense point allocation as the electrically interesting edge.
    std::vector<double> tailX, tailY;
    for (int i = 0; i <= 40; ++i) {
      tailX.push_back(i * 0.25e-9);
      tailY.push_back(i < 5 ? 50.0 + i * 3.0 : 62.0);
    }
    auto tailSegments = tdrDisplaySegments(
        tailX, tailY, 0, 10e-9, 40, 70, QRectF(0, 0, 1200, 400), .12);
    expect(tailSegments.size() == 1 && tailSegments.front().size() < 80,
           "Flat TDR dummy tail is not globally oversampled");
    navigation.setBoxZoom(true);
    auto area=graphArea(navigation.rect(),navigation.snapshot);
    QPointF a(area.left()+area.width()*.2,area.top()+area.height()*.2);
    QPointF b(area.left()+area.width()*.6,area.top()+area.height()*.8);
    QMouseEvent press(QEvent::MouseButtonPress,a,a,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(&navigation,&press);
    QMouseEvent move(QEvent::MouseMove,b,b,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(&navigation,&move);
    QMouseEvent release(QEvent::MouseButtonRelease,b,b,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(&navigation,&release);
    auto boxRange=graphXRange(navigation.snapshot);
    expect(std::abs((boxRange.second-boxRange.first)/(full.second-full.first)-.4)<1e-12,
           "Mouse box zoom uses the actual TDR plot rectangle");
    navigation.setBoxZoom(false);
    const auto beforePan=graphXRange(navigation.snapshot);
    QApplication::sendEvent(&navigation,&press);
    QApplication::sendEvent(&navigation,&move);
    QApplication::sendEvent(&navigation,&release);
    const auto afterPan=graphXRange(navigation.snapshot);
    expect(afterPan.first<beforePan.first && std::abs((afterPan.second-afterPan.first)-(beforePan.second-beforePan.first))<1e-20,
           "Mouse pan moves the view without changing its span");
    navigation.fitView();
    const auto originalX=graphXRange(navigation.snapshot);
    const auto originalY=graphYRange(navigation.snapshot);
    auto wheel=[&](Qt::KeyboardModifiers modifiers) {
      const auto center=graphArea(navigation.rect(),navigation.snapshot).center();
      QWheelEvent event(center,center,QPoint(),QPoint(0,120),Qt::NoButton,
                        modifiers,Qt::NoScrollPhase,false);
      QApplication::sendEvent(&navigation,&event);
    };
    wheel(Qt::NoModifier);
    auto wx=graphXRange(navigation.snapshot);
    expect(std::abs((wx.second-wx.first)/(originalX.second-originalX.first)-.8)<1e-12 &&
           graphYRange(navigation.snapshot)==originalY,"Wheel zooms X only");
    wheel(Qt::ControlModifier);
    auto wy=graphYRange(navigation.snapshot);
    expect(graphXRange(navigation.snapshot)==wx &&
           std::abs((wy.second-wy.first)/(originalY.second-originalY.first)-.8)<1e-12,
           "Control wheel zooms Y without moving X");
    wheel(Qt::ShiftModifier);
    auto sxy=graphXRange(navigation.snapshot);auto sy=graphYRange(navigation.snapshot);
    expect(std::abs((sxy.second-sxy.first)/(wx.second-wx.first)-.8)<1e-12 &&
           std::abs((sy.second-sy.first)/(wy.second-wy.first)-.8)<1e-12,
           "Shift wheel zooms both axes");
    QKeyEvent home(QEvent::KeyPress,Qt::Key_Home,Qt::NoModifier);
    QApplication::sendEvent(&navigation,&home);
    expect(graphXRange(navigation.snapshot)==originalX && graphYRange(navigation.snapshot)==originalY,
           "Home key resets both axes");
    navigation.show(); navigation.invalidateGraph(); app.processEvents();
    int resizeRequests = 0;
    navigation.rangeChanged = [&](double, double) { ++resizeRequests; };
    navigation.snapshot.curves.front().plotComplete = false;
    navigation.resize(1500, 700);
    app.processEvents();
    expect(resizeRequests >= 1,
           "TDR resize reconstructs reduced viewport detail");
    navigation.snapshot.curves.front().plotComplete = true;
    // With full plot data restored, moving the cursor should update only
    // the overlay. A new static raster would defeat the graph cache.
    auto rasterizations=navigation.graphRenderCount();
    for (int i=0;i<20;++i) {
      auto point=graphArea(navigation.rect(),navigation.snapshot).center()+QPointF(i,0);
      QMouseEvent event(QEvent::MouseMove,point,point,Qt::NoButton,Qt::NoButton,Qt::NoModifier);
      QApplication::sendEvent(&navigation,&event); app.processEvents();
    }
    expect(navigation.graphRenderCount()==rasterizations,"Cursor movement rerasterized static traces");
    QPolygonF dense;
    for(int i=0;i<1000;++i) dense.push_back({double(i),30*std::sin(i*.02)+(i==503?50.:0.)});
    auto reduced=simplifyGraphLine(dense,.2);
    expect(reduced.size()<dense.size()/2,"Display simplification did not reduce points");
    double maxError=0;
    for (auto point:dense) {
      double nearest=1e100;
      for(qsizetype j=1;j<reduced.size();++j) {
        auto d=reduced[j]-reduced[j-1],v=point-reduced[j-1];
        double n=QPointF::dotProduct(d,d),u=n>0?std::clamp(QPointF::dotProduct(v,d)/n,0.,1.):0.;
        auto error=v-u*d; nearest=std::min(nearest,std::sqrt(QPointF::dotProduct(error,error)));
      }
      maxError=std::max(maxError,nearest);
    }
    expect(maxError<=.200001 && reduced.contains(dense[503]),"Screen simplification lost a visible narrow peak");
    navigation.snapshot.metric=si::Metric::RL;
    navigation.snapshot.curves[0].start=1e9;navigation.snapshot.curves[0].stop=3e9;
    navigation.snapshot.curves[0].plotX={1e9,2e9,3e9};navigation.snapshot.curves[0].plotY={-20,-10,-15};
    navigation.resetView();double marker=-1;
    navigation.markerAdded=[&](double frequency){marker=frequency;};
    const auto center=graphArea(navigation.rect(),navigation.snapshot).center();
    QMouseEvent dbl(QEvent::MouseButtonDblClick,center,center,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(&navigation,&dbl);
    expect(std::abs(marker-2e9)<1e-5,"Frequency double click retains exact marker insertion");
    navigation.snapshot.settings.rl={true,-10,{}};
    const auto rlArea=graphArea(navigation.rect(),navigation.snapshot);
    const QPointF mid(rlArea.left()+rlArea.width()*.25,rlArea.center().y());
    QMouseEvent traceMove(QEvent::MouseMove,mid,mid,Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(&navigation,&traceMove);
    auto *traceLabel=navigation.findChild<QLabel *>(QStringLiteral("plotReadout"));
    expect(traceLabel && !traceLabel->isHidden() &&
           traceLabel->text().contains("-15.000 dB") &&
           traceLabel->text().contains("Margin 5.000 dB"),
           "RL at 1.5 GHz interpolates to -15 dB with +5 dB margin");
    navigation.snapshot.heatmap=true;
    navigation.snapshot.curves[0].channel="row-one";
    navigation.snapshot.curves[0].heatRaw={-15,-12};
    auto nextRow=navigation.snapshot.curves[0];nextRow.channel="row-two";nextRow.heatRaw={-35,-32};
    navigation.snapshot.curves.push_back(nextRow);
    navigation.resetView();
    QString cellText;navigation.cursorChanged=[&](const QString &text){cellText=text;};
    auto heatArea=graphArea(navigation.rect(),navigation.snapshot);
    QPointF cell(heatArea.left()+heatArea.width()*.75,heatArea.top()+heatArea.height()*.75);
    QMouseEvent cellMove(QEvent::MouseMove,cell,cell,Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(&navigation,&cellMove);
    expect(cellText.contains("row-two") && cellText.contains("-32.000") && cellText.contains("cell worst"),
           "Heatmap cursor reports the pointed row and bucket value");
    auto *readout=navigation.findChild<QLabel *>(QStringLiteral("plotReadout"));
    expect(readout && !readout->isHidden() && readout->text().contains("-32.000"),
           "Heatmap value appears immediately over the graph");
    wheel(Qt::ControlModifier);
    expect(readout->isHidden(),"Zoom cleared the previous cursor value");
    expect(std::isnan(navigation.snapshot.viewBottom),"Heatmap wheel preserves categorical Y rows");

    std::cout << "PASS " << checks
              << " Qt checks; GUI heartbeats=" << heartbeats << '\n';
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
