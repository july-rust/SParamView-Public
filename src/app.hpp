#pragma once
#include "plot_readout.hpp"
#include "gui/theme_manager.hpp"
#include "si/core.hpp"
#include "protected_save_file.hpp"
#include "workers.hpp"
#include "cache_session.hpp"
#include "user_preferences.hpp"
#include "gui/analysis/analysis_windows.hpp"
#include <QtConcurrent>
#include <QtWidgets>
#include <QWindow>
#include <functional>
#include <set>

inline QString qs(const std::string &s) {
  return QString::fromUtf8(s.data(), qsizetype(s.size()));
}
inline std::string ss(const QString &s) { return s.toUtf8().toStdString(); }
inline si::fs::path fp(const QString &s) { return si::pathFromUtf8(ss(s)); }
inline QString num(double x, int precision = 3) {
  if (std::isnan(x))
    return "N/A";
  if (std::isinf(x))
    return x < 0 ? "−∞" : "+∞";
  return QString::number(x, 'f', precision);
}
void applyLightTheme(QApplication &);
struct Revision {
  QString name, source;
  QString mappingWarning, mappingSource = "Manual Mapping";
  QString signalType = "Unknown", signalConfidence = "Low", signalEvidence;
  std::shared_ptr<si::Cache> cache;
  std::vector<si::Channel> channels, candidates;
  bool confirmed = false, signalTypeReviewed = false;
  bool inferNamedDifferential = true;
  QString sourceVerification = "Import SHA-256", analysisTime;
};
QJsonObject channelJson(const si::Channel &);
si::Channel channelFromJson(const QJsonObject &);
QJsonObject settingsJson(const si::Settings &);
si::Settings settingsFromJson(const QJsonObject &);
struct PlotSnapshot {
  std::vector<si::Result> curves;
  si::Settings settings;
  QString project = "Untitled";
  QString displayLanguage = QStringLiteral("en");
  si::Metric metric = si::Metric::RL;
  bool heatmap = false, margin = false, bothDirections = false, fitAll = false;
  std::set<std::string> highlightChannelIds;
  double viewStart = si::NaN, viewStop = si::NaN;
  double viewBottom = si::NaN, viewTop = si::NaN;
};
QRectF graphArea(QRectF, const PlotSnapshot &);
std::pair<double, double> graphXRange(const PlotSnapshot &);
std::pair<double, double> graphYRange(const PlotSnapshot &);
QString graphParameterLabel(const PlotSnapshot &);
QString graphTitleLabel(const PlotSnapshot &);
QString graphQualityLabel(const PlotSnapshot &);
void paintGraph(QPainter &, QRectF, const PlotSnapshot &, bool interactive = false,
                const sparamview::theme::Colors *screen = nullptr);
QPolygonF simplifyGraphLine(const QPolygonF &, double tolerance);
std::vector<QPolygonF> tdrDisplaySegments(const std::vector<double> &,
                                         const std::vector<double> &, double,
                                         double, double, double, QRectF,
                                         double tolerancePixels = .12);
QImage graphImage(const PlotSnapshot &, QSize size = QSize(2400, 1400),
                  const sparamview::theme::Colors *colors = nullptr);
void savePngFile(const QString &, const QImage &, si::Control * = nullptr,
                 const si::ProtectedPaths & = {});
class PlotWidget : public QWidget {
public:
  PlotSnapshot snapshot;
  std::function<void(double, double)> rangeChanged;
  std::function<void(double)> markerAdded;
  std::function<void(const QString &)> cursorChanged;
  explicit PlotWidget(QWidget *p = nullptr);
  void invalidateGraph();
  size_t graphRenderCount() const { return renderCount; }
  void resetView();
  void fitView();
  void previousView();
  void zoomBy(double factor);
  void setBoxZoom(bool enabled);
  void editAxes();
  void setView(double left, double right, double bottom = si::NaN,
               double top = si::NaN, bool remember = true);

protected:
  void paintEvent(QPaintEvent *) override;
  void resizeEvent(QResizeEvent *) override;
  void wheelEvent(QWheelEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void mouseDoubleClickEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void leaveEvent(QEvent *) override;
  void keyPressEvent(QKeyEvent *) override;
  void contextMenuEvent(QContextMenuEvent *) override;

private:
  struct View { double left, right, bottom, top; bool fitAll = false; };
  sparamview::PlotReadout readout{this};
  QPixmap graphLayer;
  View cachedAxes{}, cachedView{};
  sparamview::theme::Id cachedTheme = sparamview::theme::Id::Light;
  QSize cachedSize;
  qreal cachedDpr = 0;
  size_t renderCount = 0;
  int tdrDetailWidth = 0;
  bool graphLayerValid() const;
  std::vector<View> history;
  QTimer settleTimer;
  bool boxZoom = false, dragging = false, dragBox = false, pointerInside = false;
  QPointF anchor, pointer;
  View dragView{};
  QRectF selection;
  View currentView() const;
  void rememberView();
  void notifyRange();
  void zoomAt(double factor, QPointF pixel, bool x, bool y);
};
struct ReportOptions {
  bool summary = true, details = true, graphs = true, raw = false;
  QString displayLanguage = QStringLiteral("en");
};
void writeReport(const QString &path, const std::vector<si::Result> &,
                 const std::vector<Revision> &, const si::Settings &,
                 const QString &project, const ReportOptions &,
                 const std::vector<si::Job> &, const PlotSnapshot &current,
                 si::Control *, const QString &stagingDirectory = {},
                 const si::ProtectedPaths & = {});

class MainWindow : public QMainWindow {
  friend struct NavigationProbe;
  friend struct WorkspaceProbe;
public:
  explicit MainWindow(bool deferCacheReap = false);
  ~MainWindow() override;
  void openPaths(QStringList);
  void loadProject(QString, bool rememberDirectory = true);
  void showWithSavedWindowState();
  void startDeferredCacheCleanup();
  bool selftest(const QString &examples, const QString &output);
  bool validateProject(const QString &project, const QString &output);
  void installHeaderProjectButtons();

protected:
  void dragEnterEvent(QDragEnterEvent *) override;
  void dropEvent(QDropEvent *) override;
  void closeEvent(QCloseEvent *) override;

private:
  // Declared before all cache users so its directory outlives their handles.
  CacheSession cacheSession;
  QFuture<void> startupCleanup;
  bool startupCleanupStarted = false;
  std::unique_ptr<si::gui::AnalysisWindowManager> analysisWindows;
  // A private workspace subtree rotates on successful full-project replacement.
  // Appending a Touchstone revision keeps the existing workspace subtree.
  std::shared_ptr<QTemporaryDir> workspaceCache;
  std::vector<Revision> revisions;
  std::vector<si::Result> results;
  std::vector<si::Job> lastJobs;
  std::vector<size_t> resultRows;
  bool resultColumnSizingDirty = true; // language/header changes invalidate content widths
  si::Settings settings, lastSettings;
  QString projectName = "Untitled", projectPath;
  bool busy = false, dirty = false, restoringProject = false;
  std::vector<Revision> lastRevisions;
  std::shared_ptr<si::Control> control;
  QFuture<void> future;
  QThreadPool taskPool;
  QThreadPool viewPool;
  QFuture<void> viewFuture;
  std::shared_ptr<si::Control> viewControl;
  bool viewRunning = false;
  uint64_t viewGeneration = 0;
  std::optional<std::pair<double,double>> pendingView;
  QtWorkerPool analysisPool;
  QWidget *body;
  QComboBox *revisionBox, *groupBox, *markerBox, *performanceBox,
      *rankBox, *aggressorBox;
  QLineEdit *search, *manualMarkers;
  QListWidget *channels;
  QDoubleSpinBox *start, *stop, *target, *tolerance, *timeStart, *timeStop,
      *peakProminence;
  QCheckBox *limits[4], *tdrLimit, *quickChecks[5], *heatCheck, *marginCheck, *tdrReflection;
  QDoubleSpinBox *limitValues[4];
  QToolButton *metricButtons[5]{};
  QTableWidget *table, *compareTable;
  QLabel *summary, *selectionInfo, *notice, *terminationSummary;
  QPushButton *cancelButton, *quickButton, *directionButton;
  QProgressBar *progress;
  PlotWidget *plot;
  QTabWidget *tabs;
  QSplitter *horizontalSplit, *analysisSplit;
  QWidget *channelPanel, *settingsPanel, *resultsPanel;
  QAction *workspaceActions[3], *channelsAction, *settingsAction, *fullscreenAction;
  QComboBox *tableTextSize, *metricView, *tdrView;
  int workspaceMode = 0, savedWorkspaceTab = 0, directionMode = 0;
  bool normalChannelsVisible = true, normalSettingsVisible = true;
  bool fullscreenWasMaximized = false;
  bool persistStartupWindow = false;
  void saveStartupWindowState();
  QRect fullscreenNormalGeometry;
  QByteArray normalSplitState, normalHorizontalState;
  void setWorkspaceMode(int);
  void updateActiveTouchstoneTitle();
  void refreshActiveRevisionSelection();
  void setResultsTextSize(int);
  void setDirectionMode(int);
  void restoreWorkspaceLayout();
  void saveWorkspaceLayout();
  void resetWorkspaceLayout();
  void toggleFullscreen();
  si::Metric displayed = si::Metric::RL;
  enum class TaskUi { Normal, BatchImport };
  void task(std::function<void(si::Control *)> work,
            std::function<void()> done = {}, TaskUi ui = TaskUi::Normal);
  void error(const QString &);
  void rebuildChannels();
  void syncSettings();
  void applySettings();
  void editMapping();
  bool confirmMapping(Revision &);
  void openNextPath(QStringList, bool);
  void configureSignalTypeReview(Revision &, QDialog &, QWidget *, std::function<void(QString)>);
  void configureMappingDialog(Revision &, QDialog &, QWidget *);
  void chooseTerminations();
  void importMapping();
  void exportMapping();
  void run(std::vector<si::Metric>);
  std::string activeRevisionName() const;
  bool hasCurrentResult(si::Metric) const;
  std::vector<si::Job> requestedJobs(const std::vector<si::Metric> &) const;
  bool confirmProjectTransition();
  void newWorkspace();
  QPointer<QMessageBox> newPrompt;
  bool approveProjectChoice(QMessageBox::StandardButton choice);
  void resetConfirmedWorkspace();
  void markDirty();
  void invalidateRevisionResults(const QString &);
  si::ProtectedPaths protectedOutputPaths(bool includeProject = true) const;
  void refreshAnalysisContext();
  void refreshResults();
  void refreshResultLanguage();
  void showMetric(si::Metric);
  void refreshPlot(bool selectedOnly = false);
  void saveProject(bool as = false);
  void exportXlsx();
  void savePng();
  void saveCsv();
  void preset(bool save);
  void presetFile(bool save, const QString &path);
  void frequencyLimit();
  void compareRevisions();
  void loadDemo();
  void zoom(double, double);
  std::vector<si::Channel> selectedChannels() const;
  const si::Job *jobFor(const si::Result &) const;
};
