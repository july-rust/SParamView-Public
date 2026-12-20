#include "window_internal.hpp"

bool MainWindow::selftest(const QString &examples, const QString &output) {
  QDir().mkpath(output);
  if (examples == "@packaged")
    loadDemo();
  else
    loadProject(examples + "/demo.siproject");
  QElapsedTimer timer;
  timer.start();
  while (busy && timer.elapsed() < 120000)
    QApplication::processEvents(QEventLoop::AllEvents, 50);
  if (busy || revisions.size() != 2)
    throw si::Error("GUI project load failed");
  run(settings.quick);
  while (busy && timer.elapsed() < 120000)
    QApplication::processEvents(QEventLoop::AllEvents, 50);
  if (busy || results.size() != 144)
    throw si::Error("GUI Quick Analysis result count mismatch: " +
                    std::to_string(results.size()));
  auto saveProtectedPng = [&](const QString &p, const QImage &image) {
    savePngFile(p, image, nullptr, protectedOutputPaths());
  };
  showMetric(si::Metric::RL);
  QApplication::processEvents();
  saveProtectedPng(output + "/SParamView_screen.png", grab().toImage());
  saveProtectedPng(output + "/SParamView_graph.png", graphImage(plot->snapshot));
  auto snapshot = plot->snapshot;
  ReportOptions options;
  options.raw = true;
  si::Control c;
  writeReport(output + "/SParamView_sample.xlsx", results, lastRevisions,
              lastSettings, projectName, options, lastJobs, snapshot, &c,
              cacheSession.path(), protectedOutputPaths());
  compareRevisions();
  while (busy && timer.elapsed() < 120000)
    QApplication::processEvents(QEventLoop::AllEvents, 50);
  if (compareTable->rowCount() != 4)
    throw si::Error("Revision compare GUI test failed");
  displayed = si::Metric::NEXT;
  compareRevisions();
  while (busy && timer.elapsed() < 120000)
    QApplication::processEvents(QEventLoop::AllEvents, 50);
  if (compareTable->rowCount() != 12)
    throw si::Error("Crosstalk revision matching workflow failed");
  si::requireSafeOutput(fp(output + "/roundtrip.siproject"), protectedOutputPaths());
  projectPath = output + "/roundtrip.siproject";
  saveProject();
  loadProject(projectPath);
  while (busy && timer.elapsed() < 120000)
    QApplication::processEvents(QEventLoop::AllEvents, 50);
  if (busy || revisions.size() != 2 || revisions[0].channels.size() != 4 ||
      !settings.rl.enabled)
    throw si::Error("Project roundtrip failed");
  dirty = false;
  return true;
}

bool MainWindow::validateProject(const QString &project,
                                 const QString &output) {
  // Exercise a real window with a project and a writable artifact directory.
  // Loading replaces the window state. Pump events while pending work settles
  // and propagate timeouts so a partial run cannot pass validation.
  QDir().mkpath(output);
  QElapsedTimer total;
  total.start();
  auto settle = [&] {
    while ((busy || viewRunning) && total.elapsed() < 600000)
      QApplication::processEvents(QEventLoop::AllEvents, 50);
    if (busy || viewRunning)
      throw si::Error("Project validation timeout");
    QApplication::processEvents();
  };
  loadProject(project);
  settle();
  if (revisions.empty())
    throw si::Error("Project did not load");
  auto saveProtectedPng = [&](const QString &p, const QImage &image) {
    savePngFile(p, image, nullptr, protectedOutputPaths());
  };
  run(settings.quick);
  settle();
  if (results.empty())
    throw si::Error("No analysis results");
  QJsonObject log{{"application", si::version},
                  {"project", projectName},
                  {"revisions", int(revisions.size())},
                  {"results", int(results.size())}};
  QJsonArray values;
  for (const auto &r : results) {
    values.append(QJsonObject{{"channel", qs(r.channel)},
                              {"revision", qs(r.revision)},
                              {"metric", qs(si::name(r.metric))},
                              {"parameter", qs(r.parameter)},
                              {"termination", int(r.termination)},
                              {"termination_name",qs(si::name(r.termination,r.parameter.starts_with("Sdd")))},
                              {"tdr_reflection",r.reflection},
                              {"direction", qs(r.direction)},
                              {"reverse", r.reverse},
                              {"direction_delta_db", r.directionDelta},
                              {"direction_delta_hz", r.directionDeltaX},
                              {"aggressor", qs(r.aggressor)},
                              {"worst", r.worst},
                              {"worst_x", r.worstX},
                              {"margin", r.margin},
                              {"status", qs(r.status)},
                              {"quality", qs(r.quality)},
                              {"note", qs(r.note)},
                              {"reference_ohm", r.referenceOhm},
                              {"minimum", r.minimum},
                              {"maximum", r.maximum}});
  }
  log["analysis"] = values;
  const auto roundtrip=settingsFromJson(settingsJson(settings));
  log["termination_settings_roundtrip"]=roundtrip.tdrTerminations==settings.tdrTerminations&&roundtrip.tdrReflection==settings.tdrReflection;
  for (auto metric : settings.quick) {
    showMetric(metric);
    settle();
    saveProtectedPng(output + "/" + qs(si::name(metric)) + ".png",
                graphImage(plot->snapshot));
  }
  if (qEnvironmentVariableIsSet("SI_VALIDATION_UI")) {
    QTimer::singleShot(100,this,[&]{
      if(auto dialog=qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
        saveProtectedPng(output+"/Termination_Dialog.png",dialog->grab().toImage());dialog->reject();
      }
    });
    chooseTerminations();
    showMetric(si::Metric::TDR);
    settle();
    saveProtectedPng(output + "/TDR_Application.png", grab().toImage());
    const auto full = graphXRange(plot->snapshot);
    auto y = graphYRange(plot->snapshot);
    plot->setView(0, .8e-9, y.first, y.second);
    saveProtectedPng(output + "/TDR_Navigation.png", grab().toImage());
    plot->fitView();
    log["tdr_start_fraction"] = (0-full.first)/(full.second-full.first);
    for (auto tool : findChildren<QToolButton *>())
      if (tool->text().startsWith("Advanced")) tool->setChecked(true);
    QApplication::processEvents();
    saveProtectedPng(output + "/Advanced_Application.png", grab().toImage());
    revisionBox->showPopup();
    QApplication::processEvents();
    saveProtectedPng(output + "/Revision_Popup.png", revisionBox->view()->window()->grab().toImage());
    revisionBox->hidePopup();
    auto menu = menuBar()->actions().front()->menu();
    menu->popup(mapToGlobal(QPoint(20,60)));
    QApplication::processEvents();
    saveProtectedPng(output + "/File_Menu.png", menu->grab().toImage());
    menu->hide();
    for (auto tool : findChildren<QToolButton *>())
      if (tool->text().startsWith("Advanced")) tool->setChecked(false);
  }
  showMetric(si::Metric::RL);
  settle();
  saveProtectedPng(output + "/Application.png", grab().toImage());
  ReportOptions options;
  options.raw = false;
  si::Control c;
  writeReport(output + "/Analysis.xlsx", results, lastRevisions, lastSettings,
              projectName, options, lastJobs, plot->snapshot, &c,
              cacheSession.path(), protectedOutputPaths());
  if (revisions.size() > 1) {
    QJsonObject comparisons;
    for (auto metric :
         {si::Metric::RL, si::Metric::IL, si::Metric::NEXT, si::Metric::FEXT}) {
      displayed = metric;
      compareRevisions();
      settle();
      QJsonArray rows;
      for (int i = 0; i < compareTable->rowCount(); ++i) {
        QJsonObject row;
        for (int j = 0; j < compareTable->columnCount(); ++j) {
          auto cell = compareTable->item(i, j);
          row[compareTable->horizontalHeaderItem(j)->text()] =
              cell ? cell->text() : "";
        }
        rows.append(row);
      }
      comparisons[qs(si::name(metric))] = rows;
    }
    log["comparisons"] = comparisons;
  }
  // Deterministic validation exports use the same trace/export path as Raw CSV.
  std::set<std::pair<int,bool>> exported;
  for(const auto &job:lastJobs) {
    const bool reverse=job.reverse.value_or(lastSettings.reverse);
    if(!exported.emplace(int(job.metric),reverse).second)continue;
    auto selected=lastSettings;selected.reverse=reverse;
    const auto trace=si::loadTrace(*job.cache,job.victim,job.metric,selected,
                                  job.aggressor?&*job.aggressor:nullptr,&c,job.termination);
    const auto name=qs(si::name(job.metric))+(reverse?"_reverse":"_forward")+".csv";
    si::exportRawCsv(fp(output+"/"+name),trace,job.metric,selected,&c,protectedOutputPaths());
  }
  log["raw_csv_exports"]=int(exported.size());
  const auto previousChannels=revisions.front().channels.size();
  const auto previousHash=revisions.front().cache->meta().sha256;
  si::requireSafeOutput(fp(output+"/roundtrip.siproject"), protectedOutputPaths());
  // Save and reopen a separate project before committing the validation log.
  // Earlier screenshots and exports may already exist if this step fails.
  projectPath=output+"/roundtrip.siproject";saveProject();
  if(dirty)throw si::Error("Validation project save failed");
  loadProject(projectPath);settle();
  if(revisions.empty()||!revisions.front().confirmed||
     revisions.front().channels.size()!=previousChannels||
     revisions.front().cache->meta().sha256!=previousHash)
    throw si::Error("Validation project roundtrip mismatch");
  log["project_roundtrip"]=true;
  log["elapsed_seconds"] = total.elapsed() / 1000.0;
  auto validationProtected = protectedOutputPaths();
  validationProtected.push_back(fp(project));
  ProtectedSaveFile file(output + "/Validation.json", validationProtected);
  const auto logBytes = QJsonDocument(log).toJson();
  if (!file.open(QIODevice::WriteOnly))
    throw si::Error("Validation log open failed");
  if (file.write(logBytes) != logBytes.size() || !file.commit())
    throw si::Error("Validation log commit failed");
  dirty = false;
  return true;
}
