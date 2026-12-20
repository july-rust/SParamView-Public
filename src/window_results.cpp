#include "window_internal.hpp"

namespace {
// Construct presentation data before inserting items into the table model.
QString resultPresentationTooltip(const si::Result &r,sparamview::ui_language::Language language) {
    auto tip=sparamview::ui_language::diagnosticText(qs(r.note),language)+"\n"+
        sparamview::ui_language::menuText("Worst margin at ",language)+
        num(r.marginX*(r.metric==si::Metric::TDR?1e9:1e-9),6)+
        (r.metric==si::Metric::TDR?" ns":" GHz")+"\n"+
        sparamview::ui_language::menuText(qs(r.direction),language);
    if((r.metric==si::Metric::RL||r.metric==si::Metric::IL)&&!std::isnan(r.directionDelta))
      tip+="\n"+sparamview::ui_language::menuText("Max directional Δ: ",language)+num(r.directionDelta,4)+" dB @ "+num(r.directionDeltaX*1e-9,6)+" GHz";
    return tip;
}
QString resultPresentationUnit(const si::Result &r,sparamview::ui_language::Language language) {
  return r.metric==si::Metric::TDR
    ?sparamview::ui_language::menuText(qs(si::name(r.termination,r.parameter.starts_with("Sdd"))),language)+(r.reflection?" / rho":" / ohm")
    :QStringLiteral("dB");
}
}
void MainWindow::refreshResults() {
  mapping03217a::Scope timing03217a("refreshResults");
  QString sort = rankBox->currentIndex() == 0 ? "Margin" : rankBox->currentIndex() == 1 ? "Value" : rankBox->currentIndex() == 2 ? "Channel" : "Result";
  si::rankResults(results, ss(sort)); resultRows.clear();
  const auto activeRevision = activeRevisionName();
  for (size_t i=0;i<results.size();++i)
    if (results[i].revision == activeRevision &&
        (directionMode==2 || results[i].reverse==(directionMode==1)))
      resultRows.push_back(i);
  const auto language=sparamview::ui_language::current(this);
  QSignalBlocker block(table);
  const bool allWidthsDirty=resultColumnSizingDirty || table->rowCount()!=int(resultRows.size());
  std::vector<bool> columnWidthsDirty(size_t(table->columnCount()),allWidthsDirty);
  table->setRowCount(int(resultRows.size())); std::vector<std::string> statuses; int ng=0,na=0,ok=0;
  for (size_t rowIndex=0; rowIndex<resultRows.size(); ++rowIndex) {
    auto &r=results[resultRows[rowIndex]]; statuses.push_back(r.status); if(r.status=="NG")++ng; else if(r.status=="OK")++ok; else ++na;
    QStringList row{qs(r.channel),qs(r.revision),sparamview::ui_language::menuText(qs(si::name(r.metric)),language),qs(r.parameter),num(r.worst),num(r.worstX*(r.metric==si::Metric::TDR?1e9:1e-9),4),num(r.margin),(r.metric==si::Metric::RL||r.metric==si::Metric::IL)?num(r.directionDelta):"",(r.metric==si::Metric::RL||r.metric==si::Metric::IL)?num(r.directionDeltaX*1e-9,4):"",qs(r.status),qs(r.aggressor),qs(r.quality),resultPresentationUnit(r,language)};
    const auto tip=resultPresentationTooltip(r,language);
    const QBrush background=r.status=="NG"?QBrush(QColor("#fff0f1")):QBrush();
    const QBrush statusForeground(r.status=="NG"?QColor("#c6374a"):
                                  r.status=="OK"?QColor("#00856c"):QColor("#6d7f94"));
    for(int j=0;j<row.size();++j) {
      const QBrush foreground=j==9?statusForeground:QBrush();
      const auto *existing=table->item(int(rowIndex),j);
      if(!existing || existing->text()!=row[j]) columnWidthsDirty[size_t(j)]=true;
      // Unchanged cells need neither allocation nor a model notification.
      // Replace changed cells as before, including clearing old status colors.
      if(existing && existing->text()==row[j] && existing->toolTip()==tip &&
         existing->background()==background && existing->foreground()==foreground)
        continue;
      auto *newResultCell=new QTableWidgetItem(row[j]);
      newResultCell->setToolTip(tip);
      if(background.style()!=Qt::NoBrush)newResultCell->setBackground(background);
      if(foreground.style()!=Qt::NoBrush)newResultCell->setForeground(foreground);
      table->setItem(int(rowIndex),j,newResultCell);
    }
  }
  // Qt content sizing traverses model cells and queries style/font metrics.
  // Recalculate only when displayed text, row count or localized headers change.
  for(int col=0;col<table->columnCount();++col)
    if(col!=3 && columnWidthsDirty[size_t(col)]) table->resizeColumnToContents(col);
  if(table->columnWidth(3)!=160) table->setColumnWidth(3,160);
  resultColumnSizingDirty=false;
  sparamview::ui_language::message(summary,"Overall %1   ·   OK %2   NG %3   N/A %4",{qs(si::overall(statuses)),QString::number(ok),QString::number(ng),QString::number(na)});
}
// Re-render presentation in place: no sorting, row reconstruction, selection
// changes, analysis generation changes or changes to the canonical Result.
void MainWindow::refreshResultLanguage() {
  resultColumnSizingDirty=true;
  const QSignalBlocker block(table);
  const auto language=sparamview::ui_language::current(this);
  for(int rowIndex=0;rowIndex<table->rowCount() && size_t(rowIndex)<resultRows.size();++rowIndex) {
    const auto index=resultRows[size_t(rowIndex)];
    if(index>=results.size()) continue;
    const auto &r=results[index];
    const auto tip=resultPresentationTooltip(r,language);
    if(auto *item=table->item(rowIndex,2))
      item->setText(sparamview::ui_language::menuText(qs(si::name(r.metric)),language));
    if(r.metric==si::Metric::TDR)
      if(auto *item=table->item(rowIndex,12))
        item->setText(resultPresentationUnit(r,language));
    for(int col=0;col<table->columnCount();++col)
      if(auto *item=table->item(rowIndex,col)) item->setToolTip(tip);
  }
}
void MainWindow::showMetric(si::Metric m) {
  displayed = m;
  { QSignalBlocker block(metricView); metricView->setCurrentIndex(int(m)); }
  for (int i=0;i<5;++i) metricButtons[i]->setChecked(i==int(m));
  plot->resetView();
  refreshPlot();
  tabs->setCurrentIndex(0);
}
const si::Job *MainWindow::jobFor(const si::Result &r) const {
  for (auto &j : lastJobs) {
    const bool reverse = j.reverse.value_or(lastSettings.reverse);
    if (j.metric == r.metric && j.termination == r.termination && j.victim.id == r.channelId && j.revision == r.revision && reverse == r.reverse && (j.aggressor ? j.aggressor->id : "") == r.aggressorId) return &j;
  }
  return nullptr;
}
