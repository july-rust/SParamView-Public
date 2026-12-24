#include "si/exact_value.hpp"
#include "gui/window_geometry.hpp"
#include "ui_language.hpp"
#include "app.hpp"
#include <algorithm>
#include <cmath>
PlotWidget::PlotWidget(QWidget *parent) : QWidget(parent) {
  setMinimumSize(360, 180);
  setMouseTracking(true);
  setFocusPolicy(Qt::StrongFocus);
  setCursor(Qt::CrossCursor);
  settleTimer.setSingleShot(true);
  settleTimer.setInterval(160);
  connect(&settleTimer, &QTimer::timeout, this, [this] {
    if (rangeChanged) rangeChanged(snapshot.viewStart, snapshot.viewStop);
  });
}
PlotWidget::View PlotWidget::currentView() const {
  if (graphLayerValid()) return cachedView;
  auto [l,r] = graphXRange(snapshot);
  auto [b,t] = graphYRange(snapshot);
  return {l,r,b,t,snapshot.fitAll};
}
void PlotWidget::rememberView() {
  history.push_back({snapshot.viewStart, snapshot.viewStop,
                     snapshot.viewBottom, snapshot.viewTop, snapshot.fitAll});
  if (history.size() > 40) history.erase(history.begin());
}
void PlotWidget::invalidateGraph() { readout.hide(); graphLayer = {}; update(); }
bool PlotWidget::graphLayerValid() const {
  return cachedTheme == sparamview::theme::ThemeManager::current() &&
    !graphLayer.isNull() && cachedSize == size() && si::exactValue(cachedDpr, devicePixelRatioF()) &&
    si::sameViewBound(cachedAxes.left,snapshot.viewStart) && si::sameViewBound(cachedAxes.right,snapshot.viewStop) &&
    si::sameViewBound(cachedAxes.bottom,snapshot.viewBottom) && si::sameViewBound(cachedAxes.top,snapshot.viewTop);
}
void PlotWidget::notifyRange() { readout.hide(); update(); settleTimer.start(); }
void PlotWidget::resetView() {
  settleTimer.stop();
  snapshot.viewStart = snapshot.viewStop = snapshot.viewBottom = snapshot.viewTop = si::NaN;
  snapshot.fitAll = false;
  history.clear(); dragging = false; selection = {};
  invalidateGraph();
}
void PlotWidget::fitView() {
  rememberView();
  snapshot.viewStart = snapshot.viewStop = snapshot.viewBottom = snapshot.viewTop = si::NaN;
  snapshot.fitAll = true;
  invalidateGraph();
  notifyRange();
}
void PlotWidget::previousView() {
  if (history.empty()) return;
  auto v = history.back(); history.pop_back();
  snapshot.viewStart=v.left; snapshot.viewStop=v.right;
  snapshot.viewBottom=v.bottom; snapshot.viewTop=v.top; snapshot.fitAll=v.fitAll;
  invalidateGraph();
  notifyRange();
}
void PlotWidget::setView(double l, double r, double b, double t, bool remember) {
  if (!std::isfinite(l) || !std::isfinite(r) || r <= l) return;
  if (std::isfinite(b) != std::isfinite(t) || (std::isfinite(b) && t<=b)) return;
  if (snapshot.metric != si::Metric::TDR && l < 0) { r -= l; l=0; }
  if (remember) rememberView();
  snapshot.viewStart=l; snapshot.viewStop=r;
  snapshot.viewBottom=b; snapshot.viewTop=t; snapshot.fitAll=false;
  notifyRange();
}
void PlotWidget::setBoxZoom(bool enabled) { boxZoom=enabled; setCursor(enabled ? Qt::CrossCursor : Qt::OpenHandCursor); }
void PlotWidget::zoomAt(double factor, QPointF pixel, bool x, bool y) {
  if (snapshot.curves.empty()) return;
  const bool categoricalHeatmap =
      snapshot.heatmap && snapshot.metric != si::Metric::TDR;
  if (categoricalHeatmap) { x=true; y=false; }
  auto box=graphArea(rect(),snapshot); auto v=currentView();
  double fx=std::clamp((pixel.x()-box.left())/box.width(),0.,1.);
  double fy=std::clamp((box.bottom()-pixel.y())/box.height(),0.,1.);
  double cx=v.left+fx*(v.right-v.left), cy=v.bottom+fy*(v.top-v.bottom);
  double l=x ? cx+(v.left-cx)*factor : v.left;
  double r=x ? cx+(v.right-cx)*factor : v.right;
  // Numeric plots preserve the currently visible orthogonal axis when only
  // one axis is zoomed. A categorical heatmap keeps its automatic Y rows.
  double b=y ? cy+(v.bottom-cy)*factor
             : (categoricalHeatmap ? snapshot.viewBottom : v.bottom);
  double t=y ? cy+(v.top-cy)*factor
             : (categoricalHeatmap ? snapshot.viewTop : v.top);
  if (r-l < std::max(1e-18,std::abs(cx)*1e-12)) return;
  setView(l,r,b,t);
}
void PlotWidget::zoomBy(double factor) { zoomAt(factor,graphArea(rect(),snapshot).center(),true,false); }
void PlotWidget::wheelEvent(QWheelEvent *e) {
  if (!graphArea(rect(),snapshot).contains(e->position())) { e->ignore(); return; }
  const double delta=e->pixelDelta().isNull()?e->angleDelta().y():e->pixelDelta().y();
  if (delta==0) { e->ignore(); return; }
  const double steps=std::clamp(delta/120.0,-4.0,4.0);
  bool control=e->modifiers().testFlag(Qt::ControlModifier);
  bool shift=e->modifiers().testFlag(Qt::ShiftModifier);
  zoomAt(std::pow(.8,steps),e->position(),!control,control || shift);
  e->accept();
}
void PlotWidget::mousePressEvent(QMouseEvent *e) {
  if (e->button()!=Qt::LeftButton || snapshot.curves.empty() || !graphArea(rect(),snapshot).contains(e->position())) return;
  settleTimer.stop(); setFocus(); dragging=true; anchor=pointer=e->position();
  dragView=currentView(); selection={};
  dragBox=boxZoom || e->modifiers().testFlag(Qt::ShiftModifier);
  rememberView();
  if (dragBox) selection=QRectF(anchor,anchor);
  else setCursor(Qt::ClosedHandCursor);
  e->accept();
}
void PlotWidget::mouseMoveEvent(QMouseEvent *e) {
  auto box=graphArea(rect(),snapshot);pointer=e->position();pointerInside=box.contains(pointer);
  if (dragging) {
    if (dragBox)
      selection=QRectF(anchor,pointer).normalized().intersected(box);
    else {
      double dx=(pointer.x()-anchor.x())/box.width()*(dragView.right-dragView.left);
      double dy=(pointer.y()-anchor.y())/box.height()*(dragView.top-dragView.bottom);
      snapshot.viewStart=dragView.left-dx;snapshot.viewStop=dragView.right-dx;
      if (snapshot.metric!=si::Metric::TDR && snapshot.viewStart<0) {
        snapshot.viewStop-=snapshot.viewStart; snapshot.viewStart=0;
      }
      if (!snapshot.heatmap || snapshot.metric==si::Metric::TDR) {
        snapshot.viewBottom=dragView.bottom+dy;snapshot.viewTop=dragView.top+dy;
      }
    }
  }
  if (!dragging && pointerInside && !snapshot.curves.empty()) {
    auto v=currentView(); double x=v.left+(pointer.x()-box.left())/box.width()*(v.right-v.left);
    double scale=snapshot.metric==si::Metric::TDR?1e9:1e-9;
    QString text=QString::number(x*scale,'g',9)+(snapshot.metric==si::Metric::TDR?" ns":" GHz");
    if (snapshot.heatmap && snapshot.metric!=si::Metric::TDR) {
      size_t row=std::min(snapshot.curves.size()-1,size_t(std::max(0.,(pointer.y()-box.top())/box.height())*snapshot.curves.size()));
      const auto &curve=snapshot.curves[row];
      const auto &values=snapshot.margin?curve.heatMargin:curve.heatRaw;
      text+="  |  "+qs(curve.channel);
      if (!values.empty() && x>=curve.start && x<=curve.stop && curve.stop>curve.start) {
        size_t bin=std::min(values.size()-1,size_t((x-curve.start)/(curve.stop-curve.start)*values.size()));
        const double value = values[bin];
        if (std::isnan(value)) {
          text += "  N/A";
        } else {
          text += "  ";
          if (snapshot.margin && std::isfinite(value) && value > 0) text += "+";
          text += num(value,3) + " dB";
          if (snapshot.margin) text += value < 0 ? "  NG" : "  OK";
          text += snapshot.margin ? "  (cell worst margin)" : "  (cell worst value)";
        }
      } else {
        text += "  N/A";
      }
      if(cursorChanged)cursorChanged(text);
      readout.display(pointer,QString(text).replace("  |  ","\n"));
      update();return;
    }
    const si::Result *nearest=nullptr; double value=0,distance=1e100;
    for (const auto &c:snapshot.curves) {
      auto it=std::lower_bound(c.plotX.begin(),c.plotX.end(),x);
      if (it==c.plotX.end() || x<c.plotX.front()) continue;
      size_t k=size_t(it-c.plotX.begin()); double y=c.plotY[k];
      if (k>0 && !si::exactValue(*it, x)) y=c.plotY[k-1]+(c.plotY[k]-c.plotY[k-1])*(x-c.plotX[k-1])/(c.plotX[k]-c.plotX[k-1]);
      if (!std::isfinite(y)) continue;
      double py=box.bottom()-(y-v.bottom)/(v.top-v.bottom)*box.height();
      if (std::abs(py-pointer.y())<distance) { nearest=&c;value=y;distance=std::abs(py-pointer.y()); }
    }
    if (nearest) {
      text += "  |  " + qs(nearest->channel); if(snapshot.bothDirections) text += nearest->reverse ? " F→N" : " N→F"; text += "  " + num(value,3) + (snapshot.metric==si::Metric::TDR?(snapshot.settings.tdrReflection?" ρ":" Ω"):" dB") + "  (linear interpolation)";
      if(snapshot.bothDirections&&(snapshot.metric==si::Metric::RL||snapshot.metric==si::Metric::IL)){auto sameLogical=[&](const si::Result &other){return other.reverse!=nearest->reverse&&other.revision==nearest->revision&&other.channelId==nearest->channelId&&other.aggressorId==nearest->aggressorId&&other.termination==nearest->termination;};auto sample=[&](const si::Result &curve)->double{if(curve.plotX.empty()||x<curve.plotX.front()||x>curve.plotX.back())return si::NaN;auto it=std::lower_bound(curve.plotX.begin(),curve.plotX.end(),x);size_t k=size_t(it-curve.plotX.begin());if(k==0||it==curve.plotX.end()||*it==x)return curve.plotY[std::min(k,curve.plotY.size()-1)];return curve.plotY[k-1]+(curve.plotY[k]-curve.plotY[k-1])*(x-curve.plotX[k-1])/(curve.plotX[k]-curve.plotX[k-1]);};auto other=std::find_if(snapshot.curves.begin(),snapshot.curves.end(),sameLogical);if(other!=snapshot.curves.end()){double paired=sample(*other);if(std::isfinite(paired)&&std::isfinite(value))text += "  |  Δ"+QString(snapshot.metric==si::Metric::IL?"IL ":"RL ")+num(std::abs(value-paired),3)+" dB";}}
    }
    if (cursorChanged) cursorChanged(text);
    QString detail=QString(text).replace("  |  ","\n");
    if(nearest) {
      if(snapshot.metric==si::Metric::TDR) {
        if(!snapshot.settings.tdrReflection && nearest->targetOhm>0)
          detail+="\nZ₀ "+num(nearest->targetOhm)+" Ω    ΔZ "+num(value-nearest->targetOhm)+" Ω";
      } else {
        const auto &limit=snapshot.settings.limit(snapshot.metric);
        if(limit.enabled && (limit.points.empty() ||
            (x>=limit.points.front().first && x<=limit.points.back().first))) {
          const double threshold=limit.at(x);
          const double margin=snapshot.metric==si::Metric::IL?value-threshold:threshold-value;
          if(std::isfinite(margin))
            detail+="\nLimit "+num(threshold)+" dB    Margin "+num(margin)+" dB";
        }
      }
    }
    readout.display(pointer,detail);
  } else {
    readout.hide();
    if(cursorChanged) cursorChanged({});
  }
  update();
}
void PlotWidget::mouseReleaseEvent(QMouseEvent *e) {
  if (!dragging || e->button()!=Qt::LeftButton) return;
  dragging=false;
  auto box=graphArea(rect(),snapshot);
  if (selection.width()>6 && selection.height()>6) {
    auto v=dragView;
    double l=v.left+(selection.left()-box.left())/box.width()*(v.right-v.left);
    double r=v.left+(selection.right()-box.left())/box.width()*(v.right-v.left);
    double b=v.bottom+(box.bottom()-selection.bottom())/box.height()*(v.top-v.bottom);
    double t=v.bottom+(box.bottom()-selection.top())/box.height()*(v.top-v.bottom);
    const bool heat=snapshot.heatmap && snapshot.metric!=si::Metric::TDR;
    setView(l,r,heat?si::NaN:b,heat?si::NaN:t,false);
  }
  selection={};setCursor(boxZoom?Qt::CrossCursor:Qt::OpenHandCursor);notifyRange();
}
void PlotWidget::mouseDoubleClickEvent(QMouseEvent *e) {
  dragging=false; selection={};
  auto box=graphArea(rect(),snapshot);
  if (!box.contains(e->position())) { fitView();return; }
  if (snapshot.metric==si::Metric::TDR) { zoomAt(.5,e->position(),true,false);return; }
  auto [l,r]=graphXRange(snapshot);
  double x=l+(e->position().x()-box.left())/box.width()*(r-l);
  if (markerAdded && x>=0) markerAdded(x);
}
void PlotWidget::leaveEvent(QEvent *) { pointerInside=false; if(cursorChanged)cursorChanged({});update(); }
void PlotWidget::keyPressEvent(QKeyEvent *e) {
  if (e->key()==Qt::Key_Home) fitView();
  else if (e->key()==Qt::Key_Backspace) previousView();
  else if (e->key()==Qt::Key_Plus || e->key()==Qt::Key_Equal) zoomBy(.8);
  else if (e->key()==Qt::Key_Minus) zoomBy(1.25);
  else if (e->key()==Qt::Key_Escape) { dragging=false;selection={};update(); }
  else if (e->key()==Qt::Key_Left || e->key()==Qt::Key_Right) {
    auto v=currentView();double d=(v.right-v.left)*.15*(e->key()==Qt::Key_Left?-1:1);
    setView(v.left+d,v.right+d,snapshot.viewBottom,snapshot.viewTop);
  } else QWidget::keyPressEvent(e);
}
void PlotWidget::contextMenuEvent(QContextMenuEvent *e) {
  QMenu menu(this);
  menu.addAction(sparamview::ui_language::textFor(this, "Fit All"),this,[this]{fitView();});
  menu.addAction(sparamview::ui_language::textFor(this, "Previous View"),this,[this]{previousView();});
  menu.addAction(sparamview::ui_language::textFor(this, "Zoom In"),this,[this]{zoomBy(.8);});
  menu.addAction(sparamview::ui_language::textFor(this, "Axis Limits..."),this,[this]{editAxes();});
  menu.exec(e->globalPos());
}
void PlotWidget::editAxes() {
  if (snapshot.curves.empty()) return;
  auto v=currentView();double scale=snapshot.metric==si::Metric::TDR?1e9:1e-9;
  QDialog dialog(this);dialog.setObjectName("plotAxisLimitsDialog");dialog.setWindowTitle(sparamview::ui_language::textFor(this, "Plot Axis Limits"));QVBoxLayout outer(&dialog);QFormLayout layout(sparamview::geometry::scrollBody(&outer));
  QDoubleSpinBox l,r,b,t;
  for (auto p:{&l,&r,&b,&t}) { p->setDecimals(9);p->setRange(-1e12,1e12); }
  l.setValue(v.left*scale);r.setValue(v.right*scale);b.setValue(v.bottom);t.setValue(v.top);
  QString x=snapshot.metric==si::Metric::TDR?" [ns]":" [GHz]";
  layout.addRow(sparamview::ui_language::textFor(this, "X Start")+x,&l);layout.addRow(sparamview::ui_language::textFor(this, "X Stop")+x,&r);
  layout.addRow(sparamview::ui_language::textFor(this, "Y Minimum"),&b);layout.addRow(sparamview::ui_language::textFor(this, "Y Maximum"),&t);
  QCheckBox automatic(sparamview::ui_language::textFor(this, "Auto Y Range"));automatic.setChecked(!std::isfinite(snapshot.viewBottom));layout.addRow(&automatic);
  if(snapshot.heatmap && snapshot.metric!=si::Metric::TDR) { b.setEnabled(false);t.setEnabled(false);automatic.setChecked(true);automatic.setEnabled(false); }
  QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);outer.addWidget(&buttons);sparamview::ui_language::localizeButtons(&buttons,this);
  connect(&buttons,&QDialogButtonBox::accepted,&dialog,[&]{
    if(r.value()<=l.value() || (!automatic.isChecked() && t.value()<=b.value())) { QMessageBox::warning(&dialog,sparamview::ui_language::textFor(this, "Invalid Axis Range"),sparamview::ui_language::textFor(this, "The upper limit must be greater than the lower limit."));return; }
    dialog.accept();
  });
  connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
  sparamview::geometry::prepareDialog(dialog,QSize(440,320));
  if(dialog.exec()==QDialog::Accepted) setView(l.value()/scale,r.value()/scale,automatic.isChecked()?si::NaN:b.value(),automatic.isChecked()?si::NaN:t.value());
}
void PlotWidget::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  invalidateGraph();
  if (snapshot.metric != si::Metric::TDR || snapshot.curves.empty() ||
      !rangeChanged)
    return;
  const bool reduced = std::any_of(
      snapshot.curves.begin(), snapshot.curves.end(),
      [](const auto &curve) { return !curve.plotComplete; });
  if (!reduced)
    return;
  const int newWidth = event->size().width();
  if (tdrDetailWidth != 0 && std::abs(newWidth - tdrDetailWidth) < 192)
    return;
  tdrDetailWidth = newWidth;
  QTimer::singleShot(0, this, [this] {
    if (snapshot.metric == si::Metric::TDR && rangeChanged &&
        std::any_of(snapshot.curves.begin(), snapshot.curves.end(),
                    [](const auto &curve) { return !curve.plotComplete; }))
      rangeChanged(snapshot.viewStart, snapshot.viewStop);
  });
}
void PlotWidget::paintEvent(QPaintEvent *) {
  if (!graphLayerValid()) {
    cachedSize = size(); cachedDpr = devicePixelRatioF();
    cachedAxes = {snapshot.viewStart,snapshot.viewStop,snapshot.viewBottom,snapshot.viewTop};
    auto [l,r] = graphXRange(snapshot); auto [b,t] = graphYRange(snapshot);
    cachedView = {l,r,b,t};
    graphLayer = QPixmap((QSizeF(size()) * cachedDpr).toSize());
    graphLayer.setDevicePixelRatio(cachedDpr);
    cachedTheme = sparamview::theme::ThemeManager::current();
    const auto colors = sparamview::theme::ThemeManager::colors(cachedTheme);
    QPainter layer(&graphLayer);
    paintGraph(layer, rect(), snapshot, true, &colors);
    ++renderCount;
  }
  QPainter p(this);p.drawPixmap(0,0,graphLayer);
  auto box=graphArea(rect(),snapshot);p.setClipRect(box);
  if (!pointerInside && selection.isEmpty()) return;
  const auto colors = sparamview::theme::ThemeManager::colors(cachedTheme);
  if (pointerInside && !snapshot.curves.empty() && !dragging) {
    sparamview::drawCursorGuide(p, QLineF(pointer.x(), box.top(), pointer.x(), box.bottom()),
                                colors.ink, colors.canvas);
    if (!snapshot.heatmap || snapshot.metric == si::Metric::TDR)
      sparamview::drawCursorGuide(p, QLineF(box.left(), pointer.y(), box.right(), pointer.y()),
                                  colors.ink, colors.canvas);
  }
  if (!selection.isEmpty()) {
    p.setPen(QPen(colors.accent, 2, Qt::DashLine));
    p.setBrush(Qt::NoBrush);
    p.drawRect(selection);
  }
}
