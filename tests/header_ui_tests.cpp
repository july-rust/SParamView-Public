#include "app.hpp"
#include "gui/theme_manager.hpp"
#include <QProcess>
#include <iostream>

namespace {
using sparamview::theme::Id;
using sparamview::theme::ThemeManager;
namespace prefs = sparamview::preferences;

// Paint through the installed delegate, including the application stylesheet.
bool checkResultPaint(QTableWidget &grid, const sparamview::theme::Colors &colors) {
  const auto background = [&](int column, QStyle::State state) {
    QImage image(128, 32, QImage::Format_RGB32);
    image.fill(colors.base);
    QStyleOptionViewItem option;
    option.initFrom(&grid);
    option.widget = &grid;
    option.rect = image.rect();
    option.state = QStyle::State_Enabled | QStyle::State_Active | state;
    QPainter painter(&image);
    grid.itemDelegate()->paint(&painter, option, grid.model()->index(0, column));
    painter.end();
    return image.pixelColor(110, 16);
  };
  return background(4, QStyle::State_MouseOver) == colors.ngRow &&
         background(9, QStyle::State_Selected | QStyle::State_MouseOver) == colors.accent &&
         background(9, QStyle::State_None) == colors.ngRow;
}

bool checkThemes(MainWindow &window, const QString &settingsRoot) {
  auto *grid = window.findChild<QTableWidget *>("analysisResults");
  auto *comparison = window.findChild<QTableWidget *>("revisionComparison");
  auto *channels = window.findChild<QListWidget *>();
  auto *notice = window.findChild<QLabel *>("workspaceNotice");
  if (!grid || !comparison || !channels || !notice || !grid->alternatingRowColors() ||
      !comparison->alternatingRowColors() || !channels->alternatingRowColors()) return false;
  {
    const QSignalBlocker block(grid);
    grid->setRowCount(1);
    for (int column : {4, 9}) {
      auto *cell = new QTableWidgetItem(column == 9 ? "NG" : "-1.25");
      cell->setBackground(QColor("#fff0f1"));
      if (column == 9) cell->setForeground(QColor("#c6374a"));
      grid->setItem(0, column, cell);
    }
    grid->selectRow(0);
  }
  const QPersistentModelIndex verdict(grid->model()->index(0, 9));
  auto *panel = window.findChild<QScrollArea *>("analysisSettingsPanel");
  auto *limit = panel ? panel->findChild<QDoubleSpinBox *>() : nullptr;
  if (!limit) return false;
  const auto originalLimit = limit->text();
  QDialog dialog(&window);
  QLineEdit entry(&dialog);
  entry.setText("keep");
  window.show();
  dialog.show();
  const auto select = [&](const QString &name, Id id) {
    auto *action = window.findChild<QAction *>(QStringLiteral("uiTheme_") + name);
    if (!action) return false;
    action->trigger();
    QApplication::processEvents();
    const auto colors = ThemeManager::colors(id);
    const auto expected = colors.window;
    if (!verdict.isValid() || !grid->selectionModel()->isSelected(verdict) ||
        verdict.data().toString() != "NG" || !grid->item(0, 4) ||
        grid->item(0, 4)->text() != "-1.25" ||
        verdict.data(Qt::ForegroundRole).value<QBrush>().color() != QColor("#c6374a") ||
        notice->palette().color(QPalette::WindowText) != colors.muted ||
        grid->palette().color(QPalette::AlternateBase) != colors.alt ||
        !checkResultPaint(*grid, colors)) return false;
    return action->isChecked() && ThemeManager::current() == id &&
           window.palette().color(QPalette::Window) == expected &&
           dialog.palette().color(QPalette::Window) == expected &&
           limit->text() == originalLimit &&
           limit->palette().color(QPalette::Base) == colors.base &&
           entry.text() == "keep" && dialog.isVisible();
  };
  if (!select("Graphite", Id::Graphite) || ThemeManager::saved() != Id::Graphite ||
      !select("Forest", Id::Forest) || ThemeManager::saved() != Id::Forest ||
      !select("Light", Id::Light) || ThemeManager::saved() != Id::Light ||
      !select("Navy", Id::Navy) || ThemeManager::saved() != Id::Navy) return false;

  QProcess restart;
  restart.setProcessChannelMode(QProcess::ForwardedChannels);
  restart.start(QCoreApplication::applicationFilePath(),
                {QStringLiteral("--restore-theme"), settingsRoot});
  if (!restart.waitForFinished(15000) || restart.exitStatus() != QProcess::NormalExit ||
      restart.exitCode() != 0) return false;

  qApp->setProperty("sparamview.automated", true);
  if (ThemeManager::saved() != Id::Light || !select("Forest", Id::Forest)) return false;
  qApp->setProperty("sparamview.automated", false);
  if (ThemeManager::saved() != Id::Navy) return false;
  prefs::store().setValue("ui/v1/theme", "unknown");
  return ThemeManager::saved() == Id::Light &&
         prefs::store().value("ui/v1/theme").toString() == "Light";
}
// Exercise a managed copy, including trace-only edits with an unchanged base.
bool checkUserTheme(MainWindow &window, const QString &root) {
  using sparamview::theme::ThemeStore;
  const auto write = [](const QString &path, const QByteArray &bytes) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.flush();
  };
  const QByteArray ini = "[Theme]\nFormatVersion=1\nName=A&B\nBase=Navy\n"
                         "[Window]\nWindow=#123456\n[Trace]\nT01=#";
  const auto source = QDir(root).filePath("input.ini");
  QString error;
  ThemeStore store;
  if (!write(source, ini + "012345")) return false;
  const auto item = store.importIni(source, error);
  auto *menu = window.findChild<QMenu *>("uiUserThemes");
  auto *reload = window.findChild<QAction *>("uiReloadTheme");
  auto *navy = window.findChild<QAction *>("uiTheme_Navy");
  if (!item || !menu || !reload || !navy || !QFile::remove(source)) return false;
  menu->aboutToShow();
  if (menu->actions().size() != 1 || menu->actions().first()->data().toUuid() != item->id ||
      !menu->actions().first()->text().contains("A&&B")) return false;
  menu->actions().first()->trigger();
  QApplication::processEvents();
  if (navy->isChecked() || !reload->isEnabled() || ThemeManager::currentUser() != item->id ||
      window.palette().color(QPalette::Window) != QColor("#123456") ||
      ThemeManager::activeColors().trace(0) != QColor("#012345") || ThemeManager::pngColors()) return false;
  PlotWidget graph;
  graph.resize(640, 480);
  graph.grab();
  const auto count = graph.graphRenderCount();
  const auto uuid = item->id.toString(QUuid::WithoutBraces);
  const auto path = QDir(store.directory()).filePath(uuid + ".ini");
  if (!write(path, ini + "abcdef")) return false;
  reload->trigger();
  graph.grab();
  if (graph.graphRenderCount() <= count || ThemeManager::activeColors().trace(0) != QColor("#abcdef") ||
      prefs::store().value("ui/v1/theme").toString() != "user:" + uuid) return false;
  QProcess child;
  child.setProcessChannelMode(QProcess::ForwardedChannels);
  child.start(QCoreApplication::applicationFilePath(), {"--restore-user", root, uuid});
  if (!child.waitForFinished(15000) || child.exitStatus() != QProcess::NormalExit ||
      child.exitCode() != 0) return false;
  const auto before = ThemeManager::activeColors();
  if (!write(path, "broken") || ThemeManager::selectUser(item->id, error) || error.isEmpty() ||
      ThemeManager::activeColors() != before || ThemeManager::currentUser() != item->id ||
      ThemeManager::saved() != Id::Light || prefs::store().value("ui/v1/theme") != "Light") return false;
  navy->trigger();
  return ThemeManager::currentUser().isNull() && navy->isChecked() && !reload->isEnabled() &&
         ThemeManager::activeColors() == ThemeManager::colors(Id::Navy) && store.remove(item->id, error);
}
} // namespace

void applyCompactAnalysisSettings(MainWindow &window);

// Check header layout, compact controls and the released analysis actions.
// Keep each original exit code so CI can identify the failing contract.
static int checkHeader(MainWindow &window) {
  applyCompactAnalysisSettings(window);
  window.installHeaderProjectButtons();

  auto *openProject = window.findChild<QPushButton *>("headerOpenProjectButton");
  auto *saveProject = window.findChild<QPushButton *>("headerSaveProjectButton");
  if (!openProject || !saveProject) {
    std::cerr << "Header project buttons are missing\n";
    return 1;
  }
  if (openProject->text() != "Open Project" || saveProject->text() != "Save Project") {
    std::cerr << "Header project button labels are incorrect\n";
    return 2;
  }

  // Installation must be idempotent because tests and future startup paths may
  // call the helper more than once.
  window.installHeaderProjectButtons();
  if (window.findChildren<QPushButton *>("headerOpenProjectButton").size() != 1 ||
      window.findChildren<QPushButton *>("headerSaveProjectButton").size() != 1) {
    std::cerr << "Header project buttons were duplicated\n";
    return 3;
  }

  auto *contents = window.findChild<QWidget *>("workspaceHeaderContents");
  auto *banner = contents ? qobject_cast<QBoxLayout *>(contents->layout()) : nullptr;
  if (!banner) {
    std::cerr << "Header layout is missing\n";
    return 4;
  }

  QStringList buttons;
  for (int i = 0; i < banner->count(); ++i) {
    auto *item = banner->itemAt(i);
    if (auto *b = item ? qobject_cast<QPushButton *>(item->widget()) : nullptr)
      buttons << b->text();
  }
  const int touchstone = buttons.indexOf("+ Open Touchstone");
  const int open = buttons.indexOf("Open Project");
  const int save = buttons.indexOf("Save Project");
  if (touchstone < 0 || open != touchstone + 1 || save != open + 1) {
    std::cerr << "Header project button order is incorrect\n";
    return 5;
  }

  auto *settingsPanel = window.findChild<QScrollArea *>("analysisSettingsPanel");
  if (!settingsPanel || settingsPanel->maximumHeight() != 74) {
    std::cerr << "Compact analysis settings height changed\n";
    return 6;
  }
  if (window.findChildren<QWidget *>("analysisMetricSegment").size() != 5) {
    std::cerr << "Analysis metric grouping is missing\n";
    return 7;
  }
  auto *tdrOption = window.findChild<QToolButton *>("tdrOptionButton");
  if (!tdrOption || tdrOption->text() != "Option") {
    std::cerr << "TDR Option button label is incorrect\n";
    return 8;
  }
  for (auto *tool : window.findChildren<QToolButton *>()) {
    if (tool->text().contains(QString::fromUtf8("⚙"))) {
      std::cerr << "Legacy TDR gear icon is still visible\n";
      return 9;
    }
  }

  auto *analysisMenu = window.menuBar()->findChild<QMenu *>("channelAnalysisMenu");
  if (!analysisMenu || analysisMenu->actions().size() != 3) {
    std::cerr << "012_43: MainWindow must expose exactly three analysis actions\n";
    return 10;
  }
  const QStringList expected = {QStringLiteral("analysisActionILD"),
                                QStringLiteral("analysisActionICN"),
                                QStringLiteral("analysisActionEye")};
  QStringList actual;
  for (const auto *action : analysisMenu->actions()) {
    actual.append(action->objectName());
    if (!action->isEnabled()) {
      std::cerr << "012_43: release analysis action is disabled\n";
      return 11;
    }
  }
  actual.sort();
  QStringList sortedExpected = expected;
  sortedExpected.sort();
  if (actual != sortedExpected ||
      window.findChild<QAction *>(QStringLiteral("analysisActionCOM"))) {
    std::cerr << "012_43: missing, duplicate or deferred analysis action exposed\n";
    return 12;
  }
  return 0;
}

// Exercise startup in two independent processes using a temporary INI root.
// The child verifies Navy before showing a window and never spawns another
// child. The parent checks the regular header before switching live themes.
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  const bool restoring = argc == 3 && app.arguments().at(1) == "--restore-theme";
  QTemporaryDir folder;
  if (!folder.isValid()) return 13;
  const bool custom = argc == 4 && app.arguments().at(1) == "--restore-user";
  const auto root = restoring || custom ? app.arguments().at(2) : folder.path();
  QStandardPaths::setTestModeEnabled(true);
  app.setApplicationName("ThemeTest-" + QFileInfo(root).fileName());
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, root);
  QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, folder.path());
  ThemeManager::restore(app);
  if (custom)
    return ThemeManager::currentUser() == QUuid(app.arguments().at(3)) &&
           ThemeManager::activeColors().trace(0) == QColor("#abcdef") &&
           app.palette().color(QPalette::Window) == QColor("#123456") ? 0 : 18;
  if (ThemeManager::current() != (restoring ? Id::Navy : Id::Light)) return 14;
  MainWindow window;
  if (restoring) {
    auto *navy = window.findChild<QAction *>("uiTheme_Navy");
    window.ensurePolished();
    return navy && navy->isChecked() &&
           window.palette().color(QPalette::Window) == ThemeManager::colors(Id::Navy).window ? 0 : 15;
  }
  const int headerResult = checkHeader(window);
  if (headerResult != 0) return headerResult;
  if (!checkThemes(window, folder.path())) {
    std::cerr << "Theme switching, startup or preference isolation failed\n";
    return 16;
  }
  if (!checkUserTheme(window, root)) return 17;
  return 0;
}
