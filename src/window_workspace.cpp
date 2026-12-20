#include "window_internal.hpp"

void MainWindow::showWithSavedWindowState() {
  using namespace sparamview::preferences;
  persistStartupWindow = true;
  const auto state = readWindowState();
  auto *screen = QGuiApplication::screenAt(QCursor::pos());
  if (!screen) screen = QGuiApplication::primaryScreen();
  if (screen) {
    // Associate the native window with the cursor's screen before showing it.
    winId();
    if (windowHandle()) windowHandle()->setScreen(screen);
    const auto area = screen->availableGeometry();
    const auto rect = centeredNormalGeometry(state.normalSize, area);
    if (rect.isValid()) {
      resize(rect.size());
      move(rect.topLeft());
      if (!state.maximized) {
        QTimer::singleShot(0, this, [this, area] {
          if (!isMaximized() && !isMinimized() && !isFullScreen())
            move(pos() + area.center() - frameGeometry().center());
        });
      }
    }
  } else if (state.normalSize.isValid()) {
    resize(state.normalSize);
  }
  if (state.maximized) showMaximized();
  else showNormal();
}

void MainWindow::startDeferredCacheCleanup() {
  if (startupCleanupStarted) return;
  startupCleanupStarted = true;
  const QString root = cacheSession.rootPath();
  startupCleanup = QtConcurrent::run([root] { CacheSession::reapDeferred(root); });
}

void MainWindow::saveStartupWindowState() {
  if (!persistStartupWindow) return;
  const bool full = isFullScreen();
  const bool maximized = full ? fullscreenWasMaximized : isMaximized();
  QRect normal = full && fullscreenNormalGeometry.isValid()
                    ? fullscreenNormalGeometry : normalGeometry();
  if (!normal.isValid() && !isMinimized() && !full && !maximized)
    normal = geometry();
  // Do not replace a good preference with invalid/minimized geometry.
  if (normal.isValid() && !normal.size().isEmpty())
    sparamview::preferences::writeWindowState({normal.size(), maximized});
}
void MainWindow::updateActiveTouchstoneTitle() {
  mapping03217a::Scope timing03217a("updateActiveTouchstoneTitle");
  QString title = "SParamView · " + qs(si::version);
  if (QString::fromLatin1(architectureName()) == "ARM64")
    title += " · ARM64";
  const int current = revisionBox ? revisionBox->currentIndex() : -1;
  if (current >= 0 && size_t(current) < revisions.size()) {
    // Use the source filename (including extension), not the shortened
    // revision label, so even duplicate/relabelled inputs are identifiable.
    const QString source = revisions[size_t(current)].source;
    title += " — " + QFileInfo(source).fileName();
    revisionBox->setToolTip(source);
    setToolTip(source);
  } else {
    if (revisionBox) revisionBox->setToolTip({});
    setToolTip({});
  }
  setWindowTitle(title);
}
void MainWindow::setResultsTextSize(int pixels) {
  pixels = std::clamp(pixels, 12, 20);
  for (auto grid : {table, compareTable}) {
    grid->setStyleSheet(QString("QTableWidget { font-size:%1px; } "
        "QHeaderView::section { font-size:%1px; }").arg(pixels));
    grid->verticalHeader()->setDefaultSectionSize(pixels + 16);
    grid->resizeColumnsToContents();
  }
}
void MainWindow::setDirectionMode(int mode) {
  if(directionMode != (mode % 3 + 3) % 3) markDirty();
  directionMode = (mode % 3 + 3) % 3;
  if (directionButton) { directionButton->setText(sparamview::ui_language::textFor(this, QStringList{"Near → Far", "Far → Near", "Both"}[directionMode])); directionButton->setToolTip(sparamview::ui_language::textFor(this, "Direction: Near → Far → Far → Near → Both")); }
  settings.reverse = directionMode == 1;
  if (!results.empty() && !busy) { refreshResults(); refreshPlot(); }
}
void MainWindow::setWorkspaceMode(int mode) {
  if (mode < 0 || mode > 2 || mode == workspaceMode) return;
  if (workspaceMode == 0) {
    normalSplitState = analysisSplit->saveState();
    normalHorizontalState = horizontalSplit->saveState();
    normalChannelsVisible = channelsAction->isChecked();
    normalSettingsVisible = settingsAction->isChecked();
    savedWorkspaceTab = tabs->currentIndex();
  }
  workspaceMode = mode;
  tabs->setVisible(mode != 2);
  resultsPanel->setVisible(mode != 1);
  if (mode == 0) {
    channelsAction->setChecked(normalChannelsVisible);
    settingsAction->setChecked(normalSettingsVisible);
    horizontalSplit->restoreState(normalHorizontalState);
    analysisSplit->restoreState(normalSplitState);
    tabs->setCurrentIndex(savedWorkspaceTab);
  } else {
    channelsAction->setChecked(false);
    settingsAction->setChecked(false);
    if (mode == 1) tabs->setCurrentIndex(0);
  }
  workspaceActions[mode]->setChecked(true);
  if (mode == 2) table->setFocus();
  else plot->setFocus();
  // Resize the same widgets: retain selection, axes and calculated results.
}
void MainWindow::toggleFullscreen() {
  if (isFullScreen()) {
    if (fullscreenWasMaximized) {
      showMaximized();
    } else {
      // Cocoa's native fullscreen transition can return a different window
      // size after showNormal(). Restore the actual pre-fullscreen geometry.
      const QRect restore = fullscreenNormalGeometry;
      showNormal();
      if (restore.isValid()) {
        setGeometry(restore);
        // Also restore after the event loop processes the platform state
        // transition. This is deliberately a single deferred correction.
        QTimer::singleShot(0, this, [this, restore] {
          if (!isFullScreen() && !isMaximized() &&
              fullscreenNormalGeometry == restore)
            setGeometry(restore);
        });
#ifdef Q_OS_MACOS
        // Cocoa's fullscreen Space closes asynchronously. The synchronous
        // and next-event-loop geometry restores can be overwritten by the
        // native window-transition callback. Apply one final correction after
        // the native transition, but only if this is still the same request.
        QTimer::singleShot(1600, this, [this, restore] {
          if (!isFullScreen() && !isMaximized() &&
              fullscreenNormalGeometry == restore &&
              geometry() != restore)
            setGeometry(restore);
        });
#endif
      }
    }
  } else {
    fullscreenWasMaximized = isMaximized();
    // Refresh on every entry, including maximized -> fullscreen. Never reuse
    // a normal rectangle from an earlier fullscreen session.
    fullscreenNormalGeometry = fullscreenWasMaximized ? normalGeometry() : geometry();
    showFullScreen();
  }
  fullscreenAction->setChecked(isFullScreen());
}
void MainWindow::resetWorkspaceLayout() {
  setWorkspaceMode(0);
  channelsAction->setChecked(true);
  settingsAction->setChecked(true);
  channelPanel->show(); settingsPanel->show();
  horizontalSplit->setSizes({250, 1160});
  analysisSplit->setSizes({560, 260});
  tableTextSize->setCurrentIndex(1);
}
void MainWindow::restoreWorkspaceLayout() {
  QSettings prefs(QSettings::IniFormat, QSettings::UserScope, "SParamView", QCoreApplication::applicationName());
  prefs.beginGroup("workspace/v1");
  channelsAction->setChecked(prefs.value("channels", true).toBool());
  settingsAction->setChecked(prefs.value("settings", true).toBool());
  channelPanel->setVisible(channelsAction->isChecked());
  settingsPanel->setVisible(settingsAction->isChecked());
  auto restore = [&](QSplitter *split, const char *key) {
    auto values = prefs.value(key).toList();
    if (values.size() != 2) return;
    int first = values[0].toInt(), second = values[1].toInt();
    if (first >= 50 && second >= 50 && first <= 10000 && second <= 10000)
      split->setSizes({first, second});
  };
  restore(horizontalSplit, "horizontal"); restore(analysisSplit, "vertical");
  int index = tableTextSize->findData(prefs.value("tablePixels", 14).toInt());
  tableTextSize->setCurrentIndex(index < 0 ? 1 : index);
  setResultsTextSize(tableTextSize->currentData().toInt());
}
void MainWindow::saveWorkspaceLayout() {
  // Save the user's split layout, never the temporary focus/fullscreen mode.
  int mode = workspaceMode;
  if (mode != 0) setWorkspaceMode(0);
  QSettings prefs(QSettings::IniFormat, QSettings::UserScope, "SParamView", QCoreApplication::applicationName());
  prefs.beginGroup("workspace/v1");
  prefs.setValue("channels", channelsAction->isChecked());
  prefs.setValue("settings", settingsAction->isChecked());
  auto save = [&](QSplitter *split, const char *key) {
    auto sizes = split->sizes();
    if (sizes.size() == 2 && sizes[0] >= 50 && sizes[1] >= 50)
      prefs.setValue(key, QVariantList{sizes[0], sizes[1]});
  };
  save(horizontalSplit, "horizontal"); save(analysisSplit, "vertical");
  prefs.setValue("tablePixels", tableTextSize->currentData());
}
MainWindow::~MainWindow() {
  // The deferred reaper owns no MainWindow state. Join it before private
  // session cleanup so our own registry acquisition cannot race it.
  if (startupCleanupStarted) startupCleanup.waitForFinished();
  // Shutdown channel workers before destroying QFutureWatchers and source caches.
  analysisWindows.reset();
  if (viewControl) viewControl->cancelled = true;
  viewPool.waitForDone();
  if (control)
    control->cancelled = true;
  taskPool.waitForDone();
  // Finished QFutureWatchers may still have deferred deletion queued. Their
  // completion functors can retain Revisions with open Windows file handles.
  for (auto *watcher : findChildren<QFutureWatcherBase *>())
    delete watcher;
  // CacheFile objects are owned by revisions and jobs; release every handle
  // before deleting Windows-mapped and POSIX-mapped backing files.
  lastJobs.clear();
  lastRevisions.clear();
  revisions.clear();
  workspaceCache.reset();
  if (!cacheSession.cleanup())
    qWarning() << "SParamView: private cache will be retried on next launch";
}
void MainWindow::error(const QString &text) {
  QMessageBox::warning(this, "SParamView", sparamview::ui_language::diagnosticText(text,sparamview::ui_language::current(this)));
}
void MainWindow::task(std::function<void(si::Control *)> work,
                      std::function<void()> done, TaskUi ui) {
  if (busy)
    return;
  ++viewGeneration;
  pendingView.reset();
  if (viewControl) viewControl->cancelled = true;
  busy = true;
  if(analysisWindows)analysisWindows->scheduler().setExportSuspended(true);
  body->setEnabled(false);
  menuBar()->setEnabled(false);
  progress->setValue(0);
  progress->show();
  cancelButton->setEnabled(true);
  cancelButton->show();
  control = std::make_shared<si::Control>();
  auto state = control;
  state->progress = [this](double f, const std::string &text) {
    QMetaObject::invokeMethod(
        this,
        [this, f, text] {
          progress->setValue(int(f * 1000));
          sparamview::ui_language::status(statusBar(),qs(text));
        },
        Qt::QueuedConnection);
  };
  auto failure = std::make_shared<QString>();
  auto watcher = new QFutureWatcher<void>(this);
  const auto complete = [this, watcher, failure, done, state, ui] {
            mapping03217a::Scope callback("worker_finished_callback_inclusive");
            mapping03217a::Scope restore("worker_gui_restore");
            busy = false;
            // Each review dialog is owned by the main window, outside body.
            // Keep the workspace disabled across the entire batch instead of
            // re-enabling and repainting all its controls behind each modal.
            if (ui == TaskUi::Normal) body->setEnabled(true);
            // Keep the Cocoa menu locked across chained loads too. The
            // progress Cancel control is independent of the menu and body.
#ifdef Q_OS_MACOS
            if (ui == TaskUi::Normal)
#endif
              menuBar()->setEnabled(true);
            progress->hide();
            cancelButton->hide();
            watcher->deleteLater();
            sparamview::ui_language::status(statusBar(),state->cancelled ? "Cancelled · Ready" : "Ready");
            restore.finish();
            if (!failure->isEmpty())
              error(*failure);
            else if (!state->cancelled && done)
              done();
            // A chained batch load keeps admission suspended until its final task.
            // This also restores the workspace on failure or progress cancellation.
            if (!busy && ui == TaskUi::BatchImport) {
              body->setEnabled(true);
#ifdef Q_OS_MACOS
              menuBar()->setEnabled(true);
#endif
            }
            if(!busy && analysisWindows)analysisWindows->scheduler().setExportSuspended(false);
          };
#ifdef Q_OS_MACOS
  if (ui == TaskUi::BatchImport) {
    // A queued completion can still enter the next native modal while
    // dispatching posted events from the preceding dialog. Return to Cocoa
    // first. Keep busy, cancellation and export suspension live until then.
    connect(watcher, &QFutureWatcher<void>::finished, this, [this, complete] {
      QTimer::singleShot(1, this, complete);
    }, Qt::QueuedConnection);
  } else
#endif
  {
    connect(watcher, &QFutureWatcher<void>::finished, this, complete,
            ui == TaskUi::BatchImport ? Qt::QueuedConnection : Qt::AutoConnection);
  }
  taskPool.setMaxThreadCount(1);
  taskPool.setExpiryTimeout(-1);
  future = QtConcurrent::run(&taskPool, [work, state, failure] {
    try {
      work(state.get());
    } catch (const si::Cancelled &) {
      state->cancelled = true;
    } catch (const std::exception &e) {
      *failure = qs(e.what());
    } catch (...) {
      *failure = "Unexpected operation failure";
    }
  });
  watcher->setFuture(future);
}
