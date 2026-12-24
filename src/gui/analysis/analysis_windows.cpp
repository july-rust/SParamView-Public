#include "si/exact_value.hpp"
#include "../window_geometry.hpp"
#include "../../ui_language.hpp"
#include "../../user_preferences.hpp"
#include "../../protected_save_file.hpp"
#include "gui/analysis/analysis_windows.hpp"
#include "plot_axis.hpp"
#include "eye_raster.hpp"
#include "../theme_manager.hpp"
#include <QStyle>
#include "../../plot_readout.hpp"
#include <algorithm>
#include <array>
#include <QFontMetrics>
#include <QCoreApplication>
#include <vector>
#include <cmath>
#include <QPainter>
#include <QPainterPath>
#include <QSaveFile>
#include <QStatusBar>
#include <QFileDialog>
#include <QTextStream>
#include <QElapsedTimer>
#include <QDebug>
#include <charconv>
#include <QScreen>
#include <QCursor>
#include <QWindow>
#include <QShowEvent>
#include <QResizeEvent>
#include <QGridLayout>
#include <QVariant>
#include <QPixmap>
#include <QtMath>
#include <exception>
#include <stdexcept>
#include <utility>
#include <QFileInfo>
#include <QMap>
#include <iostream>
#include <sstream>
#include <iomanip>

namespace si::gui {
namespace {
constexpr bool isReleaseFeature(Feature feature) noexcept {
  return feature == Feature::Ild || feature == Feature::Icn || feature == Feature::Eye;
}
// Export identity is built from resolved worker inputs, not pre-Auto widgets.
std::string resolvedNumber(double value) {
  return QString::number(value,'g',17).toStdString();
}
std::string resolvedChannel(const std::string &id,bool reverse) {
  // Hex encoding is unambiguous even for labels containing delimiters.
  return "victim_hex="+QByteArray::fromStdString(id).toHex().toStdString()+
    "|reverse="+(reverse?"1":"0");
}
std::string resolvedIld(const std::string &id,bool reverse,
                        const si::channel::IldSettings &s,bool automatic) {
  return resolvedChannel(id,reverse)+"|start_hz="+resolvedNumber(s.startHz)+
    "|stop_hz="+resolvedNumber(s.stopHz)+"|fit="+std::to_string(int(s.model))+
    (automatic?"|AUTO_ILD":"|MANUAL_ILD");
}
std::string resolvedIcn(const std::string &id,bool reverse,
                        const si::channel::IcnSettings &s,
                        const std::vector<std::pair<std::string,si::channel::IcnEnd>> &paths,
                        bool rss,bool automatic) {
  auto key=resolvedChannel(id,reverse)+"|start_hz="+resolvedNumber(s.startHz)+
    "|stop_hz="+resolvedNumber(s.stopHz)+"|baud="+resolvedNumber(s.symbolRateHz)+
    "|vpp_v="+resolvedNumber(s.txPeakToPeakV)+"|rise_s="+resolvedNumber(s.riseTimeSeconds)+
    "|rx_hz="+resolvedNumber(s.rxBandwidthHz)+"|rss="+(rss?"1":"0");
  for(const auto &path:paths)
    key+="|path_hex="+QByteArray::fromStdString(path.first).toHex().toStdString()+
      (path.second==si::channel::IcnEnd::Next?":NEXT":":FEXT");
  return key+(automatic?"|AUTO_ICN":"|MANUAL_ICN");
}
std::string resolvedEye(const std::string &id,bool reverse,
                        const si::channel::EyeSettings &s,bool automatic) {
  const auto &e=s.electrical;
  auto key=resolvedChannel(id,reverse)+"|mode="+std::to_string(int(s.mode))+
    "|pattern="+std::to_string(int(s.pattern))+"|rate_hz="+resolvedNumber(s.bitRateHz)+
    "|reference_hz="+resolvedNumber(s.referenceFrequencyHz)+
    "|cap_hz="+resolvedNumber(s.analysisStopHz)+"|fft="+std::to_string(s.fftLength)+
    "|samples_per_ui="+std::to_string(s.samplesPerUI)+"|tx_low_v="+resolvedNumber(e.txLowV)+
    "|tx_high_v="+resolvedNumber(e.txHighV)+"|tx_ohm="+resolvedNumber(e.txSourceOhm)+
    "|rx_ohm="+resolvedNumber(e.rxTerminationOhm)+"|threshold_v="+resolvedNumber(e.rxThresholdV)+
    "|rx_min_v="+resolvedNumber(e.rxInputMinimumV)+"|rx_max_v="+resolvedNumber(e.rxInputMaximumV)+
    "|dc_consent="+(s.acceptLimitedDc?"1":"0")+"|bits=";
  for(auto bit:s.customBits)key+=bit?'1':'0';
  return key+(automatic?"|AUTO_PREVIEW_ASSUMED_MATCHED_400mVpp":"|MANUAL");
}
struct EyeExportField {
  QString key;
  QString value;
  bool quote = false;
};
std::vector<EyeExportField> eyeExportFields(const si::channel::EyeData &d, QString applicationVersion) {
  const auto number=[](double value) { return QString::number(value,'g',17); };
  const auto integer=[](size_t value) { return QString::number(qulonglong(value)); };
  const auto &p=d.provenance;
  if(applicationVersion.isEmpty()) applicationVersion=QStringLiteral("NOT_AVAILABLE");
  const bool phaseSlopeAvailable=d.phaseSlopeDelaySeconds &&
      std::isfinite(*d.phaseSlopeDelaySeconds*1e12);
  return {
    {QStringLiteral("application_version"),applicationVersion,true},
    {QStringLiteral("source_sha256"),QString::fromStdString(p.sourceSha256),true},
    {QStringLiteral("revision"),QString::fromStdString(p.revision),true},
    {QStringLiteral("mapping_identity"),QString::fromStdString(p.mappingIdentity),true},
    {QStringLiteral("settings_identity"),QString::fromStdString(p.settingsIdentity),true},
    {QStringLiteral("algorithm_name"),QString::fromStdString(p.algorithm),true},
    {QStringLiteral("algorithm_version"),QString::fromStdString(p.version),true},
    {QStringLiteral("fft_length"),integer(d.fftLength),false},
    {QStringLiteral("original_samples_per_ui"),integer(d.originalSamplesPerUI),false},
    {QStringLiteral("original_sample_interval_ps"),number(d.originalSampleIntervalSeconds*1e12),false},
    {QStringLiteral("original_grid_interval_ui"),number(d.originalGridIntervalUI),false},
    {QStringLiteral("fourier_interpolation_factor"),integer(d.fourierInterpolationFactor),false},
    {QStringLiteral("interpolated_samples_per_ui"),integer(d.interpolatedSamplesPerUI),false},
    {QStringLiteral("interpolation_grid_interval_ui"),number(d.interpolationGridIntervalUI),false},
    {QStringLiteral("interpolation_grid_interval_ps"),number(d.interpolationGridIntervalSeconds*1e12),false},
    {QStringLiteral("width_resolution_ui"),number(d.interpolationGridIntervalUI),false},
    {QStringLiteral("eye_width_calculation_method"),QString::fromStdString(d.eyeWidthCalculationMethod),true},
    {QStringLiteral("threshold_crossing_method"),QString::fromStdString(d.thresholdCrossingMethod),true},
    {QStringLiteral("phase_aware_interpolation_applied"),d.phaseAwareInterpolationUsed?QStringLiteral("true"):QStringLiteral("false"),false},
    {QStringLiteral("actual_interpolation_delay_ps"),
      d.phaseAwareInterpolationUsed?number(d.interpolationDelaySeconds*1e12):QStringLiteral("NOT_APPLIED"),
      !d.phaseAwareInterpolationUsed},
    {QStringLiteral("phase_slope_delay_ps"),
      phaseSlopeAvailable?number(*d.phaseSlopeDelaySeconds*1e12):QStringLiteral("NOT_AVAILABLE"),
      !phaseSlopeAvailable},
    {QStringLiteral("complex_linear_fallback_used"),d.complexLinearFallbackUsed?QStringLiteral("true"):QStringLiteral("false"),false},
    {QStringLiteral("analysis_frequency_cap_ghz"),number(d.analysisStopHz/1e9),false},
    {QStringLiteral("original_rx_min_mv"),number(d.minimumReceivedV*1000),false},
    {QStringLiteral("original_rx_max_mv"),number(d.maximumReceivedV*1000),false},
    {QStringLiteral("interpolated_rx_min_mv"),number(d.minimumInterpolatedReceivedV*1000),false},
    {QStringLiteral("interpolated_rx_max_mv"),number(d.maximumInterpolatedReceivedV*1000),false},
    {QStringLiteral("rx_linear_range_validation_status"),
      d.rxLinearRangeValidated?QStringLiteral("PASS"):QStringLiteral("NOT_VALIDATED"),true},
    {QStringLiteral("workspace_generation"),QString::number(qulonglong(p.workspaceGeneration)),false},
    {QStringLiteral("mapping_generation"),QString::number(qulonglong(p.mappingGeneration)),false}
  };
}
QString labelFor(Feature feature) {
  switch (feature) {
    case Feature::Ild: return QStringLiteral("ILD");
    case Feature::Icn: return QStringLiteral("ICN");
    case Feature::Eye: return QStringLiteral("Eye Diagram");
  }
  return QStringLiteral("Unknown analysis");
}
QString statusName(si::channel::Status status) {
  using S = si::channel::Status;
  switch (status) {
    case S::Valid: return QStringLiteral("VALID");
    case S::Warning: return QStringLiteral("WARNING");
    case S::Stale: return QStringLiteral("STALE");
    case S::NotEvaluated: return QStringLiteral("NOT EVALUATED");
    case S::Unsupported: return QStringLiteral("UNSUPPORTED");
    case S::InvalidSource: return QStringLiteral("INVALID SOURCE");
    case S::Cancelled: return QStringLiteral("CANCELLED");
    case S::Error: return QStringLiteral("ERROR");
  }
  return QStringLiteral("ERROR");
}

// Actual axis values used by paintEvent, in Hz (ILD/ICN) or UI/ps (Eye).
// Expose these for native event-loop regression tests without forcing a paint.
void recordPaintedAxes(QWidget *widget, int panel, double x0, double x1,
                       double y0, double y1) {
  const QByteArray key=QByteArray("paintedAxes")+QByteArray::number(panel);
  const QVariantList axes{x0,x1,y0,y1};
  if(widget->property(key.constData()).toList()!=axes)
    widget->setProperty(key.constData(),axes);
}
void clearPaintedAxes(QWidget *widget) {
  for(int i=0;i<3;++i) {
    const QByteArray key=QByteArray("paintedAxes")+QByteArray::number(i);
    widget->setProperty(key.constData(),QVariant());
  }
}
// Trackpads can deliver pixel-only wheel events. Preserve one 120-unit
// mouse notch while applying smaller, continuous zoom steps on trackpads.
double plotZoomSteps(const QWheelEvent &event) {
  const double delta=event.pixelDelta().isNull()
      ? event.angleDelta().y() : event.pixelDelta().y();
  return std::clamp(delta/120.0,-4.0,4.0);
}
size_t nearestFrequency(const std::vector<double> &xs,double x) {
  auto it=std::lower_bound(xs.begin(),xs.end(),x);
  if(it==xs.end()) return xs.size()-1;
  const size_t k=size_t(it-xs.begin());
  return k && x-xs[k-1]<=xs[k]-x?k-1:k;
}

QRectF ildArea(QSize size,int panel) {
  return {70.,double(24+panel*(size.height()-35)/2),
          double(std::max(50,size.width()-92)),double(std::max(55,(size.height()-35)/2-35))};
}

QRectF icnArea(QSize size,int slot,int panels) {
  const double h=double(size.height())/panels;
  return {80.,25+h*slot,double(std::max(60,size.width()-100)),std::max(28.,h-45)};
}

// v1.5.0 report colors are independent of the application palette.
using sparamview::theme::Colors;
using sparamview::theme::ThemeManager;
Colors reportColors(Feature feature) {
  auto c=ThemeManager::colors();
  c.canvas=Qt::white;
  c.ink=QColor("#20374f");
  c.edge=c.muted=QColor("#a5b4c3");
  c.ng=QColor("#c75b44");
  c.warning=QColor("#aa6b24");
  c.traces[0]=QColor("#128b76");
  c.traces[1]=QColor("#8b4cb8");
  c.traces[2]=QColor(feature==Feature::Ild?"#e26c32":"#d47a24");
  c.traces[3]=QColor(feature==Feature::Ild?"#176eae":feature==Feature::Icn?"#236db6":"#246cad");
  return c;
}

// Paint only the graph, without grabbing child widgets or altering the readout.
template<class Plot>
QImage channelPng(Plot &plot,Feature feature) {
  const auto selected=ThemeManager::pngColors();
  const auto ratio=plot.devicePixelRatioF();
  QImage image(plot.size()*ratio,QImage::Format_ARGB32_Premultiplied);
  if(image.isNull()) return {};
  image.setDevicePixelRatio(ratio);
  image.fill(selected ? selected->canvas : QColor(Qt::white));
  QPainter painter(&image);
  painter.setFont(plot.font());
  plot.drawGraph(painter,selected.value_or(reportColors(feature)),!selected);
  painter.end();
  return image;
}

class IldPlotWidget final : public QWidget {
public:
  explicit IldPlotWidget(QWidget *parent = nullptr) : QWidget(parent) {
    setObjectName(QStringLiteral("ildResultGraph"));
    setMinimumHeight(260);
    setMouseTracking(true);
  }
  void setDetailYRange(bool enabled) {
    detailYRange_=enabled;
    readout_.hide();
    clearPaintedAxes(this);
    update();
  }
  void setData(std::shared_ptr<const si::channel::IldData> data) {
    data_ = std::move(data);
    readout_.hide();
    clearPaintedAxes(this);
    dragging_=false;
    if(data_ && data_->frequencyHz.size()>1) {
      viewFrom_=data_->frequencyHz.front();
      viewTo_=data_->frequencyHz.back();
    } else {viewFrom_=0;viewTo_=0;}
    update();
  }
protected:
  void wheelEvent(QWheelEvent *e) override {
    const double steps=plotZoomSteps(*e);
    if(!data_ || viewTo_<=viewFrom_ || steps==0) { QWidget::wheelEvent(e);return; }
    const double full0=data_->frequencyHz.front(), full1=data_->frequencyHz.back();
    const double fullSpan=full1-full0, span=viewTo_-viewFrom_;
    const double newSpan=std::clamp(span*std::pow(0.8,steps),
      fullSpan/4096.0,fullSpan);
    const double portion=std::clamp((e->position().x()-70.0)/
                                   std::max(1.0,double(width()-92)),0.0,1.0);
    const double center=viewFrom_+portion*span;
    viewFrom_=std::clamp(center-portion*newSpan,full0,full1-newSpan);
    viewTo_=viewFrom_+newSpan;
    update();
    e->accept();
  }
  void mousePressEvent(QMouseEvent *e) override {
    if(data_ && e->button()==Qt::LeftButton) {
      dragging_=true;lastX_=e->position().x();e->accept();
    } else QWidget::mousePressEvent(e);
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if(!data_)return;
    if(dragging_ && viewTo_>viewFrom_) {
      const double dx=e->position().x()-lastX_;
      lastX_=e->position().x();
      const double span=viewTo_-viewFrom_;
      const double full0=data_->frequencyHz.front(),full1=data_->frequencyHz.back();
      viewFrom_=std::clamp(viewFrom_-dx*span/std::max(1.0,double(width()-92)),
                           full0,full1-span);
      viewTo_=viewFrom_+span;
      update();
    } else {
      const auto area=ildArea(size(),0);
      const auto pos=e->position();
      const auto &xs=data_->frequencyHz;
      if(xs.size()<2 || (!area.contains(pos) && !ildArea(size(),1).contains(pos))) {
        readout_.hide();
        return;
      }
      const double t=(pos.x()-area.left())/area.width();
      const size_t i=nearestFrequency(xs,viewFrom_+t*(viewTo_-viewFrom_));
      if(xs[i]<viewFrom_ || xs[i]>viewTo_) { readout_.hide(); return; }
      readout_.display(pos,QStringLiteral("%1 GHz  [#%2]\nIL %3 dB    Fit %4 dB\nILD %5 dB")
        .arg(xs[i]/1e9,0,'g',9).arg(i+1).arg(data_->insertionLossDb[i],0,'g',7)
        .arg(data_->fittedLossDb[i],0,'g',7).arg(data_->deviationDb[i],0,'g',7));
    }
    e->accept();
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    dragging_=false; QWidget::mouseReleaseEvent(e);
  }
  void mouseDoubleClickEvent(QMouseEvent *e) override {
    if(data_) {
      viewFrom_=data_->frequencyHz.front();
      viewTo_=data_->frequencyHz.back();
      update();e->accept();
    } else QWidget::mouseDoubleClickEvent(e);
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    drawGraph(p,ThemeManager::colors(ThemeManager::current()),false);
  }
public:
  void drawGraph(QPainter &p,const Colors &colors,bool report) {
    p.fillRect(rect(), colors.canvas);
    p.setRenderHint(QPainter::Antialiasing);
    if (!data_ || data_->frequencyHz.size() < 2) {
      p.setPen(colors.ink);
      p.drawText(rect(), Qt::AlignCenter, sparamview::ui_language::textFor(this,QStringLiteral("Run ILD to display measured/fitted IL and deviation.")));
      return;
    }
    const auto &d = *data_;
    const double f0 = viewFrom_, f1 = viewTo_;
    if (!(f1 > f0)) return;
    const int padX = 70;
    // Find the visible band once and share its bracketing samples across panels.
    const auto first=std::lower_bound(d.frequencyHz.begin(),d.frequencyHz.end(),f0);
    const auto last=std::upper_bound(d.frequencyHz.begin(),d.frequencyHz.end(),f1);
    const auto beginIndex=first==d.frequencyHz.begin()?size_t(0):size_t(first-d.frequencyHz.begin()-1);
    const auto endIndex=std::min(d.frequencyHz.size(),size_t(last-d.frequencyHz.begin())+1);
    if(endIndex<=beginIndex) return;
    const qulonglong visibleSamples=endIndex-beginIndex;
    if(p.device()==this && property("ildVisibleSampleCount").toULongLong()!=visibleSamples)
      setProperty("ildVisibleSampleCount",visibleSamples);
    for (int panel=0;panel<2;++panel) {
      const auto area=ildArea(size(),panel);
      const auto &y0 = panel==0 ? d.insertionLossDb : d.deviationDb;
      detail::PlotBounds bounds;
      // ILD deviation needs its zero reference; raw/fitted IL does not.
      for(size_t sampleIndex=beginIndex;sampleIndex<endIndex;++sampleIndex) {
        bounds.include(y0[sampleIndex]);
        if(panel==0) bounds.include(d.fittedLossDb[sampleIndex]);
      }
      detail::PlotBounds focused;
      bool detailView=false;
      if(detailYRange_ && beginIndex==0 && endIndex>=4 &&
         si::exactValue(f0, d.frequencyHz.front())) {
        detail::PlotBounds interior;
        for(size_t j=1;j<endIndex;++j) {
          interior.include(y0[j]);
          if(panel==0) interior.include(d.fittedLossDb[j]);
        }
        detailView=detail::firstSampleFocus(bounds,interior,
            d.frequencyHz[1]-f0,f1-f0,panel==1,focused);
      }
      if(detailView) bounds=focused;
      else if(!bounds.pad(0.08,panel==1,false,0.05)) continue;
      const double low=bounds.low,high=bounds.high;
      if(p.device()==this) recordPaintedAxes(this,panel,f0,f1,low,high);
      p.setPen(QPen(colors.edge,1));
      p.drawRect(area);
      p.setPen(colors.ink);
      p.drawText(QRectF(4,area.top(),padX-10,20), Qt::AlignRight,
        QString::number(high,'g',4));
      p.drawText(QRectF(4,area.bottom()-20,padX-10,20),Qt::AlignRight,
        QString::number(low,'g',4));
      p.drawText(QRectF(area.left(),area.top()-20,area.width(),18),Qt::AlignLeft,
        panel==0?sparamview::ui_language::textFor(this,QStringLiteral("Insertion loss (dB) — raw blue / fitted orange"))
                :sparamview::ui_language::textFor(this,QStringLiteral("ILD (dB) — near zero is better; dotted line: peak")));
      p.drawText(QRectF(area.left(),area.bottom()+2,area.width(),18),Qt::AlignLeft,
        QString::number(f0/1e9,'g',5)+QStringLiteral(" GHz"));
      p.drawText(QRectF(area.left(),area.bottom()+2,area.width(),18),Qt::AlignRight,
        QString::number(f1/1e9,'g',5)+QStringLiteral(" GHz"));
      p.save(); p.setClipRect(area);
      auto drawSeries=[&](const std::vector<double> &data,QColor color) {
        const size_t stride=std::max<size_t>(1,(endIndex-beginIndex)/4000);
        QPainterPath path;
        bool first = true;
        auto vertex=[&](size_t i) {
          double x=area.left()+(d.frequencyHz[i]-f0)/(f1-f0)*area.width();
          double y=area.bottom()-(data[i]-low)/(high-low)*area.height();
          if(first){path.moveTo(x,y);first=false;} else path.lineTo(x,y);
        };
        // Scan only visible samples and the two bracketing neighbours.
        // Every group emits its extrema in original time/frequency order.
        vertex(beginIndex);
        for(size_t i=beginIndex;i<endIndex;i+=stride) {
          size_t end=std::min(endIndex,i+stride),mini=i,maxi=i;
          for(size_t j=i+1;j<end;++j) {
            if(data[j]<data[mini])mini=j;
            if(data[j]>data[maxi])maxi=j;
          }
          if(mini<=maxi) { vertex(mini);if(mini!=maxi)vertex(maxi); }
          else {vertex(maxi);vertex(mini);}
        }
        vertex(endIndex-1);
        p.setPen(QPen(color,1.7)); p.drawPath(path);
      };
      if(panel==1) {
        const double zero=area.bottom()-(0.0-low)/(high-low)*area.height();
        p.setPen(QPen(colors.muted,1,Qt::DashLine));
        p.drawLine(QPointF(area.left(),zero),QPointF(area.right(),zero));
        const double fx=d.peakFrequencyHz;
        if(fx>=f0 && fx<=f1) {
          const double x=area.left()+(fx-f0)/(f1-f0)*area.width();
          p.setPen(QPen(colors.ng,1,Qt::DotLine));
          p.drawLine(QPointF(x,area.top()),QPointF(x,area.bottom()));
        }
      }
      if(panel==0) {
        drawSeries(d.insertionLossDb,colors.trace(3));
        drawSeries(d.fittedLossDb,colors.trace(2));
      } else drawSeries(d.deviationDb,colors.trace(1));
      p.restore();
      if(detailView) {
        // Keep the clipped endpoint conspicuous in both the live plot and PNG.
        const auto notice=sparamview::ui_language::textFor(this,
            QStringLiteral("Detail view: first point outside Y range"));
        p.setPen(report ? colors.ink : colors.ng);
        const qreal noticeWidth=std::min(area.width()-10.0,
            qreal(p.fontMetrics().horizontalAdvance(notice)+12));
        const QRectF banner(area.right()-noticeWidth-5,area.top()+4,noticeWidth,22);
        p.fillRect(banner,colors.canvas);
        p.drawText(banner,Qt::AlignRight|Qt::AlignVCenter,
            p.fontMetrics().elidedText(notice,Qt::ElideRight,int(banner.width())));
        auto mark=[&](double value) {
          if(value>=low && value<=high) return;
          const double y=value>high?area.top()+2:area.bottom()-2;
          p.setPen(QPen(colors.ng,2));
          p.drawLine(QPointF(area.left()+2,y),QPointF(area.left()+11,y));
        };
        mark(y0.front());
        if(panel==0) mark(d.fittedLossDb.front());
      }
    }
  }
private:
  sparamview::PlotReadout readout_{this};
  bool detailYRange_=false;
  std::shared_ptr<const si::channel::IldData> data_;
  double viewFrom_=0,viewTo_=0,lastX_=0;
  bool dragging_=false;
};

class IcnPlotWidget final : public QWidget {
public:
  explicit IcnPlotWidget(QWidget *parent=nullptr) : QWidget(parent) {
    setObjectName(QStringLiteral("icnResultGraph"));
    setMouseTracking(true);
    setMinimumHeight(410);
  }
  void setData(std::shared_ptr<const si::channel::IcnData> data) {
    data_=std::move(data);
    readout_.hide();
    clearPaintedAxes(this);
    update();
  }
  void setPanel(int selection) {
    panel_=std::clamp(selection,0,3);
    readout_.hide();
    clearPaintedAxes(this);
    setMinimumHeight(panel_==0?410:245);
    updateGeometry();
    update();
  }
protected:
  void mouseMoveEvent(QMouseEvent *e) override {
    const int count=panel_==0?3:1;
    const auto pos=e->position();
    if(data_ && data_->frequencyHz.size()>1) {
      const auto &d=*data_;
      const auto &xs=d.frequencyHz;
      for(int slot=0;slot<count;++slot) {
        const auto area=icnArea(size(),slot,count);
        if(!area.contains(pos)) continue;
        const int panel=panel_==0?slot:panel_-1;
        const double t=(pos.x()-area.left())/area.width();
        const size_t i=nearestFrequency(xs,xs.front()+t*(xs.back()-xs.front()));
        QString text=QStringLiteral("%1 GHz  [#%2]").arg(xs[i]/1e9,0,'g',9).arg(i+1);
        if(panel==0)
          text+=QStringLiteral("\nNEXT %1 dB\nFEXT %2 dB")
            .arg(d.nextPowerDb[i],0,'g',7).arg(d.fextPowerDb[i],0,'g',7);
        else if(panel==1)
          text+=QStringLiteral("\nNEXT %1 mV²/GHz\nFEXT %2 mV²/GHz")
            .arg(d.nextDensityV2Hz[i]*1e15,0,'g',7).arg(d.fextDensityV2Hz[i]*1e15,0,'g',7);
        else
          text+=QStringLiteral("\nNEXT %1 mV\nFEXT %2 mV\nΣ RMS %3 mV")
            .arg(d.nextCumulativeRmsV[i]*1000,0,'g',7).arg(d.fextCumulativeRmsV[i]*1000,0,'g',7)
            .arg(d.totalCumulativeRmsV[i]*1000,0,'g',7);
        readout_.display(pos,text);
        return;
      }
    }
    readout_.hide();
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    drawGraph(p,ThemeManager::colors(ThemeManager::current()),false);
  }
public:
  void drawGraph(QPainter &p,const Colors &colors,bool report) {
    p.fillRect(rect(),colors.canvas);
    p.setRenderHint(QPainter::Antialiasing);
    if(!data_ || data_->frequencyHz.size()<2) {
      p.setPen(colors.ink);
      p.drawText(rect(),Qt::AlignCenter,sparamview::ui_language::textFor(this,QStringLiteral(
        "Select NEXT/FEXT aggressors and run the generic ICN model.")));
      return;
    }
    const auto &d=*data_;
    const double f0=d.frequencyHz.front(), f1=d.frequencyHz.back();
    const size_t n=d.frequencyHz.size();
    if(!(f1>f0)) return;
    const int panels=panel_==0?3:1;
    for(int slot=0;slot<panels;++slot) {
      const int panel=panel_==0?slot:panel_-1;
      const auto area=icnArea(size(),slot,panels);
      const int pathOffset=panel==2?3:2;
      const int seriesCount=panel==0 ? 2 : pathOffset+int(d.aggressors.size());
      auto sample=[&](size_t i,int which)->double {
        if(panel==2 && which==2) return d.totalCumulativeRmsV[i]*1000.0;
        if(which>=pathOffset) {
          const auto &a=d.aggressors[size_t(which-pathOffset)];
          return panel==1?a.spectralDensityV2Hz[i]*1e15:a.cumulativeRmsV[i]*1000.0;
        }
        if(panel==0) return which?d.fextPowerDb[i]:d.nextPowerDb[i];
        if(panel==1) return (which?d.fextDensityV2Hz[i]:d.nextDensityV2Hz[i])*1e15;
        return (which?d.fextCumulativeRmsV[i]:d.nextCumulativeRmsV[i])*1000.0;
      };
      detail::PlotBounds bounds;
      for(size_t i=0;i<n;++i)
        for(int w=0;w<seriesCount;++w) bounds.include(sample(i,w));
      // Linear PSD/RMS are nonnegative; dB power is not forced toward 0 dB.
      if(!bounds.pad(0.08,panel!=0,panel!=0,panel==0?0.05:0.0)) continue;
      const double low=bounds.low,high=bounds.high;
      if(p.device()==this) recordPaintedAxes(this,panel,f0,f1,low,high);
      p.setPen(QPen(colors.edge,1));
      p.drawRect(area);
      p.setPen(colors.ink);
      const QString title=panel==0?sparamview::ui_language::textFor(this,QStringLiteral("Power sum (dB) — zero floor −300 dB"))
        :panel==1?sparamview::ui_language::textFor(this,QStringLiteral("Weighted PSD (mV²/GHz) — lower is better"))
                 :sparamview::ui_language::textFor(this,QStringLiteral("Cumulative RMS (mV) — lower is better"));
      p.drawText(QRectF(area.left(),area.top()-21,area.width(),18),Qt::AlignLeft,title);
      p.drawText(QRectF(2,area.top(),75,20),Qt::AlignRight,QString::number(high,'g',4));
      p.drawText(QRectF(2,area.bottom()-19,75,20),Qt::AlignRight,QString::number(low,'g',4));
      p.drawText(QRectF(area.left(),area.bottom()+3,area.width(),18),Qt::AlignLeft,
                 QString::number(f0/1e9,'g',5)+QStringLiteral(" GHz"));
      p.drawText(QRectF(area.left(),area.bottom()+3,area.width(),18),Qt::AlignRight,
                 QString::number(f1/1e9,'g',5)+QStringLiteral(" GHz"));
      p.save();
      p.setClipRect(area);
      for(int which=0;which<seriesCount;++which) {
        const size_t stride=std::max<size_t>(1,n/3200);
        QPainterPath path;
        bool first=true;
        auto vertex=[&](size_t i) {
          const double x=area.left()+(d.frequencyHz[i]-f0)/(f1-f0)*area.width();
          const double y=area.bottom()-(sample(i,which)-low)/(high-low)*area.height();
          if(first) {path.moveTo(x,y);first=false;} else path.lineTo(x,y);
        };
        for(size_t i=0;i<n;i+=stride) {
          const size_t end=std::min(n,i+stride);
          size_t mini=i,maxi=i;
          for(size_t k=i+1;k<end;++k) {
            if(sample(k,which)<sample(mini,which))mini=k;
            if(sample(k,which)>sample(maxi,which))maxi=k;
          }
          if(mini<=maxi) {vertex(mini);if(mini!=maxi)vertex(maxi);}
          else {vertex(maxi);vertex(mini);}
        }
        vertex(n-1);
        // PSD and RMS use different offsets but share contribution order.
        const bool individual=which>=pathOffset;
        const auto color=individual ?
            (report ? QColor::fromHsv((which-pathOffset)*53%360,180,180) : colors.trace(size_t(which-pathOffset))) :
            which==0 ? colors.trace(3) : which==1 ? colors.trace(2) : colors.ink;
        // Paths can reuse NEXT/FEXT colors and coincide with a sum.
        p.setPen(QPen(color,individual?1.15:1.8,individual && !report?Qt::DashLine:Qt::SolidLine));
        p.drawPath(path);
      }
      p.restore();
      // Compact legend that remains in the exported plot.
      const QString legend=panel==2?sparamview::ui_language::textFor(this,QStringLiteral("NEXT (blue)  |  FEXT (orange)  |  Total (foreground)")):
        sparamview::ui_language::textFor(this,QStringLiteral("NEXT (blue)  |  FEXT (orange)"));
      p.setPen(colors.ink);
      // Reserve both frequency labels even at compact window sizes.
      const auto metrics=p.fontMetrics();
      const int inset=8+std::max(metrics.horizontalAdvance(QString::number(f0/1e9,'g',5)+" GHz"),
                                 metrics.horizontalAdvance(QString::number(f1/1e9,'g',5)+" GHz"));
      const auto compact=panel==2 ? QStringLiteral("NEXT | FEXT | Σ") : QStringLiteral("NEXT | FEXT");
      const auto &caption=metrics.horizontalAdvance(legend)<=area.width()-2*inset ? legend : compact;
      if(metrics.horizontalAdvance(caption)<=area.width()-2*inset)
        p.drawText(QRectF(area.left(),area.bottom()+3,area.width(),18),Qt::AlignHCenter,caption);
    }
  }
private:
  sparamview::PlotReadout readout_{this};
  std::shared_ptr<const si::channel::IcnData> data_;
  int panel_=0;
};

using detail::EyePlotSnapshot;
using detail::EyeLiveKey;
using detail::EyeLiveRaster;
// Shared renderer: immutable analysis data, colors, font and translated labels
// are captured before worker dispatch. The optional axes callback is supplied
// only by the live widget; export workers paint a QImage without GUI objects.
// Bounds include full-resolution data; zoom and shift affect the displayed
// coordinate transform, not the source waveform or numerical Eye metrics.
void drawEyeStaticPlot(QPainter &p, const EyePlotSnapshot &snapshot, const QSize &size,
                       const std::function<void(int,double,double,double,double)> &axes={}) {
    const auto &data_=snapshot.data;
    const auto &colors=snapshot.colors;
    const auto view_=snapshot.view;
    const auto thresholdV_=snapshot.threshold;
    const auto zoom_=snapshot.zoom, shift_=snapshot.shift;
    p.fillRect(QRect(QPoint(0,0),size),colors.canvas);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(colors.ink);
    const QString &title=snapshot.title;
    p.drawText(QRectF(8,1,size.width()-16,20),Qt::AlignCenter,title);
    const auto &warning=snapshot.warning;
    p.setPen(snapshot.report ? colors.ink : colors.warning);
    p.drawText(QRectF(4,21,size.width()-8,19),Qt::AlignCenter,p.fontMetrics().elidedText(warning,Qt::ElideRight,std::max(0,size.width()-8)));
    p.setPen(colors.ink);
    if(!data_) {
      p.drawText(QRect(QPoint(0,0),size),Qt::AlignCenter,snapshot.emptyText);
      return;
    }
    const auto &d=*data_;
    QRectF area(75,48,std::max(50,size.width()-100),std::max(50,size.height()-100));
    // Establish voltage or relative-amplitude bounds from the entire accepted
    // waveform, independent of the viewport and drawing decimation.
    detail::PlotBounds bounds;
    auto include=[&](double v) {bounds.include(v);};
    if(view_==0) {
      for(const auto &t:d.overlayV) for(double v:t) include(v*1000);
      include(thresholdV_*1000); include(d.minimumHighV*1000);include(d.maximumLowV*1000);
      // Include the incident TX levels as a common voltage reference so a
      // purely attenuated eye does not expand to the same apparent opening.
      include(d.settings.electrical.txLowV*1000);
      include(d.settings.electrical.txHighV*1000);
    } else if(view_==1) {
      for(double v:d.transmittedV)include(v*1000);
      for(double v:d.receivedV)include(v*1000);
    } else {
      for(double v:d.impulse.values) include(v);
      for(double v:d.unitPulse.values)include(v);
    }
    if(!bounds.pad(0.10,false,false,view_==2?0.0:0.001)) return;
    const double low=bounds.low,high=bounds.high;
    p.setPen(colors.edge);p.drawRect(area);
    p.setPen(colors.ink);
    p.drawText(QRectF(2,area.top(),69,20),Qt::AlignRight,QString::number(high,'g',6));
    p.drawText(QRectF(2,area.bottom()-20,69,20),Qt::AlignRight,QString::number(low,'g',6));
    p.drawText(QRectF(4,32,70,16),Qt::AlignRight,
      view_==2?snapshot.relativeText:QStringLiteral("mV"));
    const double fullX=view_==0?2.0 : (d.timeSeconds.empty()?0:d.timeSeconds.back()*1e12);
    // Map the visible physical interval (UI or ps) to painter coordinates;
    // the optional live-widget callback receives these same displayed axes.
    const double x0=fullX*shift_, x1=fullX*(shift_+1/zoom_);
    if(x1<=x0) return;
    if(axes) axes(view_,x0,x1,low,high);
    auto xp=[&](double x){return area.left()+(x-x0)/(x1-x0)*area.width();};
    auto yp=[&](double y){return area.bottom()-(y-low)/(high-low)*area.height();};
    p.drawText(QRectF(area.left(),area.bottom()+5,area.width(),20),Qt::AlignLeft,
      QString::number(x0,'g',7)+(view_==0?QStringLiteral(" UI"):QStringLiteral(" ps")));
    p.drawText(QRectF(area.left(),area.bottom()+5,area.width(),20),Qt::AlignRight,
      QString::number(x1,'g',7)+(view_==0?QStringLiteral(" UI"):QStringLiteral(" ps")));
    p.drawText(QRectF(area.left(),size.height()-23,area.width(),20),Qt::AlignCenter,
      snapshot.axisText);
    p.save(); p.setClipRect(area);
    auto series=[&](const std::vector<double> &v,double xStep,double scale,QColor color) {
      if(v.size()<2)return;
      // Preserve each drawing bucket's extrema in temporal order so narrow
      // peaks are not lost when a large waveform is reduced for rendering.
      const size_t stride=std::max<size_t>(1,v.size()/3500);
      QPainterPath path;bool first=true;
      auto vertex=[&](size_t index) {
        double x=xp(double(index)*xStep), y=yp(v[index]*scale);
        if(first){path.moveTo(x,y);first=false;}else path.lineTo(x,y);
      };
      for(size_t i=0;i<v.size();i+=stride) {
        size_t mini=i,maxi=i;
        for(size_t j=i+1;j<std::min(v.size(),i+stride);++j) {
          if(v[j]<v[mini])mini=j;
          if(v[j]>v[maxi])maxi=j;
        }
        if(mini<=maxi){vertex(mini);if(maxi!=mini)vertex(maxi);}
        else {vertex(maxi);vertex(mini);}
      }
      vertex(v.size()-1);
      p.setPen(QPen(color,1.3));p.drawPath(path);
    };
    if(view_==0) {
      if(d.overlayPhaseUI.size()>1) {
        const double step=d.overlayPhaseUI[1]-d.overlayPhaseUI[0];
        auto overlay=snapshot.report ? QColor(38,126,197,95) : colors.trace(3);
        if(d.overlayV.size()>1) overlay.setAlpha(95);
        for(const auto &v:d.overlayV)series(v,step,1000,overlay);
      }
      const auto guide=[&](QLineF line,const QColor &color,qreal width,Qt::PenStyle style) {
        if(snapshot.report) {
          p.setPen(QPen(color,width,Qt::DashLine));
          p.drawLine(line);
          return;
        }
        p.setPen(QPen(colors.canvas,width+2,Qt::SolidLine));
        p.drawLine(line);
        p.setPen(QPen(color,width,style));
        p.drawLine(line);
      };
      for(double y:{d.minimumHighV,d.maximumLowV})
        guide({area.left(),yp(y*1000),area.right(),yp(y*1000)},colors.trace(0),snapshot.report?1.2:1.5,Qt::DashLine);
      const double thresholdY=yp(thresholdV_*1000);
      guide({area.left(),thresholdY,area.right(),thresholdY},colors.ng,1.5,Qt::DashDotLine);
      if(d.samplingPhaseThresholdOpen) {
        for(double x:{d.samplingPhaseUI,d.samplingPhaseUI+1.0})
          guide({xp(x),area.top(),xp(x),area.bottom()},colors.warning,snapshot.report?1.4:1.5,Qt::DotLine);
      }
    } else if(view_==1) {
      series(d.transmittedV,d.timeStepSeconds*1e12,1000,colors.trace(2));
      series(d.receivedV,d.timeStepSeconds*1e12,1000,colors.trace(3));
    } else {
      series(d.impulse.values,d.timeStepSeconds*1e12,1,colors.trace(3));
      series(d.unitPulse.values,d.timeStepSeconds*1e12,1,colors.trace(2));
    }
    p.restore();
  }

struct EyePanelSnapshot {
  std::array<EyePlotSnapshot,3> plots;
  QColor background;
  int count=1;
};
struct EyePngTiming {
  qint64 allocation=0,render=0,panelComposition=0,write=0;
};
class TimedEyeSaveFile final : public ProtectedSaveFile {
  EyePngTiming &timing_;
public:
  TimedEyeSaveFile(const QString &path,const si::ProtectedPaths &paths,EyePngTiming &timing)
      :ProtectedSaveFile(path,paths),timing_(timing) {}
protected:
  qint64 writeData(const char *data,qint64 length) override {
    QElapsedTimer elapsed;elapsed.start();
    const auto count=QSaveFile::writeData(data,length);
    timing_.write+=elapsed.nsecsElapsed();
    return count;
  }
};
QImage renderEyePanel(const EyePanelSnapshot &snapshot, const ExportJob &job, EyePngTiming &timing) {
  QElapsedTimer stage;stage.start();
  constexpr int width=1200,panelHeight=420,gap=4;
  QImage result(width,snapshot.count*panelHeight+(snapshot.count-1)*gap,QImage::Format_ARGB32_Premultiplied);
  if(result.isNull())return {};
  result.fill(snapshot.background);
  QPainter painter(&result);
  timing.allocation+=stage.nsecsElapsed();
  for(int i=0;i<snapshot.count;++i) {
    if(job.cancelled())return {};
    const auto &plot=snapshot.plots[i];
    stage.restart();
    QImage panel(width,panelHeight,QImage::Format_ARGB32_Premultiplied);
    if(panel.isNull())return {};
    panel.fill(plot.colors.canvas);
    QPainter plotPainter(&panel);
    plotPainter.setFont(plot.font);
    timing.allocation+=stage.nsecsElapsed();stage.restart();
    drawEyeStaticPlot(plotPainter,plot,panel.size());
    plotPainter.end();
    timing.render+=stage.nsecsElapsed();stage.restart();
    painter.drawImage(0,i*(panelHeight+gap),panel);
    timing.panelComposition+=stage.nsecsElapsed();
  }
  painter.end();
  return result;
}

// Multi-view paints, including FFT 8192, can occupy the GUI event loop while
// an export worker is running. Use the identical raster renderer and retain
// just one in-flight request per widget; never publish an obsolete raster.
class EyePlotWidget final : public QWidget {
public:
  explicit EyePlotWidget(QThreadPool *previewPool,QWidget *parent=nullptr) : QWidget(parent),previewPool_(previewPool) {
    setObjectName(QStringLiteral("eyeResultGraph"));
    setMinimumHeight(330);
    setMouseTracking(true);
  }
  void setData(std::shared_ptr<const si::channel::EyeData> data, double thresholdV) {
    data_=std::move(data); thresholdV_=thresholdV;
    staticLayer_=QPixmap(); invalidateLive();
    readout_.hide();
    clearPaintedAxes(this);
    dragging_=false; zoom_=1; shift_=0; cursor_=-1; update();
  }
  void setView(int view) { readout_.hide(); view_=std::clamp(view,0,2); staticLayer_=QPixmap(); invalidateLive(); clearPaintedAxes(this); dragging_=false; zoom_=1;shift_=0;cursor_=-1;update(); }
  void setMulti(bool multi) {
    if(multi_==multi)return;
    multi_=multi; staticLayer_=QPixmap(); invalidateLive();
    setMinimumHeight(multi?220:330); updateGeometry(); update();
  }
  void releaseLayer() { staticLayer_=QPixmap(); invalidateLive(); }
  // Capture only implicitly shared value types and immutable numerical data.
  EyePlotSnapshot snapshot() const {
    return {data_,font(),ThemeManager::colors(ThemeManager::current()),view_,thresholdV_,zoom_,shift_,
      sparamview::ui_language::textFor(this,view_==0?QStringLiteral("Eye overlay (2 UI)"):
        view_==1?QStringLiteral("TX / RX waveform"):QStringLiteral("Impulse / Unit pulse")),
      sparamview::ui_language::textFor(this,QStringLiteral("Simulated Channel Eye — Not Measured / Not PHY Compliance")),
      sparamview::ui_language::textFor(this,QStringLiteral("Auto Preview or enter verified settings and Run Manual")),
      sparamview::ui_language::textFor(this,QStringLiteral("relative")),
      view_==0?sparamview::ui_language::textFor(this,QStringLiteral("UI (2 symbols)")):
        sparamview::ui_language::textFor(this,QStringLiteral("Time (ps)"))};
  }

protected:
  void wheelEvent(QWheelEvent *e) override {
    const double steps=plotZoomSteps(*e);
    if(!data_ || steps==0) { QWidget::wheelEvent(e);return; }
    const double before=zoom_;
    zoom_=std::clamp(zoom_*std::pow(1.25,steps),1.0,32.0);
    const double portion=std::clamp((e->position().x()-75)/std::max(1.,double(width()-100)),0.,1.);
    shift_=std::clamp(shift_+portion*(1/before-1/zoom_),0.,1.-1/zoom_);
    update();e->accept();
  }
  void mousePressEvent(QMouseEvent *e) override {
    if(e->button()==Qt::LeftButton) { dragging_=true; lastX_=e->position().x();e->accept(); }
    else QWidget::mousePressEvent(e);
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if(dragging_) {
      shift_=std::clamp(shift_-(e->position().x()-lastX_)/
          std::max(1.,double(width()-100))/zoom_,0.,1.-1/zoom_);
      lastX_=e->position().x();
    }
    const QRectF area(75,48,std::max(50,width()-100),std::max(50,height()-100));
    cursor_=-1;
    if(!dragging_ && data_ && area.contains(e->position())) {
      cursor_=(e->position().x()-area.left())/area.width();
      const auto &d=*data_;
      const double fraction=shift_+cursor_/zoom_;
      const double x=view_==0?2*fraction:
        (d.timeSeconds.empty()?0:fraction*d.timeSeconds.back()*1e12);
      const double step=view_==0?(d.overlayPhaseUI.size()>1?
        d.overlayPhaseUI[1]-d.overlayPhaseUI[0]:0):d.timeStepSeconds*1e12;
      showSample(e->position(),x,step);
    } else readout_.hide();
    lastX_=e->position().x();update();e->accept();
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    dragging_=false; QWidget::mouseReleaseEvent(e);
  }
  void mouseDoubleClickEvent(QMouseEvent *e) override {
    zoom_=1;shift_=0;update();e->accept();
  }
  void leaveEvent(QEvent *e) override { cursor_=-1;update();QWidget::leaveEvent(e); }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    // One bounded, per-widget backing layer. Cursor-only paints reuse it;
    // zoom, pan, data, size, DPR, theme, font and language changes rebuild.
    const qreal dpr=devicePixelRatioF();
    const QSize pixels=detail::eyePixels(size(),dpr);
    const auto themeId=ThemeManager::current();
    const QString language=sparamview::ui_language::code(sparamview::ui_language::current(this));
    const bool cacheable=data_ && !pixels.isEmpty() &&
        qint64(pixels.width())*pixels.height()<=(multi_?5:16)*1024*1024;
    const bool asyncRaster=cacheable && asynchronousLive();
    const bool trace=qEnvironmentVariableIsSet("SPARAMVIEW_EYE_PNG_TIMING");
    QElapsedTimer paintClock;
    if(trace)paintClock.start();
    if(asyncRaster) {
      staticLayer_=QPixmap();
      drawLiveRaster(p);
    } else if(cacheable) {
      if(staticLayer_.isNull() || staticLayer_.size()!=pixels ||
         !si::exactValue(staticLayer_.devicePixelRatio(), dpr) || cachedLogicalSize_!=size() ||
         !si::exactValue(cachedZoom_, zoom_) || !si::exactValue(cachedShift_, shift_) ||
         cachedTheme_!=themeId || cachedPalette_!=palette().cacheKey() || cachedFont_!=p.font() ||
         cachedLanguage_!=language) {
        staticLayer_=QPixmap(pixels);
        if(!staticLayer_.isNull()) {
          staticLayer_.setDevicePixelRatio(dpr);
          staticLayer_.fill(ThemeManager::colors(themeId).canvas);
          QPainter layerPainter(&staticLayer_);
          layerPainter.setFont(p.font());
          drawStaticPlot(layerPainter);
          cachedLogicalSize_=size();cachedZoom_=zoom_;cachedShift_=shift_;
          cachedTheme_=themeId;cachedPalette_=palette().cacheKey();cachedFont_=p.font();
          cachedLanguage_=language;
          setProperty("eyeStaticRenderCount",++staticRenderCount_);
        }
      }
      if(!staticLayer_.isNull()) p.drawPixmap(QPointF(0,0),staticLayer_);
      else drawStaticPlot(p);
    } else {
      staticLayer_=QPixmap();
      drawStaticPlot(p);
    }
    if(data_ && cursor_>=0) {
      const QRectF area(75,48,std::max(50,width()-100),std::max(50,height()-100));
      p.save();p.setClipRect(area);
      const double xx=area.left()+cursor_*area.width();
      const auto colors=ThemeManager::colors(themeId);
      sparamview::drawCursorGuide(p, QLineF(xx, area.top(), xx, area.bottom()),
                                  colors.ink, colors.canvas);
      p.restore();
    }
    setProperty("eyePaintCount",++paintCount_);
    if(trace && data_ && paintClock.nsecsElapsed()>=50000000)
      qInfo().nospace()<<"032_16A_EYE_LIVE_PAINT fft="<<data_->fftLength
        <<" view="<<view_<<" multi="<<multi_<<" async="<<asyncRaster
        <<" paint_ms="<<paintClock.nsecsElapsed()/1e6;
  }
private:
  void showSample(QPointF pos,double x,double step) {
    const auto &d=*data_;
    const size_t count=view_==0?d.overlayPhaseUI.size():view_==1?
      std::max(d.transmittedV.size(),d.receivedV.size()):
      std::max(d.impulse.values.size(),d.unitPulse.values.size());
    if(!(step>0) || !std::isfinite(x/step) || x<0 || std::round(x/step)>=double(count)) {
      readout_.hide();
      return;
    }
    const size_t k=size_t(std::round(x/step));
    QString text=QStringLiteral("SIM  %1 %2").arg(double(k)*step,0,'g',9)
      .arg(view_==0?QStringLiteral("UI"):QStringLiteral("ps"));
    if(view_==0) {
      detail::PlotBounds range;
      for(const auto &trace:d.overlayV)
        if(k<trace.size()) range.include(trace[k]*1000);
      if(!range.valid()) { readout_.hide(); return; }
      text+=QStringLiteral("\nMin %1 mV    Max %2 mV\nVth %3 mV")
        .arg(range.low,0,'g',7).arg(range.high,0,'g',7).arg(thresholdV_*1000,0,'g',7);
    } else {
      const auto &a=view_==1?d.transmittedV:d.impulse.values;
      const auto &b=view_==1?d.receivedV:d.unitPulse.values;
      if(k>=a.size() && k>=b.size()) { readout_.hide(); return; }
      const auto value=[&](const auto &v) {
        return k<v.size()?QString::number(v[k]*(view_==1?1000:1), 'g',7):QStringLiteral("N/A");
      };
      text+=(view_==1?QStringLiteral("\nTX %1 mV\nRX %2 mV"):
                       QStringLiteral("\nImpulse %1 [1]\nUnit pulse %2 [1]")).arg(value(a),value(b));
    }
    readout_.display(pos,text);
  }
  sparamview::PlotReadout readout_{this};
  void drawStaticPlot(QPainter &p) {
    drawEyeStaticPlot(p,snapshot(),size(),[this](int panel,double x0,double x1,double y0,double y1){
      recordPaintedAxes(this,panel,x0,x1,y0,y1);
    });
  }
  bool asynchronousLive() const {
    return previewPool_ && multi_ && data_;
  }
  void invalidateLive() {
    liveKey_.reset();
    liveRaster_={};
    setProperty("eyeLiveRasterReady",false);
  }
  EyeLiveKey liveKey() const { return {size(),devicePixelRatioF(),snapshot(),palette().cacheKey()}; }
  void drawLiveRaster(QPainter &p) {
    const auto key=liveKey();
    if(liveKey_ && *liveKey_==key && !liveRaster_.image.isNull()) {
      p.drawImage(QPointF(0,0),liveRaster_.image);
      setProperty("eyeLiveRasterReady",true);
      if(liveRaster_.axesValid)
        recordPaintedAxes(this,key.plot.view,liveRaster_.axes[0],liveRaster_.axes[1],
                          liveRaster_.axes[2],liveRaster_.axes[3]);
      return;
    }
    if(liveKey_ || !liveRaster_.image.isNull()) invalidateLive();
    clearPaintedAxes(this);
    setProperty("eyeLiveRasterReady",false);
    p.fillRect(rect(),key.plot.colors.canvas);
    p.setPen(key.plot.colors.ink);
    p.drawText(rect(),Qt::AlignCenter,sparamview::ui_language::textFor(this,QStringLiteral("Calculation running")));
    if(liveWatcher_ || !previewPool_)return;
    auto *watcher=new QFutureWatcher<EyeLiveRaster>(this);
    liveWatcher_=watcher;
    connect(watcher,&QFutureWatcher<EyeLiveRaster>::finished,this,[this,watcher,key] {
      EyeLiveRaster result;
      try { result=watcher->result(); } catch(...) {}
      liveWatcher_=nullptr;
      watcher->deleteLater();
      if(asynchronousLive() && isVisible() && liveKey()==key && !result.image.isNull()) {
        liveKey_=key;
        liveRaster_=std::move(result);
        setProperty("eyeStaticRenderCount",++staticRenderCount_);
      }
      // A newer request is queued by the next paint, not by an obsolete
      // completion. A hidden widget never accumulates background work.
      if(isVisible() && asynchronousLive()) update();
    });
    try {
      watcher->setFuture(QtConcurrent::run(previewPool_.data(),[key] {
        return detail::renderEyeRaster(key);
      }));
    } catch(...) {
      liveWatcher_=nullptr;
      delete watcher;
      // Preserve bounded behavior; do not fall back to expensive GUI painting.
    }
  }
  QPointer<QThreadPool> previewPool_;
  QFutureWatcher<EyeLiveRaster> *liveWatcher_=nullptr;
  std::optional<EyeLiveKey> liveKey_;
  EyeLiveRaster liveRaster_;
  QPixmap staticLayer_;
  QSize cachedLogicalSize_;
  double cachedZoom_=0,cachedShift_=0;
  sparamview::theme::Id cachedTheme_=sparamview::theme::Id::Light;
  qint64 cachedPalette_=0;
  QFont cachedFont_;
  QString cachedLanguage_;
  quint64 staticRenderCount_=0,paintCount_=0;
  std::shared_ptr<const si::channel::EyeData> data_;
  double thresholdV_=0,zoom_=1,shift_=0,cursor_=-1,lastX_=0;
  int view_=0;
  bool dragging_=false,multi_=false;
};

// 014: reuse the existing per-plot rendering, independent interaction and
// bounded backing layers. All panels share one immutable numerical result.
class EyePlotPanel final : public QWidget {
public:
  explicit EyePlotPanel(QThreadPool *previewPool,QWidget *parent=nullptr):QWidget(parent) {
    setObjectName(QStringLiteral("eyePlotPanel"));
    grid_=new QGridLayout(this);
    grid_->setContentsMargins(0,0,0,0);
    grid_->setSpacing(4);
    primary_=new EyePlotWidget(previewPool,this);
    waveform_=new EyePlotWidget(previewPool,this);
    waveform_->setObjectName(QStringLiteral("eyeWaveformGraph"));
    response_=new EyePlotWidget(previewPool,this);
    response_->setObjectName(QStringLiteral("eyeResponseGraph"));
    waveform_->setView(1); response_->setView(2);
    waveform_->setMulti(true); response_->setMulti(true);
    waveform_->hide();response_->hide();
    arrange(false);
  }
  void setData(const std::shared_ptr<const si::channel::EyeData> &data,double threshold) {
    for(auto *plot:{primary_,waveform_,response_})plot->setData(data,threshold);
  }
  void setView(int index) {
    index=std::clamp(index,0,3);
    const bool multi=index==3;
    primary_->setMulti(multi);
    primary_->setView(multi?0:index);
    waveform_->setVisible(multi);response_->setVisible(multi);
    if(!multi) {waveform_->releaseLayer();response_->releaseLayer();}
    multi_=multi;
    arrange(multi_ && width()>=820);
    updateGeometry();
  }
  void refreshPlots() {
    for(auto *plot:{primary_,waveform_,response_})plot->update();
  }
  EyePanelSnapshot snapshot() const {
    return {{primary_->snapshot(),waveform_->snapshot(),response_->snapshot()},
            ThemeManager::colors(ThemeManager::current()).canvas,multi_?3:1};
  }

protected:
  void resizeEvent(QResizeEvent *e) override {
    QWidget::resizeEvent(e);
    const bool wide=multi_ && e->size().width()>=820;
    if(wide!=wide_)arrange(wide);
  }
private:
  void arrange(bool wide) {
    wide_=wide;
    for(auto *plot:{primary_,waveform_,response_})grid_->removeWidget(plot);
    for(int i=0;i<3;++i)grid_->setRowStretch(i,0);
    grid_->setColumnStretch(0,1);grid_->setColumnStretch(1,wide?1:0);
    grid_->addWidget(primary_,0,0,1,wide?2:1);
    grid_->setRowStretch(0,multi_?3:1);
    if(multi_) {
      grid_->addWidget(waveform_,1,0);
      grid_->addWidget(response_,wide?1:2,wide?1:0);
      grid_->setRowStretch(1,2);
      if(!wide)grid_->setRowStretch(2,2);
    }
  }
  QGridLayout *grid_=nullptr;
  EyePlotWidget *primary_=nullptr,*waveform_=nullptr,*response_=nullptr;
  bool multi_=false,wide_=false;
};

}
struct AsyncScheduler::Ticket {
  Feature feature;
  quint64 generation;
  QPointer<QObject> recipient;
  std::shared_ptr<std::atomic_bool> cancelled = std::make_shared<std::atomic_bool>(false);
  std::shared_ptr<std::atomic_int> progress = std::make_shared<std::atomic_int>(0);
  QFutureWatcher<WorkOutcome> *watcher = nullptr;
  WorkCompletion completion;
};

AsyncScheduler::AsyncScheduler(QObject *parent) : QObject(parent) {
  pool_.setMaxThreadCount(4);
  pool_.setExpiryTimeout(30000);
  exportPool_.setMaxThreadCount(1);
  eyePreviewPool_.setMaxThreadCount(1);
}
AsyncScheduler::~AsyncScheduler() {
  invalidate();
  // Workers capture only value data/atomics, never QObject pointers. Shutdown
  // cooperatively; an engine must check cancellation at bounded intervals.
  cancelExport();
  exportPool_.waitForDone();
  eyePreviewPool_.waitForDone();
  pool_.waitForDone();
}
quint64 AsyncScheduler::submit(Feature feature, QObject *recipient,
                              AsyncWork work, WorkCompletion completion) {
  if (!recipient || !work || !completion)
    throw std::invalid_argument("Analysis job requires a live recipient, work and completion");
  if (running(feature) || tickets_.size() >= featureCount)
    throw std::runtime_error("Analysis worker capacity exceeded");
  const quint64 id = ++serial_;
  auto ticket = std::make_shared<Ticket>();
  ticket->feature = feature;
  ticket->generation = generation_;
  ticket->recipient = recipient;
  ticket->completion = std::move(completion);
  auto *watcher = new QFutureWatcher<WorkOutcome>(this);
  ticket->watcher = watcher;
  tickets_.insert(id, ticket);
  connect(watcher, &QFutureWatcher<WorkOutcome>::finished, this, [this, id] {
    auto ticket = tickets_.take(id);
    if (!ticket) return;
    const bool stale = ticket->generation != generation_;
    WorkOutcome outcome;
    try {
      outcome = ticket->watcher->result();
    } catch (const std::exception &e) {
      outcome = {si::channel::Status::Error, QString::fromUtf8(e.what())};
    } catch (...) {
      outcome = {si::channel::Status::Error, QStringLiteral("Unknown worker failure")};
    }
    ticket->watcher->deleteLater();
    // No callback into a destroyed window. A cancelled/stale calculation must
    // never be published as a valid result.
    if (ticket->recipient) ticket->completion(outcome, stale);
  });
  try {
    auto future = QtConcurrent::run(&pool_,
        [work = std::move(work), cancelled = ticket->cancelled,
         progress = ticket->progress]() -> WorkOutcome {
          try {
            if (cancelled->load(std::memory_order_acquire))
              return {si::channel::Status::Cancelled, QStringLiteral("Cancelled")};
            auto outcome = work(*cancelled, *progress);
            if (cancelled->load(std::memory_order_acquire))
              return {si::channel::Status::Cancelled, QStringLiteral("Cancelled")};
            return outcome;
          } catch (const si::Cancelled &) {
            return {si::channel::Status::Cancelled, QStringLiteral("Calculation cancelled")};
          } catch (const std::exception &e) {
            if(cancelled->load(std::memory_order_acquire))
              return {si::channel::Status::Cancelled, QStringLiteral("Calculation cancelled")};
            return {si::channel::Status::Error, QString::fromUtf8(e.what())};
          } catch (...) {
            return {si::channel::Status::Error, QStringLiteral("Unknown worker failure")};
          }
        });
    watcher->setFuture(future);
  } catch (...) {
    tickets_.remove(id);
    delete watcher;
    throw;
  }
  return id;
}
void AsyncScheduler::cancel(Feature feature) {
  for (auto it = tickets_.begin(); it != tickets_.end(); ++it)
    if (it.value()->feature == feature)
      it.value()->cancelled->store(true, std::memory_order_release);
}
void AsyncScheduler::invalidate() {
  cancelExport();
  ++generation_;
  for (auto it = tickets_.begin(); it != tickets_.end(); ++it)
    it.value()->cancelled->store(true, std::memory_order_release);
}
bool AsyncScheduler::running(Feature feature) const {
  for (auto it = tickets_.cbegin(); it != tickets_.cend(); ++it)
    if (it.value()->feature == feature) return true;
  return false;
}
int AsyncScheduler::progress(Feature feature) const {
  for (auto it = tickets_.cbegin(); it != tickets_.cend(); ++it)
    if (it.value()->feature == feature)
      return std::clamp(it.value()->progress->load(std::memory_order_relaxed), 0, 100);
  return 0;
}
int AsyncScheduler::inFlight() const { return int(tickets_.size()); }
std::shared_ptr<ExportJob> AsyncScheduler::submitExport(QObject *recipient, ExportWork work,
                                                        ExportCompletion completion) {
  if(exportJob_ || exportSuspended_ || !recipient || !work || !completion)return {};
  auto job=std::make_shared<ExportJob>();
  auto *watcher=new QFutureWatcher<ExportOutcome>(this);
  QPointer<QObject> guard(recipient);
  exportJob_=job;
  connect(watcher,&QFutureWatcher<ExportOutcome>::finished,this,
          [this,job,watcher,guard,completion=std::move(completion)] {
    ExportOutcome outcome;
    try { outcome=watcher->result(); }
    catch(const std::exception &e) { outcome={ExportStatus::Failed,QString::fromUtf8(e.what())}; }
    catch(...) { outcome={ExportStatus::Failed,QStringLiteral("Unknown export failure")}; }
    if(exportJob_==job)exportJob_.reset();
    watcher->deleteLater();
    if(guard)completion(outcome);
  });
  try {
    watcher->setFuture(QtConcurrent::run(&exportPool_,[job,work=std::move(work)] {
      try {
        if(job->cancelled())return ExportOutcome{ExportStatus::Cancelled,{}};
        return work(*job);
      } catch(const std::exception &e) {
        return job->cancelled()?ExportOutcome{ExportStatus::Cancelled,{}}:
          ExportOutcome{ExportStatus::Failed,QString::fromUtf8(e.what())};
      } catch(...) {
        return ExportOutcome{ExportStatus::Failed,QStringLiteral("Unknown export failure")};
      }
    }));
  } catch(...) {
    exportJob_.reset();
    delete watcher;
    throw;
  }
  return job;
}

AnalysisWindow::AnalysisWindow(Feature feature, AsyncScheduler *scheduler,
                               QWidget *owner)
    : QWidget(owner, Qt::Window), feature_(feature), scheduler_(scheduler) {
  setAttribute(Qt::WA_DeleteOnClose);
  setObjectName(QStringLiteral("channelAnalysisWindow") + labelFor(feature));
  setWindowTitle(QStringLiteral("SParamView · ") + labelFor(feature));
  setMinimumSize(300,240);
  // Build the feature-specific controls before connecting input changes.
  // The same window owns the settings, plot and details for one analysis.
  auto *frameLayout=new QVBoxLayout(this);
  // Scrollable children must not impose their content minima on native geometry.
  frameLayout->setSizeConstraint(QLayout::SetNoConstraint);
  frameLayout->setContentsMargins(8,8,8,8);
  frameLayout->setSpacing(6);
  auto *heading=new QHBoxLayout;
  frameLayout->addLayout(heading);
  auto *splitter=new QSplitter(Qt::Horizontal,this);
  splitter->setObjectName(QStringLiteral("analysisWorkspaceSplitter"));
  splitter->setChildrenCollapsible(false);
  auto *resultsPanel=new QWidget;
  resultsPanel->setMinimumWidth(0);
  auto *outer=new QVBoxLayout(resultsPanel);
  outer->setContentsMargins(0,0,0,0);
  outer->setSpacing(5);
  frameLayout->addWidget(splitter,1);
  auto *header = new QLabel(QStringLiteral("<b>") + labelFor(feature_) +
       QStringLiteral("</b> — Channel Analysis"));
  header->setTextFormat(Qt::RichText);
  heading->addWidget(header,1);
  auto *guide=new QLabel;
  guide->setObjectName(QStringLiteral("analysisInterpretation"));
  guide->setWordWrap(true);
  guide->setTextFormat(Qt::PlainText);
  guide->setAlignment(Qt::AlignLeft | Qt::AlignTop);
  guide->setTextInteractionFlags(Qt::TextSelectableByMouse);
  guide->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
  guide->setText(feature_==Feature::Ild?QStringLiteral(
    "ILD — How to read\n\nGood: deviation near 0 dB means smooth loss relative to the fitted trend.\n\nInvestigate: large absolute peaks may indicate loss irregularities.\n\nLimit: low ILD does not imply low insertion loss. No standard PASS limit."):
    feature_==Feature::Icn?QStringLiteral(
    "ICN — How to read\n\nGood: lower RMS and weighted PSD under identical TX/RX and frequency-band settings.\n\nInvestigate: steep cumulative growth identifies contributing bands; compare individual paths.\n\nLimit: RSS assumes independent paths, not measured correlation. No standard PASS limit."):
    QStringLiteral("Eye Diagram — How to read\n\nGood: larger eye height and width suggest more simulated decision margin.\n\nInvestigate: closed or overlapping levels indicate risk.\n\nLimit: threshold and sampling lines are model conditions, not a PHY mask or BER measurement."));
  auto *settingsToggle=new QToolButton;
  settingsToggle->setObjectName(QStringLiteral("analysisSettingsToggle"));
  settingsToggle->setText(QStringLiteral("Settings"));
  settingsToggle->setCheckable(true);
  settingsToggle->setChecked(true);
  settingsToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  settingsToggle->setArrowType(Qt::DownArrow);
  heading->addWidget(settingsToggle);
  auto *panel=new QWidget;
  auto *form = new QFormLayout(panel);
  auto configureForm=[](QFormLayout *layout) {
    layout->setContentsMargins(6,6,6,6);
    layout->setHorizontalSpacing(8);
    layout->setVerticalSpacing(5);
    layout->setRowWrapPolicy(QFormLayout::WrapLongRows);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  };
  configureForm(form);
  connect(settingsToggle,&QToolButton::toggled,settingsToggle,[settingsToggle](bool checked){
    settingsToggle->setArrowType(checked?Qt::DownArrow:Qt::RightArrow);
  });
  source_ = new QComboBox;
  source_->setObjectName(QStringLiteral("analysisSource"));
  victim_ = new QComboBox;
  victim_->setObjectName(QStringLiteral("analysisVictim"));
  for(auto *combo:{source_,victim_}) {
    combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    combo->setMinimumContentsLength(12);
    connect(combo,&QComboBox::currentTextChanged,combo,[combo](const QString &text){
      combo->setToolTip(text);
    });
  }
  // The supported features retain this hidden control for shared logic; own it even without a layout row.
  aggressor_ = new QComboBox(panel);
  aggressor_->setObjectName(QStringLiteral("analysisAggressor"));
  direction_ = new QComboBox;
  direction_->addItems({QStringLiteral("Forward"), QStringLiteral("Reverse")});
  direction_->setObjectName(QStringLiteral("analysisDirection"));
  // Eye omits the start-frequency row but still uses the internal control.
  fromGhz_ = new QDoubleSpinBox(panel);
  toGhz_ = new QDoubleSpinBox;
  for (auto *spin : {fromGhz_, toGhz_}) {
    spin->setRange(0, 100000);
    spin->setDecimals(9);
    spin->setSuffix(QStringLiteral(" GHz"));
  }
  toGhz_->setValue(30);
  if (feature_ == Feature::Ild) {
    fromGhz_->setObjectName(QStringLiteral("ildStartGhz"));
    toGhz_->setObjectName(QStringLiteral("ildStopGhz"));
    fitModel_ = new QComboBox;
    fitModel_->setObjectName(QStringLiteral("ildFitModel"));
    fitModel_->addItems({QStringLiteral("Linear"), QStringLiteral("Root + linear"),
                         QStringLiteral("Root + linear + quadratic")});
    fitModel_->setCurrentIndex(1);
  }
  if(feature_ == Feature::Icn) {
    fromGhz_->setObjectName(QStringLiteral("icnStartGhz"));
    toGhz_->setObjectName(QStringLiteral("icnStopGhz"));
    icnAggressors_=new QListWidget;
    icnAggressors_->setObjectName(QStringLiteral("icnAggressorList"));
    icnAggressors_->setMinimumHeight(100);
    icnIndependent_=new QCheckBox(QStringLiteral("Use independent-path RSS model (assumed, not measured)"));
    icnIndependent_->setToolTip(QStringLiteral("Default exploratory model; uncheck to disallow multi-path RSS. Physical correlation is not established, including NEXT/FEXT from the same aggressor."));
    icnIndependent_->setObjectName(QStringLiteral("icnIndependentAssumption"));
    icnIndependent_->setChecked(true);
    icnBaud_=new QDoubleSpinBox;
    icnBaud_->setObjectName(QStringLiteral("icnSymbolRate"));
    icnBaud_->setRange(0.001,1000);icnBaud_->setDecimals(9);
    icnBaud_->setSuffix(QStringLiteral(" GBd"));icnBaud_->setValue(4);
    icnVpp_=new QDoubleSpinBox;
    icnVpp_->setObjectName(QStringLiteral("icnTxVpp"));
    icnVpp_->setRange(0,100000);icnVpp_->setDecimals(3);
    icnVpp_->setSuffix(QStringLiteral(" mVpp"));icnVpp_->setValue(800);
    icnRise_=new QDoubleSpinBox;
    icnRise_->setObjectName(QStringLiteral("icnRiseTime"));
    icnRise_->setRange(0,100000);icnRise_->setDecimals(3);
    icnRise_->setSuffix(QStringLiteral(" ps (10–90%)"));icnRise_->setValue(30);
    icnRx_=new QDoubleSpinBox;
    icnRx_->setObjectName(QStringLiteral("icnRxBandwidth"));
    icnRx_->setRange(0.001,1000);icnRx_->setDecimals(9);
    icnRx_->setSuffix(QStringLiteral(" GHz"));icnRx_->setValue(10);
  }
  form->addRow(QStringLiteral("Source / Revision"), source_);
  form->addRow(QStringLiteral("Victim Channel"), victim_);
  aggressor_->hide();
  form->addRow(QStringLiteral("Direction"), direction_);
  if(feature_==Feature::Ild)
    form->addRow(QStringLiteral("Fit model"),fitModel_);
  if(feature_!=Feature::Eye) {
    form->addRow(QStringLiteral("Start frequency"), fromGhz_);
    form->addRow(QStringLiteral("Stop frequency"), toGhz_);
  } else {
    fromGhz_->hide();
    fromGhz_->setValue(0);
    toGhz_->setObjectName(QStringLiteral("eyeAnalysisCapGhz"));
    toGhz_->setValue(10);
    eyeMode_=new QComboBox;
    eyeMode_->setObjectName(QStringLiteral("eyeMode"));
    eyeMode_->addItems({QStringLiteral("Required: choose mode"),
                        QStringLiteral("Single-ended"),QStringLiteral("Differential")});
    eyeBitRate_=new QDoubleSpinBox;
    eyeBitRate_->setObjectName(QStringLiteral("eyeBitRateGbps"));
    eyeReference_=new QDoubleSpinBox;
    eyeReference_->setObjectName(QStringLiteral("eyeReferenceGhz"));
    for(auto *spin:{eyeBitRate_,eyeReference_}) {
      spin->setRange(0,1000);
      spin->setDecimals(9);
      spin->setSpecialValueText(QStringLiteral("Required"));
    }
    eyeBitRate_->setSuffix(QStringLiteral(" Gbps"));
    eyeReference_->setSuffix(QStringLiteral(" GHz"));
    eyePattern_=new QComboBox;
    eyePattern_->setObjectName(QStringLiteral("eyePattern"));
    eyePattern_->addItem(QStringLiteral("PRBS7"),int(si::channel::EyePattern::Prbs7));
    eyePattern_->addItem(QStringLiteral("Alternating"),int(si::channel::EyePattern::Alternating));
    eyePattern_->addItem(QStringLiteral("Custom bits"),int(si::channel::EyePattern::CustomBits));
    eyeBits_=new QLineEdit;
    eyeBits_->setObjectName(QStringLiteral("eyeCustomBits"));
    eyeBits_->setPlaceholderText(QStringLiteral("Binary sequence e.g. 00101110"));
    eyeBits_->setMaxLength(65536);
    eyeBits_->setEnabled(false);
    eyeFft_=new QComboBox;
    eyeFft_->setObjectName(QStringLiteral("eyeFftLength"));
    for(int n=1024;n<=65536;n*=2)eyeFft_->addItem(QString::number(n));
    eyeFft_->setCurrentText(QStringLiteral("8192"));
    eyeSamples_=new QComboBox;
    eyeSamples_->setObjectName(QStringLiteral("eyeSamplesPerUi"));
    for(int n=8;n<=128;n*=2)eyeSamples_->addItem(QString::number(n));
    eyeSamples_->setCurrentText(QStringLiteral("32"));
    eyeView_=new QComboBox;
    eyeView_->setObjectName(QStringLiteral("eyePlotView"));
    eyeView_->addItems({QStringLiteral("Eye overlay (2 UI)"),
                        QStringLiteral("TX / RX waveform"),
                        QStringLiteral("Impulse / Unit pulse"),
                        QStringLiteral("All three graphs")});
    if(!sparamview::preferences::automated()) {
      const int saved=sparamview::preferences::store().value("eye/v1/plotView",0).toInt();
      eyeView_->setCurrentIndex(std::clamp(saved,0,3));
    }
    const QStringList fields={
      QStringLiteral("TX incident low (mV)"),QStringLiteral("TX incident high (mV)"),
      QStringLiteral("TX source (ohm)"),QStringLiteral("RX termination (ohm)"),
      QStringLiteral("RX threshold (mV)"),QStringLiteral("RX input minimum (mV)"),
      QStringLiteral("RX input maximum (mV)")};
    const QStringList names={
      QStringLiteral("eyeTxLowMv"),QStringLiteral("eyeTxHighMv"),
      QStringLiteral("eyeTxSourceOhm"),QStringLiteral("eyeRxTerminationOhm"),
      QStringLiteral("eyeRxThresholdMv"),QStringLiteral("eyeRxMinimumMv"),
      QStringLiteral("eyeRxMaximumMv")};
    auto *manualTabs=new QTabWidget;
    manualTabs->setObjectName(QStringLiteral("eyeManualSettingsTabs"));
    auto addSettingsTab=[&](const QString &name) {
      auto *tab=new QWidget;
      auto *layout=new QFormLayout(tab);
      configureForm(layout);
      manualTabs->addTab(tab,name);
      return layout;
    };
    auto *signalForm=addSettingsTab(QStringLiteral("Signal"));
    auto *waveformForm=addSettingsTab(QStringLiteral("Pattern / FFT"));
    auto *electricalForm=addSettingsTab(QStringLiteral("TX / RX"));
    signalForm->addRow(QStringLiteral("Transfer mode"),eyeMode_);
    signalForm->addRow(QStringLiteral("NRZ bit rate"),eyeBitRate_);
    signalForm->addRow(QStringLiteral("Nyquist (coupled)"),eyeReference_);
    signalForm->addRow(QStringLiteral("Analysis cap"),toGhz_);
    waveformForm->addRow(QStringLiteral("Pattern"),eyePattern_);
    waveformForm->addRow(QStringLiteral("Custom pattern"),eyeBits_);
    waveformForm->addRow(QStringLiteral("FFT samples"),eyeFft_);
    waveformForm->addRow(QStringLiteral("Samples per UI"),eyeSamples_);
    for(int i=0;i<7;++i) {
      eyeElectrical_[size_t(i)]=new QLineEdit;
      eyeElectrical_[size_t(i)]->setObjectName(names[i]);
      eyeElectrical_[size_t(i)]->setPlaceholderText(
        QStringLiteral("Required — physical reference-plane value"));
      electricalForm->addRow(fields[i],eyeElectrical_[size_t(i)]);
    }
    form->addRow(manualTabs);
  }
  if(feature_==Feature::Icn) {
    form->addRow(new QLabel(QStringLiteral("NEXT / FEXT paths (check multiple)")));
    form->addRow(icnAggressors_);
    icnIndependent_->setText(QStringLiteral("Independent-path RSS (assumed)"));
    form->addRow(icnIndependent_);
    form->addRow(QStringLiteral("NRZ symbol rate"),icnBaud_);
    form->addRow(QStringLiteral("TX amplitude (pp)"),icnVpp_);
    form->addRow(QStringLiteral("Rise time"),icnRise_);
    form->addRow(QStringLiteral("RX bandwidth"),icnRx_);
  }
  // Keep the settings panel alive when collapsed so reopening it preserves
  // the user's inputs and existing signal connections.
  auto *settingsScroll=new QScrollArea;
  settingsScroll->setObjectName(feature_==Feature::Eye?QStringLiteral("eyeSettingsScroll"):QStringLiteral("analysisSettingsScroll"));
  settingsScroll->setWidgetResizable(true);
  settingsScroll->setWidget(panel);
  settingsScroll->setMinimumSize(0,0);
  settingsScroll->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
  splitter->addWidget(settingsScroll);
  splitter->addWidget(resultsPanel);
  splitter->setStretchFactor(0,0);
  splitter->setStretchFactor(1,1);
  splitter->setSizes({340,620});
  connect(settingsToggle,&QToolButton::toggled,settingsScroll,&QWidget::setVisible);
  auto *controls = new QHBoxLayout;
  run_ = new QPushButton(QStringLiteral("Run"));
  run_->setObjectName(QStringLiteral("analysisRun"));
  run_->setToolTip(QStringLiteral("Numerical engine pending in a later 012 stage"));
  run_->setEnabled(false);
  cancel_ = new QPushButton(QStringLiteral("Cancel"));
  cancel_->setObjectName(QStringLiteral("analysisCancel"));
  cancel_->setEnabled(false);
  if(feature_==Feature::Eye) {
    eyePreview_=new QPushButton(QStringLiteral("Auto Preview"));
    eyePreview_->setObjectName(QStringLiteral("eyeAutoPreview"));
    eyePreview_->setToolTip(QStringLiteral("Assumed matched, 400 mVpp NRZ preview; uses source phase, qualified DC conditioning and bandwidth, not actual PHY settings."));
    eyePreview_->setAutoDefault(false);
    eyePreview_->setEnabled(false);
    controls->addWidget(eyePreview_);
    run_->setText(QStringLiteral("Run Manual"));
    connect(eyePreview_,&QPushButton::clicked,this,[this]{launchEye(true);});
  }
  if(feature_==Feature::Ild || feature_==Feature::Icn) {
    autoAnalysis_=new QPushButton(QStringLiteral("Auto Analysis"));
    autoAnalysis_->setObjectName(QStringLiteral("analysisAuto"));
    autoAnalysis_->setEnabled(false);
    autoAnalysis_->setToolTip(QStringLiteral("Derive measured band and use explicit exploratory assumptions; not a PHY or standard compliance test."));
    controls->addWidget(autoAnalysis_);
    run_->setText(QStringLiteral("Run Manual"));
    connect(autoAnalysis_,&QPushButton::clicked,this,[this] {
      if(feature_==Feature::Ild) launchIld(true);
      else if(feature_==Feature::Icn) launchIcn(true);
    });
  }
  controls->addWidget(run_);
  controls->addWidget(cancel_);
  progress_ = new QProgressBar;
  progress_->setRange(0, 100);
  progress_->setValue(0);
  progress_->setObjectName(QStringLiteral("analysisProgress"));
  controls->addWidget(progress_, 1);
  frameLayout->addLayout(controls);
  auto *plotScroll=new QScrollArea;
  plotScroll->setObjectName(QStringLiteral("analysisPlotScroll"));
  plotScroll->setWidgetResizable(true);
  plotScroll->setMinimumSize(0,0);
  plotScroll->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
  auto *plotPanel=new QWidget;
  auto *plotLayout=new QVBoxLayout(plotPanel);
  plotLayout->setContentsMargins(0,0,0,0);
  plotLayout->setSpacing(0);
  plotScroll->setWidget(plotPanel);
  auto *detailsTabs=new QTabWidget;
  detailsTabs->setObjectName(QStringLiteral("analysisDetailsTabs"));
  // Tabs share a stable viewport; long text scrolls, never resizes the graph.
  detailsTabs->setFixedHeight(124);
  auto *pageScroll=new QScrollArea;
  pageScroll->setObjectName(QStringLiteral("analysisPageScroll"));
  pageScroll->setWidgetResizable(true);
  auto *detailsPage=new QWidget;
  auto *detailsLayout=new QVBoxLayout(detailsPage);
  detailsLayout->setContentsMargins(6,4,6,4);
  detailsLayout->setSpacing(4);
  pageScroll->setWidget(detailsPage);
  detailsTabs->addTab(pageScroll,QStringLiteral("Results / warnings"));
  auto *guideScroll=new QScrollArea;
  guideScroll->setObjectName(QStringLiteral("analysisGuideScroll"));
  guideScroll->setWidgetResizable(true);
  auto *guidePage=new QWidget;
  auto *guideLayout=new QVBoxLayout(guidePage);
  guideLayout->setContentsMargins(10,8,10,8);
  guideLayout->addWidget(guide);
  guideLayout->addStretch();
  guideScroll->setWidget(guidePage);
  detailsTabs->addTab(guideScroll,QStringLiteral("How to read"));
  statusLabel_ = new QLabel;
  statusLabel_->setObjectName(QStringLiteral("analysisStatus"));
  statusLabel_->setWordWrap(true);
  detailsLayout->addWidget(statusLabel_);
  graphPlaceholder_ = new QLabel(QStringLiteral("No numerical data. Analysis engine is not installed."));
  graphPlaceholder_->setObjectName(QStringLiteral("analysisGraphPlaceholder"));
  graphPlaceholder_->setAlignment(Qt::AlignCenter);
  graphPlaceholder_->setMinimumHeight(180);
  graphPlaceholder_->setFrameStyle(QFrame::StyledPanel);
  plotLayout->addWidget(graphPlaceholder_,1);
  if(feature_ == Feature::Ild) {
    graphPlaceholder_->hide();
    auto *ildPlot=new IldPlotWidget(this);
    ildGraph_=ildPlot;
    auto *detailY=new QCheckBox(QStringLiteral("Detail Y range"));
    detailY->setObjectName(QStringLiteral("ildDetailYRange"));
    detailY->setToolTip(QStringLiteral("Optional detail view for an isolated first frequency point; unchecked shows full range."));
    heading->insertWidget(1,detailY);
    connect(detailY,&QCheckBox::toggled,ildPlot,&IldPlotWidget::setDetailYRange);
    plotLayout->addWidget(ildGraph_,1);
  } else if(feature_==Feature::Icn) {
    graphPlaceholder_->hide();
    auto *view=new QComboBox;
    view->setObjectName(QStringLiteral("icnPlotView"));
    view->addItems({QStringLiteral("All three graphs"),QStringLiteral("NEXT/FEXT power sum"),QStringLiteral("Weighted noise PSD"),QStringLiteral("Cumulative RMS (including total)")});
    view->setCurrentIndex(3);
    outer->addWidget(view);
    icnGraph_=new IcnPlotWidget(this);
    static_cast<IcnPlotWidget *>(icnGraph_)->setPanel(3);
    connect(view,&QComboBox::currentIndexChanged,this,[this](int v){
      static_cast<IcnPlotWidget *>(icnGraph_)->setPanel(v);
    });
    plotLayout->addWidget(icnGraph_,1);
    icnContributions_=new QLabel(QStringLiteral("Select NEXT/FEXT paths to display individual contributions."));
    icnContributions_->setObjectName(QStringLiteral("icnContributions"));
    icnContributions_->setWordWrap(true);
    detailsLayout->addWidget(icnContributions_);
  } else if(feature_==Feature::Eye) {
    graphPlaceholder_->hide();
    eyeGraph_=new EyePlotPanel(scheduler_?scheduler_->eyePreviewPool():nullptr,this);
    static_cast<EyePlotPanel *>(eyeGraph_)->setView(eyeView_->currentIndex());
    outer->addWidget(eyeView_);
    plotLayout->addWidget(eyeGraph_,1);
    eyeMetrics_=new QLabel(QStringLiteral("Simulated Channel Eye — Not Measured / Not PHY Compliance"));
    eyeMetrics_->setObjectName(QStringLiteral("eyeMetrics"));
    eyeMetrics_->setWordWrap(true);
    detailsLayout->addWidget(eyeMetrics_);
  }
  detailsLayout->addStretch();
  outer->addWidget(plotScroll,1);
  outer->addWidget(detailsTabs);
  // Route exports through the active feature. The buttons are shared,
  // but each handler needs the corresponding result and plot format.
  auto *exports = new QHBoxLayout;
  csv_ = new QPushButton(QStringLiteral("Export CSV"));
  png_ = new QPushButton(QStringLiteral("Export PNG"));
  csv_->setObjectName(QStringLiteral("analysisCsv"));
  png_->setObjectName(QStringLiteral("analysisPng"));
  csv_->setEnabled(false);
  png_->setEnabled(false);
  exports->addWidget(csv_);
  exports->addWidget(png_);
  exports->addStretch();
  frameLayout->addLayout(exports);
  setStatus(si::channel::Status::NotEvaluated,
            QStringLiteral("Engine not yet implemented; no simulated or conformant results"));
  connect(cancel_, &QPushButton::clicked, this, [this] { cancelWork(); });
  if(feature_ == Feature::Ild) {
    connect(run_, &QPushButton::clicked,this,[this]{launchIld();});
    connect(csv_, &QPushButton::clicked,this,[this]{exportIldCsv();});
    connect(png_, &QPushButton::clicked,this,[this]{exportIldPng();});
    connect(fitModel_, &QComboBox::currentIndexChanged,this,[this]{invalidateRequest();});
  }
  if(feature_==Feature::Icn) {
    connect(run_,&QPushButton::clicked,this,[this]{launchIcn();});
    connect(csv_,&QPushButton::clicked,this,[this]{exportIcnCsv();});
    connect(png_,&QPushButton::clicked,this,[this]{exportIcnPng();});
    connect(icnAggressors_,&QListWidget::itemChanged,this,[this]{invalidateRequest();});
    connect(icnIndependent_,&QCheckBox::toggled,this,[this]{invalidateRequest();});
    for(auto *spin:{icnBaud_,icnVpp_,icnRise_,icnRx_})
      connect(spin,QOverload<double>::of(&QDoubleSpinBox::valueChanged),
              this,[this,spin](double){resolvedSpinValues_.remove(spin);invalidateRequest();});
    connect(victim_,&QComboBox::currentIndexChanged,this,[this]{
      populateIcnAggressors();
    });
  }
  if(feature_==Feature::Eye) {
    cancelExport_=new QPushButton(QStringLiteral("Cancel"),this);
    cancelExport_->setObjectName(QStringLiteral("eyeExportCancel"));
    cancelExport_->setEnabled(false);
    cancelExport_->hide();
    exportStatusLabel_=new QLabel(this);
    exportStatusLabel_->hide();
    exportStatusLabel_->setObjectName(QStringLiteral("eyeExportStatus"));
    exports->insertWidget(2,cancelExport_);
    exports->insertWidget(3,exportStatusLabel_);
    connect(cancelExport_,&QPushButton::clicked,this,[this]{cancelEyeExport();});
    connect(run_,&QPushButton::clicked,this,[this]{launchEye();});
    connect(csv_,&QPushButton::clicked,this,[this]{exportEyeCsv();});
    connect(png_,&QPushButton::clicked,this,[this]{exportEyePng();});
    connect(eyeMode_,&QComboBox::currentIndexChanged,this,[this]{invalidateRequest();});
    connect(eyePattern_,&QComboBox::currentIndexChanged,this,[this]{
      eyeBits_->setEnabled(eyePattern_->currentIndex()==2); invalidateRequest();
    });
    connect(eyeBits_,&QLineEdit::textChanged,this,[this]{invalidateRequest();});
    connect(eyeBitRate_,QOverload<double>::of(&QDoubleSpinBox::valueChanged),
      this,[this](double rate){
        if(eyeFrequencySync_)return;
        eyeFrequencySync_=true;
        resolvedSpinValues_.remove(eyeBitRate_);resolvedSpinValues_.remove(eyeReference_);
        { QSignalBlocker block(eyeReference_); eyeReference_->setValue(rate/2); }
        eyeFrequencySync_=false;invalidateRequest();
      });
    connect(eyeReference_,QOverload<double>::of(&QDoubleSpinBox::valueChanged),
      this,[this](double ref){
        if(eyeFrequencySync_)return;
        eyeFrequencySync_=true;
        resolvedSpinValues_.remove(eyeBitRate_);resolvedSpinValues_.remove(eyeReference_);
        { QSignalBlocker block(eyeBitRate_); eyeBitRate_->setValue(ref*2); }
        eyeFrequencySync_=false;invalidateRequest();
      });
    for(auto *combo:{eyeFft_,eyeSamples_})
      connect(combo,&QComboBox::currentIndexChanged,this,[this]{invalidateRequest();});
    connect(eyeView_,&QComboBox::currentIndexChanged,this,[this](int view){
      if(eyeGraph_) static_cast<EyePlotPanel *>(eyeGraph_)->setView(view);
      if(!sparamview::preferences::automated()) {
        auto prefs=sparamview::preferences::store();
        prefs.setValue("eye/v1/plotView",view);
      }
    });
    for(auto *edit:eyeElectrical_)
      connect(edit,&QLineEdit::textChanged,this,[this]{invalidateRequest();});
  }
  // A source change also changes the available channels. Rebuild those
  // choices before using the selection for another request.
  connect(source_, &QComboBox::currentIndexChanged, this, [this] {
    resolvedSpinValues_.clear();
    QSignalBlocker block(victim_);
    QSignalBlocker aggressiveBlock(aggressor_);
    victim_->clear();
    aggressor_->clear();
    const int index = source_->currentIndex();
    if (index >= 0 && index < context_.sources.size()) {
      const auto &selected = context_.sources[index];
      victim_->addItems(selected.channels);
      aggressor_->addItem(QStringLiteral("Select aggressor..."));
      aggressor_->addItems(selected.channels);
    }
    victim_->setToolTip(victim_->currentText());
    populateIcnAggressors();
    invalidateRequest();
  });
  for (auto *combo : {victim_, aggressor_, direction_})
    connect(combo, &QComboBox::currentIndexChanged, this, [this,combo] { if(combo!=aggressor_) resolvedSpinValues_.clear();invalidateRequest(); });
  for (auto *spin : {fromGhz_, toGhz_})
    connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this,spin](double) { resolvedSpinValues_.remove(spin);invalidateRequest(); });
  progressPoll_.setInterval(40);
  // Poll progress on the GUI thread so workers need no widget access.
  connect(&progressPoll_, &QTimer::timeout, this, [this] {
    if (scheduler_ && scheduler_->running(feature_))
      progress_->setValue(scheduler_->progress(feature_));
    else progressPoll_.stop();
  });
  using namespace sparamview::ui_language;
  Bindings translated;
  // Fixed constructor labels; dynamic results and source/channel data are excluded.
  for(auto *label:findChildren<QLabel *>()) {
    if(label==statusLabel_ || label==icnContributions_ || label==eyeMetrics_ || label==exportStatusLabel_ || label==header) continue;
    bindUiText(translated,label,label->text(),[](QLabel *w,const QString &s){w->setText(s);});
  }
  for(auto *button:findChildren<QAbstractButton *>()) {
    bindUiText(translated,button,button->text(),[](QAbstractButton *w,const QString &s){w->setText(s);});
    if(button!=run_) bindUiText(translated,button,button->toolTip(),[](QAbstractButton *w,const QString &s){w->setToolTip(s);});
  }
  for(auto *edit:findChildren<QLineEdit *>())
    bindUiText(translated,edit,edit->placeholderText(),[](QLineEdit *w,const QString &s){w->setPlaceholderText(s);});
  for(auto *spin:findChildren<QDoubleSpinBox *>())
    bindUiText(translated,spin,spin->specialValueText(),[](QDoubleSpinBox *w,const QString &s){w->setSpecialValueText(s);});
  for(auto *box:{direction_,fitModel_,eyeMode_,eyePattern_,eyeView_,findChild<QComboBox *>("icnPlotView")})
    if(box) bindCombo(translated,box);
  for(auto *tab:findChildren<QTabWidget *>()) {
    QStringList sources;
    for(int i=0;i<tab->count();++i) sources<<tab->tabText(i);
    translated.push_back([tab,sources](Language value){
      for(int i=0;i<sources.size();++i) tab->setTabText(i,menuText(sources[i],value));
    });
  }
  translated.push_back([this,header](Language value){
    const auto title=menuText(labelFor(feature_),value);
    setWindowTitle(QStringLiteral("SParamView · ")+title);
    header->setText(QStringLiteral("<b>")+title+QStringLiteral("</b> — ")+menuText("Channel Analysis",value));
    statusLabel_->setText(menuText(statusName(status_),value)+QStringLiteral(" — ")+diagnosticText(statusDetailsSource_,value));
    statusLabel_->setToolTip(statusLabel_->text());
    for(auto *graph:{ildGraph_,icnGraph_}) if(graph) graph->update();
    if(eyeGraph_) static_cast<EyePlotPanel *>(eyeGraph_)->refreshPlots();
  });
  // Direct manager notification avoids event-filter order/platform dependence.
  languageRefresh_=[this, translated=std::move(translated)](const QString &codeValue) {
    const auto value=fromCode(codeValue);
    for(const auto &refresh:translated) refresh(value);
    run_->setText(menuText("Run Manual",value));
    const QSignalBlocker block(direction_);
    direction_->setItemText(0,menuText("Forward",value));
    direction_->setItemText(1,menuText("Reverse",value));
    QString runTip;
    if(feature_==Feature::Ild) runTip=ildProvider_?"Run verified ILD fit":"ILD source provider unavailable";
    if(feature_==Feature::Icn) runTip=icnProvider_?"Run generic band-limited NRZ ICN":"ICN source provider unavailable";
    if(feature_==Feature::Eye) runTip=eyeProvider_?"Run phase-preserving simulated NRZ Eye with explicit electrical conditions":"Verified Eye source provider unavailable";
    if(!runTip.isEmpty()) run_->setToolTip(menuText(runTip,value));
    renderResultPresentation();
  };
  refreshLanguage(code(current(this)));
  fitToScreen();
}
void AnalysisWindow::refreshLanguage(const QString &codeValue) {
  setProperty("sparamview.uiLanguage",codeValue);
  if(languageRefresh_) languageRefresh_(codeValue);
}
void AnalysisWindow::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  if(auto *handle=windowHandle()) {
    connect(handle,&QWindow::screenChanged,this,&AnalysisWindow::watchScreen,Qt::UniqueConnection);
    // Cocoa can resolve a different screen/frame or negotiate its initial size
    // during show. Apply the initial target once with the actual native screen,
    // after construction/context/localization. Reopening preserves user sizing.
    if(!initialNativeGeometryApplied_) {
      initialNativeGeometryApplied_=true;
      fitToScreen(handle->screen());
    }
    watchScreen(handle->screen());
  }
}
void AnalysisWindow::watchScreen(QScreen *screen) {
  QObject::disconnect(screenGeometryConnection_);
  if(!screen) return;
  screenGeometryConnection_=connect(screen,&QScreen::availableGeometryChanged,this,[this,screen](const QRect &){
    clampToScreen(screen);
  });
  clampToScreen(screen);
}
void AnalysisWindow::clampToScreen(QScreen *screen) {
  if(!screen || isMaximized() || isFullScreen()) return;
  sparamview::geometry::fitWindow(this,screen);

}
void AnalysisWindow::fitToScreen(QScreen *screen) {
  if(!screen) screen=QGuiApplication::screenAt(QCursor::pos());
  if(!screen) screen=QGuiApplication::primaryScreen();
  if(!screen) return;
  const QRect available=screen->availableGeometry();
  // Qt screen geometry is in logical pixels, including on Retina/HiDPI.
  // Use 75% of each work-area dimension, with a compact usability floor
  // where the screen allows it. Leave room for decorations.
  const QSize preferred(std::max(640,qRound(available.width()*0.75)),
                        std::max(480,qRound(available.height()*0.75)));
  const QSize bounded=preferred.boundedTo(QSize(std::max(300,available.width()-40),std::max(240,available.height()-80)));
  resize(bounded);
  move(available.x()+(available.width()-width())/2,available.y()+(available.height()-height())/2);
  if(isVisible()) sparamview::geometry::fitWindow(this,screen,true);
}
void AnalysisWindow::setStatus(si::channel::Status status, const QString &details) {
  status_ = status;
  if(feature_==Feature::Ild || feature_==Feature::Icn) {
    using si::channel::Status;
    const QString tone=status==Status::Warning ? QStringLiteral("warning") :
        (status==Status::Error || status==Status::InvalidSource) ? QStringLiteral("error") :
        QStringLiteral("normal");
    if(statusLabel_->property("resultTone").toString()!=tone) {
      statusLabel_->setProperty("resultTone",tone);
      statusLabel_->style()->unpolish(statusLabel_);
      statusLabel_->style()->polish(statusLabel_);
      statusLabel_->update();
    }
  }
  // Even a preflight failure before worker submission retires the old result.
  // A diagnostic status cannot coexist with an exportable normal plot.
  if (status != si::channel::Status::Valid && status != si::channel::Status::Warning) {
    clearIld();
    clearIcn();
    clearEye();
  }
  statusDetailsSource_ = details;
  summaryStatus_=false;
  statusLabel_->setText(sparamview::ui_language::textFor(this,statusName(status)) + QStringLiteral(" — ") + sparamview::ui_language::diagnosticText(details,sparamview::ui_language::current(this)));
  statusLabel_->setToolTip(statusLabel_->text());
  if(auto *tabs=findChild<QTabWidget *>(QStringLiteral("analysisDetailsTabs")))
    tabs->setCurrentIndex(0);
}
QString AnalysisWindow::resultSummary() const {
  if(ildResult_) {
    const auto &d=*ildResult_;
    return sparamview::ui_language::textFor(this,QStringLiteral("Band RMS %1 dB | peak abs %2 dB @ %3 GHz | %4 samples | %5–%6 GHz. Bandwidth-weighted fit; no standard PASS"))
    .arg(d.rmsDb,0,'g',6).arg(d.peakAbsoluteDb,0,'g',6)
    .arg(d.peakFrequencyHz/1e9,0,'g',7).arg(qulonglong(d.frequencyHz.size()))
    .arg(d.rangeStartHz/1e9,0,'g',7).arg(d.rangeStopHz/1e9,0,'g',7)+
      QStringLiteral(" | ")+sparamview::ui_language::textFor(this,QString::fromStdString(d.analysisMode))+QStringLiteral(": ")+
      sparamview::ui_language::textFor(this,QString::fromStdString(d.configurationReason));
  }
  if(icnResult_) {
    const auto &d=*icnResult_;
    return sparamview::ui_language::textFor(this,QStringLiteral(
    "NEXT %1 mV RMS | FEXT %2 mV RMS | Total %3 mV RMS | %4 paths%5 | %6–%7 GHz — Generic independent-path NRZ RSS, no standard PASS"))
    .arg(d.nextRmsV*1000,0,'g',7).arg(d.fextRmsV*1000,0,'g',7)
    .arg(d.totalRmsV*1000,0,'g',7).arg(qulonglong(d.aggressors.size()))
    .arg(d.bandLimited?sparamview::ui_language::textFor(this,QStringLiteral(" | BAND LIMITED")):QString())
    .arg(d.actualStartHz/1e9,0,'g',7).arg(d.actualStopHz/1e9,0,'g',7)+
      QStringLiteral(" | ")+sparamview::ui_language::textFor(this,QString::fromStdString(d.analysisMode))+QStringLiteral(": ")+
      sparamview::ui_language::textFor(this,QString::fromStdString(d.configurationReason))+
      QStringLiteral(" | %1 GBd, %2 mVpp, %3 ps, RX %4 GHz")
        .arg(d.settings.symbolRateHz/1e9,0,'g',7).arg(d.settings.txPeakToPeakV*1000,0,'g',7)
        .arg(d.settings.riseTimeSeconds*1e12,0,'g',7).arg(d.settings.rxBandwidthHz/1e9,0,'g',7);
  }
  return sparamview::ui_language::diagnosticText(statusDetailsSource_,sparamview::ui_language::current(this));
}
void AnalysisWindow::renderResultPresentation() {
  if(summaryStatus_ && (ildResult_ || icnResult_)) {
    statusLabel_->setText(sparamview::ui_language::textFor(this,statusName(status_))+QStringLiteral(" — ")+resultSummary());
    statusLabel_->setToolTip(statusLabel_->text());
  }
  renderIcnContributions();
  renderEyeMetrics();
}
double AnalysisWindow::spinSi(QDoubleSpinBox *spin,double displayToSi) const {
  return resolvedSpinValues_.value(spin,spin->value()*displayToSi);
}
void AnalysisWindow::seedSpin(QDoubleSpinBox *spin,double siValue,double displayToSi) {
  const QSignalBlocker block(spin);
  spin->setValue(siValue/displayToSi);
  resolvedSpinValues_.insert(spin,siValue);
}
QString AnalysisWindow::selectionIdentity() const {
  const int index = source_->currentIndex();
  if (index < 0 || index >= context_.sources.size()) return {};
  const auto &item = context_.sources[index];
  QString identity = item.sha256 + QLatin1Char('|') + item.revision + QLatin1Char('|') +
    item.mappingDigest + QLatin1Char('|') +
    item.channelIds.value(victim_->currentIndex()) + QLatin1Char('|') + victim_->currentText() +
    QLatin1Char('|') + aggressor_->currentText() + QLatin1Char('|') +
    QString::number(direction_->currentIndex()) + QLatin1Char('|') +
    QString::number(fromGhz_->value(), 'g', 17) + QLatin1Char('|') +
    QString::number(toGhz_->value(), 'g', 17) + QLatin1Char('|') +
    QString::number(fitModel_ ? fitModel_->currentIndex() : -1);
  if(feature_==Feature::Icn) {
    for(int k=0;k<icnAggressors_->count();++k) {
      auto *aggressorItem=icnAggressors_->item(k);
      if(aggressorItem->checkState()==Qt::Checked)
        identity+=QStringLiteral("|X")+QString::number(aggressorItem->data(Qt::UserRole).toInt())+
                  QStringLiteral("/") + QString::number(aggressorItem->data(Qt::UserRole+1).toInt());
    }
    identity+=icnIndependent_->isChecked()?QStringLiteral("|RSS_ASSUMED"):QStringLiteral("|RSS_DISABLED");
    for(auto *spin:{icnBaud_,icnVpp_,icnRise_,icnRx_})
      identity+=QStringLiteral("|")+QString::number(spin->value(),'g',17);
  }
  if(feature_==Feature::Eye) {
    identity+=QStringLiteral("|EYE|")+QString::number(eyeMode_->currentIndex())+
      QLatin1Char('|')+QString::number(eyePattern_->currentIndex())+
      QLatin1Char('|')+QString::number(eyeBitRate_->value(),'g',17)+
      QLatin1Char('|')+QString::number(eyeReference_->value(),'g',17)+
      QLatin1Char('|')+eyeFft_->currentText()+QLatin1Char('|')+
      eyeSamples_->currentText()+QLatin1Char('|')+eyeBits_->text();
    for(auto *edit:eyeElectrical_)
      identity+=QLatin1Char('|')+edit->text().trimmed();
  }
  return identity;
}
void AnalysisWindow::dismissEyeDcPrompt() {
  if(eyeDcPrompt_) {
    auto *dialog=eyeDcPrompt_.data();
    eyeDcPrompt_.clear();
    dialog->reject();
  }
}
void AnalysisWindow::invalidateRequest() {
  cancelWindowExports();
  clearIld();
  clearIcn();
  clearEye();
  const bool hadWork = scheduler_ && scheduler_->running(feature_);
  ++requestGeneration_;
  dismissEyeDcPrompt();
  if (scheduler_) scheduler_->cancel(feature_);
  cancel_->setEnabled(false);
  progress_->setValue(0);
  setStatus(hadWork || status_ == si::channel::Status::Valid ||
                    status_ == si::channel::Status::Warning
        ? si::channel::Status::Stale : si::channel::Status::NotEvaluated,
            QStringLiteral("Inputs changed; previous analysis is invalid"));
}
void AnalysisWindow::setContext(const AnalysisContext &context) {
  cancelWindowExports();
  resolvedSpinValues_.clear();
  clearIld();
  clearIcn();
  clearEye();
  const bool hadWork = scheduler_ && scheduler_->running(feature_);
  const bool hadResult = status_ == si::channel::Status::Valid ||
                         status_ == si::channel::Status::Warning;
  if (scheduler_) scheduler_->cancel(feature_);
  context_ = context;
  ++requestGeneration_;
  dismissEyeDcPrompt();
  progress_->setValue(0);
  cancel_->setEnabled(false);
  QSignalBlocker sourceBlock(source_);
  QSignalBlocker victimBlock(victim_);
  QSignalBlocker aggressorBlock(aggressor_);
  source_->clear();
  victim_->clear();
  aggressor_->clear();
  for (const auto &item : context_.sources)
    source_->addItem(item.revision);
  if (context_.activeSource >= 0 && context_.activeSource < context_.sources.size()) {
    source_->setCurrentIndex(context_.activeSource);
    const auto &item = context_.sources[context_.activeSource];
    victim_->addItems(item.channels);
    aggressor_->addItem(QStringLiteral("Select aggressor..."));
    aggressor_->addItems(item.channels);
  } else source_->setCurrentIndex(-1);
  source_->setToolTip(source_->currentText());
  victim_->setToolTip(victim_->currentText());
  populateIcnAggressors();
  setStatus(hadWork || hadResult ? si::channel::Status::Stale
           : si::channel::Status::NotEvaluated,
           (feature_ == Feature::Ild && ildProvider_) ||
            (feature_ == Feature::Icn && icnProvider_) ||
             (feature_ == Feature::Eye && eyeProvider_) ?
             QStringLiteral("Context updated; select channels and run the verified engine") :
             QStringLiteral("Context updated; analysis engine not installed"));
}
bool AnalysisWindow::startWork(AsyncWork work, bool automaticBand) {
  const int index = source_->currentIndex();
  if (!scheduler_ || !work || index < 0 || index >= context_.sources.size())
    return false;
  const auto &item = context_.sources[index];
  if (!item.mappingConfirmed || item.sha256.isEmpty() || item.mappingDigest.isEmpty() ||
      victim_->currentText().isEmpty() || (!automaticBand && feature_!=Feature::Eye && fromGhz_->value() >= toGhz_->value())) {
    setStatus(si::channel::Status::InvalidSource,
              QStringLiteral("Confirmed source, mapping and frequency band required"));
    return false;
  }
  if (scheduler_->running(feature_)) return false;
  const quint64 requestGeneration = ++requestGeneration_;
  const quint64 contextGeneration = context_.generation;
  const QString selected = selectionIdentity();
  QPointer<AnalysisWindow> guard(this);
  try {
    scheduler_->submit(feature_, this, std::move(work),
      [guard, selected, requestGeneration, contextGeneration]
      (const WorkOutcome &outcome, bool stale) {
        if (!guard) return;
        // A superseded callback must not change the status or controls of a newer request.
        if(requestGeneration != guard->requestGeneration_ ||
           contextGeneration != guard->context_.generation) return;
        guard->progressPoll_.stop();
        guard->cancel_->setEnabled(false);
        if (stale || selected != guard->selectionIdentity()) {
          guard->setStatus(si::channel::Status::Stale,
              QStringLiteral("Older result discarded after context/settings change"));
          return;
        }
        if(outcome.eyeDcConfirmation) {
          guard->setStatus(si::channel::Status::NotEvaluated,outcome.diagnostic);
          guard->progress_->setValue(0);
          // A plain Qt dialog is consistent across native platforms, and open()
          // avoids a nested event loop inside the worker-completion callback.
          auto *dialog=new QDialog(guard.data());
          dialog->setObjectName(QStringLiteral("eyeDcConsentDialog"));
          dialog->setWindowTitle(sparamview::ui_language::textFor(guard.data(),"Eye DC extrapolation"));
          dialog->setAttribute(Qt::WA_DeleteOnClose);
          dialog->setWindowModality(Qt::WindowModal);
          auto *outer=new QVBoxLayout(dialog);
          auto *layout=sparamview::geometry::scrollColumn(outer);
          auto *message=new QLabel(sparamview::ui_language::diagnosticText(outcome.diagnostic,sparamview::ui_language::current(guard.data())),dialog);
          message->setWordWrap(true);
          layout->addWidget(message);
          auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,dialog);
          sparamview::ui_language::localizeButtons(buttons,guard.data());
          buttons->button(QDialogButtonBox::Ok)->setText(sparamview::ui_language::textFor(guard.data(),"Continue"));
          buttons->button(QDialogButtonBox::Ok)->setAutoDefault(false);
          buttons->button(QDialogButtonBox::Cancel)->setDefault(true);
          outer->addWidget(buttons);
          QObject::connect(buttons,&QDialogButtonBox::accepted,dialog,&QDialog::accept);
          QObject::connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::reject);
          guard->eyeDcPrompt_=dialog;
          const bool autoPreview=outcome.eyeAutoPreview;
          QObject::connect(dialog,&QDialog::finished,guard.data(),
            [guard,selected,requestGeneration,contextGeneration,autoPreview,dialog](int answer) {
              if(!guard || guard->eyeDcPrompt_.data()!=dialog) return;
              guard->eyeDcPrompt_.clear();
              if(requestGeneration!=guard->requestGeneration_ ||
                 contextGeneration!=guard->context_.generation ||
                 selected!=guard->selectionIdentity()) return;
              if(answer==QDialog::Accepted) guard->launchEye(autoPreview,true);
              else guard->setStatus(si::channel::Status::Cancelled,QStringLiteral("DC extrapolation cancelled"));
            });
          sparamview::geometry::prepareDialog(*dialog,QSize(560,320));
          dialog->open();
          return;
        }
        guard->progress_->setValue((outcome.status == si::channel::Status::Valid ||
           outcome.status == si::channel::Status::Warning) ? 100 : 0);
        guard->setStatus(outcome.status, outcome.diagnostic);
        if (outcome.ild && (outcome.status == si::channel::Status::Valid ||
                            outcome.status == si::channel::Status::Warning))
          guard->showIld(outcome);
        if (outcome.icn && (outcome.status == si::channel::Status::Valid ||
                            outcome.status == si::channel::Status::Warning))
          guard->showIcn(outcome);
        if (outcome.eye && (outcome.status == si::channel::Status::Valid ||
                            outcome.status == si::channel::Status::Warning))
          guard->showEye(outcome);
      });
  } catch (const std::exception &e) {
    setStatus(si::channel::Status::Error, QString::fromUtf8(e.what()));
    return false;
  }
  clearIld();
  clearIcn();
  clearEye();
  cancel_->setEnabled(true);
  setStatus(si::channel::Status::NotEvaluated, QStringLiteral("Calculation running"));
  progressPoll_.start();
  return true;
}
void AnalysisWindow::cancelWork() {
  dismissEyeDcPrompt();
  if (scheduler_) scheduler_->cancel(feature_);
  cancel_->setEnabled(false);
  setStatus(si::channel::Status::Cancelled,
            QStringLiteral("Cancellation requested; pending work cannot publish results"));
}
void AnalysisWindow::clearIld() {
  ildResult_.reset();
  if(ildGraph_) static_cast<IldPlotWidget *>(ildGraph_)->setData({});
  if(csv_) csv_->setEnabled(false);
  if(png_) png_->setEnabled(false);
}
void AnalysisWindow::setIldSourceProvider(IldSourceProvider provider) {
  ildProvider_=std::move(provider);
  if(feature_ == Feature::Ild) {
    run_->setEnabled(bool(ildProvider_));
    if(autoAnalysis_) autoAnalysis_->setEnabled(bool(ildProvider_));
    run_->setToolTip(ildProvider_?QStringLiteral("Run verified ILD fit")
                :QStringLiteral("ILD source provider unavailable"));
  }
}
void AnalysisWindow::launchIld(bool automatic) {
  if(feature_ != Feature::Ild || !ildProvider_) return;
  const int idx=source_->currentIndex();
  if(idx<0 || idx>=context_.sources.size() ||
      victim_->currentIndex()<0 || (!automatic && fromGhz_->value()>=toGhz_->value())) {
    setStatus(si::channel::Status::InvalidSource,QStringLiteral("Choose confirmed source, channel and frequency range"));
    return;
  }
  const auto &source=context_.sources[idx];
  const int victimIndex=victim_->currentIndex();
  if(!source.mappingConfirmed || victimIndex>=source.channelIds.size()) {
    setStatus(si::channel::Status::InvalidSource,QStringLiteral("Missing confirmed physical channel identity"));
    return;
  }
  const auto input=ildProvider_(idx);
  if(!input || !input->cache || input->expectedSha != source.sha256.toStdString() ||
      input->revision != source.revision.toStdString()) {
    setStatus(si::channel::Status::InvalidSource,QStringLiteral("Source revision changed; refresh analysis context"));
    return;
  }
  const std::string victimId=source.channelIds[victimIndex].toStdString();
  const bool reverse=direction_->currentIndex()==1;
  si::channel::IldSettings cfg;
  cfg.startHz=spinSi(fromGhz_,1e9);
  cfg.stopHz=spinSi(toGhz_,1e9);
  cfg.model=static_cast<si::channel::IldFitModel>(fitModel_->currentIndex());
  // An unedited published result retains full precision beyond spinbox display.
  if(!automatic && ildResult_) {
    cfg.startHz=ildResult_->requestedStartHz;
    cfg.stopHz=ildResult_->requestedStopHz;
  }
  const bool accepted=startWork([input=*input,victimId,reverse,cfg,automatic]
     (const std::atomic_bool &cancel,std::atomic_int &progress) mutable ->WorkOutcome {
    if(cancel.load()) return {si::channel::Status::Cancelled,QStringLiteral("Cancelled")};
    progress.store(10);
    // Capture/re-hash on worker thread; never use live GUI objects.
    auto snapshot=si::channel::SourceSnapshot::capture(
      input.cache,input.mapping,input.revision,input.workspaceGeneration,
      input.mappingGeneration);
    if(cancel.load()) return {si::channel::Status::Cancelled,QStringLiteral("Cancelled")};
    if(snapshot.identity().sha256 != input.expectedSha)
      throw si::Error("Revision SHA mismatch");
    auto trace=si::channel::extract(snapshot,victimId,si::Metric::IL,reverse);
    if(cancel.load()) return {si::channel::Status::Cancelled,QStringLiteral("Cancelled")};
    progress.store(65);
    const auto &identity=snapshot.identity();
    double acPole=0;
    if(automatic) cfg=si::channel::automaticIldSettings(trace,&acPole);
    si::channel::Provenance provenance{identity.sha256,identity.revision,
      identity.mappingIdentity,"Generic ILD bandwidth-weighted least-squares","012_44-v2",
      resolvedIld(victimId,reverse,cfg,automatic),identity.workspaceGeneration,identity.mappingGeneration};
    auto output=si::channel::calculateIld(trace,cfg,provenance,&cancel);
    if(cancel.load()) return {si::channel::Status::Cancelled,QStringLiteral("Cancelled")};
    auto data=std::make_shared<si::channel::IldData>(std::move(*output.value));
    if(automatic) {
      data->analysisMode="AUTO";
      data->autoAcPoleHz=acPole;
      data->configurationReason=acPole>0?
        "DERIVED measured band; DEFAULT_ASSUMPTION root-linear fit above 10 times observed AC-like pole; excluded band not evaluated":
        "DERIVED measured band; DEFAULT_ASSUMPTION root-linear fit; no qualified observed AC pole";
    }
    progress.store(100);
    WorkOutcome outcome;
    outcome.status=output.status;
    outcome.diagnostic=QStringLiteral("Exploratory ILD; no IEEE/MIPI PASS or FAIL");
    outcome.ild=std::move(data);
    outcome.provenance=std::move(output.provenance);
    return outcome;
  },automatic);
  if(!accepted) return;
}
void AnalysisWindow::showIld(const WorkOutcome &outcome) {
  if(!outcome.ild) return;
  ildResult_=outcome.ild;
  if(ildResult_->analysisMode=="AUTO") {
    const QSignalBlocker from(fromGhz_),to(toGhz_),fit(fitModel_);
    seedSpin(fromGhz_,ildResult_->requestedStartHz,1e9);
    seedSpin(toGhz_,ildResult_->requestedStopHz,1e9);
    fitModel_->setCurrentIndex(int(si::channel::IldFitModel::RootLinear));
  }
  ildProvenance_=outcome.provenance;
  static_cast<IldPlotWidget *>(ildGraph_)->setData(ildResult_);
  csv_->setEnabled(true);
  png_->setEnabled(!ildPngJob_);
  setStatus(outcome.status,outcome.diagnostic);
  summaryStatus_=true;
  renderResultPresentation();
}
void AnalysisWindow::showExportError() {
  QMessageBox::warning(this, sparamview::ui_language::textFor(this,QStringLiteral("ERROR")),
      sparamview::ui_language::diagnosticText(exportError_,sparamview::ui_language::current(this)));
}
bool AnalysisWindow::safeExport(const QString &name) {
  exportError_.clear();
  try {
    si::requireSafeOutput(si::pathFromUtf8(name.toUtf8().toStdString()),
                          context_.protectedPaths);
    return true;
  } catch (const std::exception &e) {
    // A destination failure does not change the accepted analysis, summary,
    // disclaimer, plot, or language-refresh state.
    exportError_ = QString::fromUtf8(e.what());
    return false;
  }
}
void AnalysisWindow::exportIldCsv() {
  if(!ildResult_) return;
  const QString name=QFileDialog::getSaveFileName(this,sparamview::ui_language::textFor(this,QStringLiteral("Export ILD data")),
                          sparamview::preferences::saveSuggestion(QStringLiteral("ILD.csv")),QStringLiteral("CSV (*.csv)"));
  if(name.isEmpty()) return;
  if(saveIldCsv(name)) sparamview::preferences::rememberFile(name);
  else if(!exportError_.isEmpty()) showExportError();
}
bool AnalysisWindow::saveIldCsv(const QString &name) {
  exportError_.clear();
  if(!ildResult_ || name.isEmpty() ||
     (status_!=si::channel::Status::Valid && status_!=si::channel::Status::Warning)) return false;
  if (!safeExport(name)) return false;
  ProtectedSaveFile file(name, context_.protectedPaths);
  if(!file.open(QIODevice::WriteOnly|QIODevice::Text)) {
    exportError_=QStringLiteral("Cannot open CSV output: ")+file.errorString();return false;
  }
  QTextStream out(&file);
  const auto &d=*ildResult_;
  auto safe=[](const std::string &raw) {
    QString v=QString::fromStdString(raw);
    v.replace(QLatin1Char('\r'),QLatin1Char(' '));
    v.replace(QLatin1Char('\n'),QLatin1Char(' '));
    v.replace(QStringLiteral("\""),QStringLiteral("\"\""));
    const QString trimmed=v.trimmed();
    if(!trimmed.isEmpty() && QStringLiteral("=+-@").contains(trimmed.front()))v.prepend(QLatin1Char('\''));
    return QStringLiteral("\"")+v+QStringLiteral("\"");
  };
  out<<"# source_sha256,"<<safe(ildProvenance_.sourceSha256)<<"\n"
     <<"# revision,"<<safe(ildProvenance_.revision)<<"\n"
     <<"# mapping,"<<safe(ildProvenance_.mappingIdentity)<<"\n"
     <<"# settings_identity,"<<safe(ildProvenance_.settingsIdentity)<<"\n"
     <<"# parameter,"<<safe(d.parameter)<<"\n"
     <<"# algorithm,"<<safe(ildProvenance_.algorithm)<<"\n"
     <<"# algorithm_version,"<<safe(ildProvenance_.version)<<"\n"
     <<"# analysis_mode,"<<d.analysisMode.c_str()<<"\n"
     <<"# configuration_reason,"<<safe(d.configurationReason)<<"\n"
     <<"# auto_ac_pole_hz,"<<(d.autoAcPoleHz>0?QString::number(d.autoAcPoleHz,'g',17):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# fitting_model,"<<safe(d.modelName)<<"\n"
     <<"# frequency_normalization_hz,"<<QString::number(d.frequencyScaleHz,'g',17)<<"\n"
     <<"# fit_start_hz,"<<QString::number(d.rangeStartHz,'g',17)<<"\n"
     <<"# fit_stop_hz,"<<QString::number(d.rangeStopHz,'g',17)<<"\n"
     <<"# requested_start_hz,"<<QString::number(d.requestedStartHz,'g',17)<<"\n"
     <<"# requested_stop_hz,"<<QString::number(d.requestedStopHz,'g',17)<<"\n"
     <<"# fit_weighting,trapezoidal_bandwidth_cell\n"
     <<"# rms_definition,band_integral_piecewise_linear\n"
     <<"# rms_db,"<<QString::number(d.rmsDb,'g',17)<<"\n"
     <<"# peak_abs_db,"<<QString::number(d.peakAbsoluteDb,'g',17)<<"\n"
     <<"# peak_frequency_hz,"<<QString::number(d.peakFrequencyHz,'g',17)<<"\n";
  for(size_t i=0;i<d.coefficients.size();++i)
    out<<"# a"<<i<<","<<QString::number(d.coefficients[i],'g',17)<<"\n";
  out<<"Frequency_GHz,IL_dB,Fitted_IL_dB,ILD_dB\n";
  for(size_t i=0;i<d.frequencyHz.size();++i)
    out<<QString::number(d.frequencyHz[i]/1e9,'g',17)<<","
       <<QString::number(d.insertionLossDb[i],'g',17)<<","
       <<QString::number(d.fittedLossDb[i],'g',17)<<","
       <<QString::number(d.deviationDb[i],'g',17)<<"\n";
  out.flush();
  const bool okay = out.status()==QTextStream::Ok && file.commit();
  if(!okay) exportError_=QStringLiteral("ILD CSV write failed: ")+file.errorString();
  return okay;
}
void AnalysisWindow::exportIldPng() {
  if(!ildResult_ || !ildGraph_) return;
  const QString name=QFileDialog::getSaveFileName(this,sparamview::ui_language::textFor(this,QStringLiteral("Export ILD plot")),
                       sparamview::preferences::saveSuggestion(QStringLiteral("ILD.png")),QStringLiteral("PNG (*.png)"));
  if(name.isEmpty()) return;
  if(!startIldPngExport(name,[this,name](const ExportOutcome &outcome) {
    if(outcome.status==ExportStatus::Saved)sparamview::preferences::rememberFile(name);
    else if(outcome.status==ExportStatus::Failed && !closing_)showExportError();
  }) && !exportError_.isEmpty())showExportError();
}

// Capture the current zoom and provenance together. Only the GUI touches the
// widget. The worker owns the image and performs all destination I/O.
bool AnalysisWindow::startIldPngExport(const QString &name,ExportCompletion completion,ExportStageProbe probe) {
  exportError_.clear();
  using S=si::channel::Status;
  if(!ildResult_ || !ildGraph_ || name.isEmpty() || !scheduler_ || !completion ||
     closing_ || ildPngJob_ || (status_!=S::Valid && status_!=S::Warning))return false;
  if(scheduler_->exportRunning() || scheduler_->exportSuspended()) {
    exportError_=QStringLiteral("Workspace operation in progress. Retry after it finishes.");
    return false;
  }
  QElapsedTimer capture;
  capture.start();
  auto image=channelPng(*static_cast<IldPlotWidget *>(ildGraph_),Feature::Ild);
  if(image.isNull()) {
    exportError_=QStringLiteral("ILD PNG capture failed");
    return false;
  }
  image.setText(QStringLiteral("AnalysisMode"),QString::fromStdString(ildResult_->analysisMode));
  image.setText(QStringLiteral("ConfigurationReason"),QString::fromStdString(ildResult_->configurationReason));
  image.setText(QStringLiteral("FitStartHz"),QString::number(ildResult_->rangeStartHz,'g',17));
  image.setText(QStringLiteral("FitStopHz"),QString::number(ildResult_->rangeStopHz,'g',17));
  image.setText(QStringLiteral("SourceSHA256"),QString::fromStdString(ildProvenance_.sourceSha256));
  const auto captureNs=capture.nsecsElapsed();
  try {
    ildPngJob_=scheduler_->submitExport(this,
      [image=std::move(image),name,paths=context_.protectedPaths,captureNs,
       probe=std::move(probe)](ExportJob &job)->ExportOutcome {
        QElapsedTimer stage;
        stage.start();
        si::requireSafeOutput(si::pathFromUtf8(name.toUtf8().toStdString()),paths);
        if(job.cancelled())return {ExportStatus::Cancelled,{}};
        ProtectedSaveFile file(name,paths);
        if(!file.open(QIODevice::WriteOnly))
          return {ExportStatus::Failed,QStringLiteral("ILD PNG open failed: ")+file.errorString()};
        const auto openNs=stage.nsecsElapsed();
        stage.restart();
        if(!image.save(&file,"PNG"))
          return {ExportStatus::Failed,QStringLiteral("ILD PNG write failed: ")+file.errorString()};
        const auto encodeNs=stage.nsecsElapsed();
        if(probe)probe(ExportStage::BeforeCommit);
        if(!job.beginCommit())return {ExportStatus::Cancelled,{}};
        stage.restart();
        if(!file.commit())return {ExportStatus::Failed,QStringLiteral("ILD PNG commit failed: ")+file.errorString()};
        if(probe)std::cerr<<"033_11_ILD capture_ms="<<double(captureNs)/1e6
          <<" check_open_ms="<<double(openNs)/1e6<<" encode_write_ms="<<double(encodeNs)/1e6
          <<" commit_ms="<<double(stage.nsecsElapsed())/1e6<<std::endl;
        return {ExportStatus::Saved,{}};
      },[this,completion=std::move(completion)](const ExportOutcome &outcome) {
        ildPngJob_.reset();
        exportError_=outcome.error;
        png_->setEnabled(!closing_ && ildResult_ && (status_==S::Valid || status_==S::Warning));
        completion(outcome);
      });
  } catch(const std::exception &e) {
    exportError_=QString::fromUtf8(e.what());
    return false;
  }
  if(!ildPngJob_)return false;
  png_->setEnabled(false);
  return true;
}

void AnalysisWindow::populateIcnAggressors() {
  if(!icnAggressors_) return;
  QSignalBlocker blocked(icnAggressors_);
  icnAggressors_->clear();
  const int idx=source_->currentIndex();
  if(idx<0 || idx>=context_.sources.size()) return;
  const auto &src=context_.sources[idx];
  const int victimIndex=victim_->currentIndex();
  if(victimIndex<0 || victimIndex>=src.channelIds.size()) return;
  for(int k=0;k<src.channelIds.size();++k) {
    if(k==victimIndex) continue;
    for(int end=0;end<2;++end) {
      auto *item=new QListWidgetItem(
        (end==0?QStringLiteral("NEXT — "):QStringLiteral("FEXT — "))+src.channels[k],
        icnAggressors_);
      item->setFlags(item->flags()|Qt::ItemIsUserCheckable);
      item->setCheckState(Qt::Unchecked);
      item->setData(Qt::UserRole,k);
      item->setData(Qt::UserRole+1,end);
    }
  }
}
void AnalysisWindow::setIcnSourceProvider(IcnSourceProvider provider) {
  icnProvider_=std::move(provider);
  if(feature_==Feature::Icn) {
    run_->setEnabled(bool(icnProvider_));
    if(autoAnalysis_) autoAnalysis_->setEnabled(bool(icnProvider_));
    run_->setToolTip(icnProvider_?QStringLiteral("Run generic band-limited NRZ ICN")
      :QStringLiteral("ICN source provider unavailable"));
  }
}
void AnalysisWindow::clearIcn() {
  icnResult_.reset();
  if(icnGraph_) static_cast<IcnPlotWidget *>(icnGraph_)->setData({});
  if(icnContributions_) renderIcnContributions();
  if(feature_==Feature::Icn) {
    csv_->setEnabled(false);
    png_->setEnabled(false);
  }
}
// Collect explicit manual paths or snapshot the candidates for automatic selection.
// Keep source identity, direction and user RSS consent immutable in the worker.
// Automatic selection never skips incompatible data silently or truncates paths.
void AnalysisWindow::launchIcn(bool automatic) {
  // Resolve the victim against the current confirmed mapping before scheduling.
  // Manual selections must identify distinct paths with an explicit RSS choice
  // when several paths contribute.
  if(feature_!=Feature::Icn || !icnProvider_) return;
  const int idx=source_->currentIndex();
  if(idx<0 || idx>=context_.sources.size() || victim_->currentIndex()<0 ||
     (!automatic && fromGhz_->value()>=toGhz_->value())) {
    setStatus(si::channel::Status::InvalidSource,
              QStringLiteral("Select confirmed source and frequency band"));
    return;
  }
  const auto &source=context_.sources[idx];
  const int victimIndex=victim_->currentIndex();
  if(!source.mappingConfirmed || victimIndex>=source.channelIds.size()) {
    setStatus(si::channel::Status::InvalidSource,
              QStringLiteral("Missing confirmed physical victim identity"));
    return;
  }
  std::vector<std::pair<std::string,si::channel::IcnEnd>> chosen;
  for(int k=0;!automatic && k<icnAggressors_->count();++k) {
    auto *item=icnAggressors_->item(k);
    if(item->checkState()!=Qt::Checked) continue;
    const int index=item->data(Qt::UserRole).toInt();
    const int end=item->data(Qt::UserRole+1).toInt();
    if(index<0 || index>=source.channelIds.size() || index==victimIndex ||
       (end!=0 && end!=1)) {
      setStatus(si::channel::Status::InvalidSource,QStringLiteral("Invalid aggressor mapping"));
      return;
    }
    chosen.emplace_back(source.channelIds[index].toStdString(),
        end==0?si::channel::IcnEnd::Next:si::channel::IcnEnd::Fext);
  }
  if(!automatic && (chosen.empty() || chosen.size()>32)) {
    setStatus(si::channel::Status::NotEvaluated,
              QStringLiteral("Select 1–32 NEXT/FEXT aggressor paths"));
    return;
  }
  if(!automatic && chosen.size()>1 && !icnIndependent_->isChecked()) {
    setStatus(si::channel::Status::NotEvaluated,
      QStringLiteral("Multiple paths require the independent-path RSS model. Enable the model or select one path."));
    return;
  }
  const auto input=icnProvider_(idx);
  if(!input || !input->cache ||
     input->revision!=source.revision.toStdString() ||
     input->expectedSha!=source.sha256.toStdString()) {
    setStatus(si::channel::Status::InvalidSource,
              QStringLiteral("Source revision changed; refresh analysis"));
    return;
  }
  const std::string victimId=source.channelIds[victimIndex].toStdString();
  const bool reverse=direction_->currentIndex()==1;
  si::channel::IcnSettings settings;
  settings.startHz=spinSi(fromGhz_,1e9);
  settings.stopHz=spinSi(toGhz_,1e9);
  settings.symbolRateHz=spinSi(icnBaud_,1e9);
  settings.txPeakToPeakV=spinSi(icnVpp_,1e-3);
  settings.riseTimeSeconds=spinSi(icnRise_,1e-12);
  settings.rxBandwidthHz=spinSi(icnRx_,1e9);
  if(!automatic && icnResult_) settings=icnResult_->settings;
  std::vector<std::string> candidateIds;
  if(automatic) for(const auto &id:source.channelIds) candidateIds.push_back(id.toStdString());
  const bool rssAssumed=icnIndependent_->isChecked();
  startWork([input=*input,victimId,reverse,chosen,settings,automatic,candidateIds,rssAssumed]
      (const std::atomic_bool &cancel,std::atomic_int &progress) mutable ->WorkOutcome {
    if(cancel.load()) throw si::Cancelled();
    progress.store(10);
    auto snap=si::channel::SourceSnapshot::capture(
      input.cache,input.mapping,input.revision,
      input.workspaceGeneration,input.mappingGeneration);
    // Recheck source identity in the worker. Auto mode derives its paths here,
    // so enforce the path limit and independence assumption again after selection.
    if(snap.identity().sha256!=input.expectedSha)
      throw si::Error("ICN source SHA mismatch");
    const auto &victim=snap.channel(victimId);
    if(automatic) {
      for(const auto &id:candidateIds) {
        if(cancel.load()) throw si::Cancelled();
        const auto &a=snap.channel(id);
        if(a.id==victim.id || a.group!=victim.group ||
           a.differential()!=victim.differential()) continue;
        chosen.emplace_back(a.id,si::channel::IcnEnd::Next);
        chosen.emplace_back(a.id,si::channel::IcnEnd::Fext);
      }
      if(chosen.empty() || chosen.size()>32)
        throw si::Error("Auto ICN needs 1..32 compatible paths; use Manual to select a subset");
      if(chosen.size()>1 && !rssAssumed)
        throw si::Error("Auto ICN multiple paths require explicitly enabled independent-path RSS");
    }
    std::vector<si::channel::IcnAggressorInput> paths;
    paths.reserve(chosen.size());
    for(size_t i=0;i<chosen.size();++i) {
      if(cancel.load()) throw si::Cancelled();
      const auto &a=snap.channel(chosen[i].first);
      if(a.id==victim.id || a.group!=victim.group ||
         a.differential()!=victim.differential())
        throw si::Error("ICN aggressor must be a different, compatible channel in the victim group");
      const auto metric=chosen[i].second==si::channel::IcnEnd::Next ?
                         si::Metric::NEXT:si::Metric::FEXT;
      auto trace=si::channel::extract(snap,victimId,metric,reverse,
                 std::string_view(chosen[i].first));
      paths.push_back({chosen[i].first,chosen[i].second,std::move(trace)});
      progress.store(15+int(50*(i+1)/chosen.size()));
    }
    if(automatic) settings=si::channel::automaticIcnSettings(paths.front().transfer);
    const auto &identity=snap.identity();
    si::channel::Provenance provenance{identity.sha256,identity.revision,
      identity.mappingIdentity,"Generic uncorrelated NRZ ICN","012_45-v2",
      resolvedIcn(victimId,reverse,settings,chosen,rssAssumed,automatic),identity.workspaceGeneration,identity.mappingGeneration};
    auto result=si::channel::calculateIcn(paths,settings,provenance,&cancel);
    result.value->victimId=victimId;
    result.value->direction=reverse?"reverse":"forward";
    if(automatic) {
      result.value->analysisMode="AUTO";
      result.value->configurationReason="DERIVED measured band and compatible mapped paths; DEFAULT_ASSUMPTION 400 mVpp NRZ, rate min(4.5 GBd, cap/1.5), 30 ps Gaussian edge, RX bandwidth equals cap, independent RSS";
    }
    if(cancel.load()) throw si::Cancelled();
    progress.store(100);
    WorkOutcome outcome;
    outcome.status=result.status;
    outcome.diagnostic=QStringLiteral("Generic NRZ band-limited ICN; assumed independent paths, not IEEE/SNIA compliance");
    outcome.icn=std::make_shared<si::channel::IcnData>(std::move(*result.value));
    outcome.provenance=std::move(result.provenance);
    return outcome;
  },automatic);
}
void AnalysisWindow::showIcn(const WorkOutcome &outcome) {
  if(!outcome.icn || !icnGraph_) return;
  icnResult_=outcome.icn;
  if(icnResult_->analysisMode=="AUTO") {
    const auto &s=icnResult_->settings;
    const QSignalBlocker from(fromGhz_),to(toGhz_),baud(icnBaud_),vpp(icnVpp_),
      rise(icnRise_),rx(icnRx_),paths(icnAggressors_);
    seedSpin(fromGhz_,s.startHz,1e9);
    seedSpin(toGhz_,s.stopHz,1e9);
    seedSpin(icnBaud_,s.symbolRateHz,1e9);
    seedSpin(icnVpp_,s.txPeakToPeakV,1e-3);
    seedSpin(icnRise_,s.riseTimeSeconds,1e-12);
    seedSpin(icnRx_,s.rxBandwidthHz,1e9);
    const auto &ids=context_.sources[source_->currentIndex()].channelIds;
    for(int k=0;k<icnAggressors_->count();++k) {
      auto *item=icnAggressors_->item(k);
      const int i=item->data(Qt::UserRole).toInt();
      const auto end=item->data(Qt::UserRole+1).toInt()==0?
        si::channel::IcnEnd::Next:si::channel::IcnEnd::Fext;
      const bool used=i>=0 && i<ids.size() &&
        std::any_of(icnResult_->aggressors.begin(),icnResult_->aggressors.end(),
          [&](const auto &a){return a.id==ids[i].toStdString() && a.end==end;});
      item->setCheckState(used?Qt::Checked:Qt::Unchecked);
    }
  }
  icnProvenance_=outcome.provenance;
  static_cast<IcnPlotWidget *>(icnGraph_)->setData(icnResult_);
  csv_->setEnabled(true);
  png_->setEnabled(true);
  setStatus(outcome.status,outcome.diagnostic);
  summaryStatus_=true;
  renderResultPresentation();
}
void AnalysisWindow::renderIcnContributions() {
  if(!icnContributions_)return;
  if(!icnResult_) {icnContributions_->setText(sparamview::ui_language::textFor(this,"No current ICN result."));return;}
  const auto &d=*icnResult_;
  QStringList contributions;
  for(size_t i=0;i<d.aggressors.size();++i) {
    const auto &a=d.aggressors[i];
    contributions<<sparamview::ui_language::textFor(this,QStringLiteral("Path %1 %2 %3: %4 mV RMS (%5% power)"))
      .arg(qulonglong(i)).arg(a.end==si::channel::IcnEnd::Next?
          QStringLiteral("NEXT"):QStringLiteral("FEXT"))
      .arg(QString::fromStdString(a.id)).arg(a.rmsV*1000,0,'g',6)
      .arg(a.powerPercent,0,'g',5);
  }
  if(icnContributions_) {
    const auto worst=std::max_element(d.aggressors.begin(),d.aggressors.end(),
      [](const auto &a,const auto &b){return a.powerPercent<b.powerPercent;});
    QString summary;
    if(worst!=d.aggressors.end() && d.totalRmsV>0)
      summary=sparamview::ui_language::textFor(this,QStringLiteral("Largest contribution: %1 %2 (%3% of noise power).\n"))
        .arg(worst->end==si::channel::IcnEnd::Next?QStringLiteral("NEXT"):QStringLiteral("FEXT"))
        .arg(QString::fromStdString(worst->id)).arg(worst->powerPercent,0,'g',5);
    icnContributions_->setText(summary+contributions.join(QStringLiteral(" | ")));
  }
}
void AnalysisWindow::exportIcnCsv() {
  if(!icnResult_) return;
  const QString name=QFileDialog::getSaveFileName(this,
    sparamview::ui_language::textFor(this,QStringLiteral("Export ICN numerical data")),sparamview::preferences::saveSuggestion(QStringLiteral("ICN.csv")),
    QStringLiteral("CSV (*.csv)"));
  if(name.isEmpty()) return;
  if(saveIcnCsv(name)) sparamview::preferences::rememberFile(name);
  else if(!exportError_.isEmpty()) showExportError();
}
bool AnalysisWindow::saveIcnCsv(const QString &name) {
  exportError_.clear();
  if(!icnResult_ || name.isEmpty() ||
     (status_!=si::channel::Status::Valid &&
      status_!=si::channel::Status::Warning)) return false;
  if (!safeExport(name)) return false;
  ProtectedSaveFile file(name, context_.protectedPaths);
  if(!file.open(QIODevice::WriteOnly|QIODevice::Text)) {
    exportError_=QStringLiteral("Cannot open ICN CSV: ")+file.errorString();
    return false;
  }
  QTextStream out(&file);
  const auto &d=*icnResult_;
  auto safe=[](const std::string &raw) {
    QString v=QString::fromStdString(raw);
    v.replace(QLatin1Char('\r'),QLatin1Char(' '));
    v.replace(QLatin1Char('\n'),QLatin1Char(' '));
    v.replace(QStringLiteral("\""),QStringLiteral("\"\""));
    const QString trimmed=v.trimmed();
    if(!trimmed.isEmpty() && QStringLiteral("=+-@").contains(trimmed.front()))
      v.prepend(QLatin1Char('\''));
    return QStringLiteral("\"")+v+QStringLiteral("\"");
  };
  const auto n=[](double v){return QString::number(v,'g',17);};
  out<<"# source_sha256,"<<safe(icnProvenance_.sourceSha256)<<"\n"
     <<"# revision,"<<safe(icnProvenance_.revision)<<"\n"
     <<"# mapping,"<<safe(icnProvenance_.mappingIdentity)<<"\n"
     <<"# settings_identity,"<<safe(icnProvenance_.settingsIdentity)<<"\n"
     <<"# algorithm,"<<safe(icnProvenance_.algorithm)<<"\n"
     <<"# version,"<<safe(icnProvenance_.version)<<"\n"
     <<"# model,"<<safe(d.model)<<"\n"
     <<"# victim_id,"<<safe(d.victimId)<<"\n"
     <<"# direction,"<<safe(d.direction)<<"\n"
     <<"# analysis_mode,"<<d.analysisMode.c_str()<<"\n"
     <<"# configuration_reason,"<<safe(d.configurationReason)<<"\n"
     <<"# correlation_assumption,independent_path_rss\n"
     <<"# requested_start_hz,"<<n(d.settings.startHz)<<"\n"
     <<"# requested_stop_hz,"<<n(d.settings.stopHz)<<"\n"
     <<"# symbol_rate_baud,"<<n(d.settings.symbolRateHz)<<"\n"
     <<"# tx_peak_to_peak_v,"<<n(d.settings.txPeakToPeakV)<<"\n"
     <<"# rise_time_10_90_s,"<<n(d.settings.riseTimeSeconds)<<"\n"
     <<"# rx_bandwidth_hz,"<<n(d.settings.rxBandwidthHz)<<"\n"
     <<"# workspace_generation,"<<qulonglong(icnProvenance_.workspaceGeneration)<<"\n"
     <<"# mapping_generation,"<<qulonglong(icnProvenance_.mappingGeneration)<<"\n"
     <<"# band_limited,"<<(d.bandLimited?"true":"false")<<"\n"
     <<"# actual_start_hz,"<<n(d.actualStartHz)<<"\n"
     <<"# actual_stop_hz,"<<n(d.actualStopHz)<<"\n"
     <<"# next_rms_mV,"<<n(d.nextRmsV*1000)<<"\n"
     <<"# fext_rms_mV,"<<n(d.fextRmsV*1000)<<"\n"
     <<"# total_rms_mV,"<<n(d.totalRmsV*1000)<<"\n";
  for(size_t k=0;k<d.aggressors.size();++k) {
    const auto &a=d.aggressors[k];
    out<<"# path_"<<k<<"_id,"<<safe(a.id)<<"\n"
       <<"# path_"<<k<<"_type,"<<(a.end==si::channel::IcnEnd::Next?"NEXT":"FEXT")<<"\n"
       <<"# path_"<<k<<"_parameter,"<<safe(a.parameter)<<"\n"
       <<"# path_"<<k<<"_rms_mV,"<<n(a.rmsV*1000)<<"\n"
       <<"# path_"<<k<<"_power_percent,"<<n(a.powerPercent)<<"\n";
  }
  out<<"Frequency_GHz,NEXT_Power_dB,FEXT_Power_dB,"
        "NEXT_PSD_V2_per_Hz,FEXT_PSD_V2_per_Hz,"
        "NEXT_Cumulative_RMS_mV,FEXT_Cumulative_RMS_mV,Total_Cumulative_RMS_mV";
  for(size_t k=0;k<d.aggressors.size();++k)
    out<<",Path"<<k<<"_PSD_V2_per_Hz,Path"<<k<<"_Cumulative_RMS_mV";
  out<<"\n";
  for(size_t i=0;i<d.frequencyHz.size();++i) {
    out<<n(d.frequencyHz[i]/1e9)<<","<<n(d.nextPowerDb[i])<<","
       <<n(d.fextPowerDb[i])<<","<<n(d.nextDensityV2Hz[i])<<","
       <<n(d.fextDensityV2Hz[i])<<","<<n(d.nextCumulativeRmsV[i]*1000)
       <<","<<n(d.fextCumulativeRmsV[i]*1000)<<","
       <<n(d.totalCumulativeRmsV[i]*1000);
    for(const auto &a:d.aggressors)
      out<<","<<n(a.spectralDensityV2Hz[i])<<","<<n(a.cumulativeRmsV[i]*1000);
    out<<"\n";
  }
  out.flush();
  const bool okay=out.status()==QTextStream::Ok && file.commit();
  if(!okay) exportError_=QStringLiteral("ICN CSV write failed: ")+file.errorString();
  return okay;
}
void AnalysisWindow::exportIcnPng() {
  if(!icnResult_) return;
  const QString name=QFileDialog::getSaveFileName(this,
    sparamview::ui_language::textFor(this,QStringLiteral("Export ICN plot")),sparamview::preferences::saveSuggestion(QStringLiteral("ICN.png")),
    QStringLiteral("PNG (*.png)"));
  if(name.isEmpty()) return;
  if(saveIcnPng(name)) sparamview::preferences::rememberFile(name);
  else if(!exportError_.isEmpty()) showExportError();
}
bool AnalysisWindow::saveIcnPng(const QString &name) {
  exportError_.clear();
  if(!icnResult_ || !icnGraph_ || name.isEmpty() ||
     (status_!=si::channel::Status::Valid &&
      status_!=si::channel::Status::Warning)) return false;
  if (!safeExport(name)) return false;
  ProtectedSaveFile file(name, context_.protectedPaths);
  auto image=channelPng(*static_cast<IcnPlotWidget *>(icnGraph_),Feature::Icn);
  if(image.isNull()) {
    exportError_=QStringLiteral("ICN PNG capture failed");
    return false;
  }
  image.setText(QStringLiteral("AnalysisMode"),QString::fromStdString(icnResult_->analysisMode));
  image.setText(QStringLiteral("ConfigurationReason"),QString::fromStdString(icnResult_->configurationReason));
  image.setText(QStringLiteral("SymbolRateBaud"),QString::number(icnResult_->settings.symbolRateHz,'g',17));
  image.setText(QStringLiteral("TxVpp"),QString::number(icnResult_->settings.txPeakToPeakV,'g',17));
  image.setText(QStringLiteral("SourceSHA256"),QString::fromStdString(icnProvenance_.sourceSha256));
  const bool okay=file.open(QIODevice::WriteOnly) &&
                   image.save(&file,"PNG") && file.commit();
  if(!okay) exportError_=QStringLiteral("ICN PNG write failed: ")+file.errorString();
  return okay;
}

void AnalysisWindow::setEyeSourceProvider(EyeSourceProvider provider) {
  eyeProvider_=std::move(provider);
  if(feature_==Feature::Eye) {
    run_->setEnabled(bool(eyeProvider_));
    if(eyePreview_) eyePreview_->setEnabled(bool(eyeProvider_));
    run_->setToolTip(eyeProvider_?QStringLiteral(
      "Run phase-preserving simulated NRZ Eye with explicit electrical conditions")
      :QStringLiteral("Verified Eye source provider unavailable"));
  }
}
void AnalysisWindow::clearEye() {
  eyeResult_.reset();
  eyeSourceFilename_.clear();
  if(eyeGraph_) static_cast<EyePlotPanel *>(eyeGraph_)->setData({},0);
  if(eyeMetrics_) renderEyeMetrics();
  if(feature_==Feature::Eye && csv_ && png_) {
    csv_->setEnabled(false); png_->setEnabled(false);
  }
}
// Validate explicit or auto-seeded manual electrical conditions on the GUI thread.
bool AnalysisWindow::readManualEyeSettings(si::channel::EyeSettings &settings) {
  using namespace si::channel;
  if(eyeMode_->currentIndex()==0 || eyeBitRate_->value()<=0 ||
     eyeReference_->value()<=0 || toGhz_->value()<=0) {
    setStatus(Status::NotEvaluated,QStringLiteral(
      "Explicit signal mode, bit rate, reference frequency and analysis cap required"));
    return false;
  }
  settings=EyeSettings{};
  settings.mode=static_cast<EyeMode>(eyeMode_->currentIndex());
  settings.pattern=static_cast<EyePattern>(eyePattern_->currentData().toInt());
  settings.bitRateHz=spinSi(eyeBitRate_,1e9);
  settings.referenceFrequencyHz=spinSi(eyeReference_,1e9);
  settings.analysisStopHz=spinSi(toGhz_,1e9);
  settings.fftLength=size_t(eyeFft_->currentText().toULongLong());
  settings.samplesPerUI=size_t(eyeSamples_->currentText().toULongLong());
  if(settings.pattern==EyePattern::CustomBits) {
    const QByteArray bits=eyeBits_->text().trimmed().toLatin1();
    settings.customBits.reserve(size_t(bits.size()));
    for(const char ch:bits) {
      if(ch!='0' && ch!='1') {
        setStatus(Status::NotEvaluated,QStringLiteral("Custom pattern must contain only 0 and 1"));
        return false;
      }
      settings.customBits.push_back(uint8_t(ch-'0'));
    }
  }
  std::array<double,7> electrical{};
  for(size_t i=0;i<electrical.size();++i) {
    const QString raw=eyeElectrical_[i]->text().trimmed();
    if(raw.isEmpty()) {
      setStatus(Status::NotEvaluated,QStringLiteral(
        "All TX/RX incident voltages, source/termination and RX range are required"));
      return false;
    }
    bool ok=false;
    electrical[i]=raw.toDouble(&ok);
    if(!ok || !std::isfinite(electrical[i])) {
      setStatus(Status::Error,QStringLiteral("Invalid finite TX/RX electrical input"));
      return false;
    }
  }
  settings.electrical={electrical[0]*1e-3,electrical[1]*1e-3,
    electrical[2],electrical[3],electrical[4]*1e-3,
    electrical[5]*1e-3,electrical[6]*1e-3};
  return true;
}

void AnalysisWindow::launchEye(bool autoPreview, bool acceptLimitedDc) {
  using namespace si::channel;
  if(feature_!=Feature::Eye || !eyeProvider_ || eyeDcPrompt_)return;
  const auto previous=eyeResult_;
  clearEye();
  const int idx=source_->currentIndex(), selected=victim_->currentIndex();
  if(idx<0 || idx>=context_.sources.size() || selected<0) {
    setStatus(Status::InvalidSource,QStringLiteral("Select a verified Touchstone revision and channel"));
    return;
  }
  const auto &source=context_.sources[idx];
  if(!source.mappingConfirmed || selected>=source.channelIds.size()) {
    setStatus(Status::InvalidSource,QStringLiteral("Confirmed physical port mapping required"));
    return;
  }
  const auto input=eyeProvider_(idx);
  if(!input || !input->cache || input->expectedSha!=source.sha256.toStdString() ||
     input->revision!=source.revision.toStdString()) {
    setStatus(Status::InvalidSource,QStringLiteral("Source SHA/revision changed; refresh analysis"));
    return;
  }
  // Preview deliberately bypasses only the manual input form, never source
  // validation or the shared numerical engine's DC/impedance/band checks.
  EyeSettings settings;
  if(!autoPreview) {
    if(previous) settings=previous->settings;
    else if(!readManualEyeSettings(settings)) return;
  }
  settings.acceptLimitedDc=acceptLimitedDc;
  const QString sourceFile=QFileInfo(QString::fromUtf8(input->cache->meta().source.c_str())).fileName();
  const std::string victimId=source.channelIds[selected].toStdString();
  const bool reverse=direction_->currentIndex()==1;
  startWork([input=*input,victimId,reverse,settings,sourceFile,autoPreview]
       (const std::atomic_bool &cancel,std::atomic_int &progress) mutable ->WorkOutcome {
    if(cancel.load()) throw si::Cancelled();
    progress.store(5);
    // Revalidate the immutable source in the worker; user selections may have
    // changed since the job was queued. The scheduler also checks generation.
    auto snapshot=SourceSnapshot::capture(input.cache,input.mapping,
        input.revision,input.workspaceGeneration,input.mappingGeneration);
    if(snapshot.identity().sha256!=input.expectedSha)
      throw si::Error("Eye source SHA changed since selection");
    const bool differential=snapshot.channel(victimId).differential();
    if(!autoPreview && differential != (settings.mode==EyeMode::Differential))
      throw si::Error("Eye single-ended/differential mode disagrees with mapped channel");
    if(cancel.load()) throw si::Cancelled();
    progress.store(35);
    const auto trace=extract(snapshot,victimId,si::Metric::IL,reverse);
    const auto dc=inspectEyeDc(trace);
    if(dc.requiresConfirmation && !settings.acceptLimitedDc) {
      WorkOutcome pending;
      pending.status=Status::NotEvaluated;
      pending.eyeDcConfirmation=true; pending.eyeAutoPreview=autoPreview;
      pending.diagnostic=QStringLiteral("Effective start %1 Hz: DC extrapolation above 10 kHz is limited. Continue with simulated Eye?")
        .arg(dc.effectiveStartHz,0,'g',12);
      return pending;
    }
    if(autoPreview) {
      // Preserve explicit consent when replacing the preview defaults.
      const bool acknowledged=settings.acceptLimitedDc;
      settings=automaticEyeSettings(trace,differential);
      settings.acceptLimitedDc=acknowledged;
    }
    if(cancel.load()) throw si::Cancelled();
    progress.store(60);
    // Retain the actual source identity and the explicit preview/manual input mode.
    const auto &id=snapshot.identity();
    // Core assigns the canonical Eye algorithm name and version.
    Provenance provenance{id.sha256,id.revision,id.mappingIdentity,{},{},
      resolvedEye(victimId,reverse,settings,autoPreview),id.workspaceGeneration,id.mappingGeneration};
    auto result=calculateEye(trace,settings,provenance,&cancel);
    if(cancel.load()) throw si::Cancelled();
    WorkOutcome outcome;
    outcome.status=result.status;
    QStringList diagnostics;
    for(const auto &d:result.diagnostics)
      diagnostics<<QString::fromStdString(d.code);
    outcome.diagnostic=QStringLiteral(
      "Simulated only — Not measured, no BER or PHY compliance; ")+
      (autoPreview?QStringLiteral("AUTO PREVIEW: assumed 400 mVpp, matched reference Z, PRBS7; "):QString())+
      diagnostics.join(QStringLiteral(", "));
    if(result.usable()) {
      result.value->victimId=victimId;
      outcome.eye=std::make_shared<EyeData>(std::move(*result.value));
    }
    outcome.eyeSourceFilename=sourceFile;
    outcome.provenance=std::move(result.provenance);
    progress.store(100);
    return outcome;
  });
}
void AnalysisWindow::showEye(const WorkOutcome &outcome) {
  if(!outcome.eye || !eyeGraph_)return;
  eyeResult_=outcome.eye;
  eyeSourceFilename_=outcome.eyeSourceFilename;
  if(eyeResult_->provenance.settingsIdentity.ends_with("|AUTO_PREVIEW_ASSUMED_MATCHED_400mVpp")) {
    const auto &s=eyeResult_->settings;
    const QSignalBlocker mode(eyeMode_),rate(eyeBitRate_),ref(eyeReference_),
      cap(toGhz_),pattern(eyePattern_),fft(eyeFft_),samples(eyeSamples_),bits(eyeBits_);
    eyeMode_->setCurrentIndex(int(s.mode));
    seedSpin(eyeBitRate_,s.bitRateHz,1e9);
    seedSpin(eyeReference_,s.referenceFrequencyHz,1e9);
    seedSpin(toGhz_,s.analysisStopHz,1e9);
    eyePattern_->setCurrentIndex(eyePattern_->findData(int(s.pattern)));
    eyeFft_->setCurrentText(QString::number(qulonglong(s.fftLength)));
    eyeSamples_->setCurrentText(QString::number(qulonglong(s.samplesPerUI)));
    eyeBits_->clear();
    eyeBits_->setEnabled(false);
    const auto &e=s.electrical;
    const std::array<double,7> v={e.txLowV*1000,e.txHighV*1000,
      e.txSourceOhm,e.rxTerminationOhm,e.rxThresholdV*1000,
      e.rxInputMinimumV*1000,e.rxInputMaximumV*1000};
    for(size_t i=0;i<v.size();++i) {
      const QSignalBlocker field(eyeElectrical_[i]);
      eyeElectrical_[i]->setText(QString::number(v[i],'g',17));
    }
  }
  auto *plot=static_cast<EyePlotPanel *>(eyeGraph_);
  plot->setData(eyeResult_,eyeResult_->settings.electrical.rxThresholdV);
  plot->setView(eyeView_->currentIndex());
  renderEyeMetrics();
  setStatus(outcome.status,outcome.diagnostic);
  refreshEyeExportControls();
}
void AnalysisWindow::renderEyeMetrics() {
  if(!eyeMetrics_)return;
  if(!eyeResult_) {eyeMetrics_->setText(sparamview::ui_language::textFor(this,"Simulated Channel Eye — Not Measured / Not PHY Compliance"));return;}
  const auto &d=*eyeResult_;
  const bool preview=d.provenance.settingsIdentity.ends_with("|AUTO_PREVIEW_ASSUMED_MATCHED_400mVpp");
  const QString assumption=preview?sparamview::ui_language::textFor(this,QStringLiteral("AUTO PREVIEW — assumed TX ±200 mV, matched Zref %1 / %2 ohm, threshold 0 mV, RX ±1000 mV, PRBS7. Not actual PHY settings.\n"))
    .arg(d.settings.electrical.txSourceOhm).arg(d.settings.electrical.rxTerminationOhm):sparamview::ui_language::textFor(this,QStringLiteral("MANUAL SETTINGS\n"));
  const QString dcText=sparamview::ui_language::textFor(this,QStringLiteral("DC: %1 | Original %2 Hz | Effective %3 Hz | First positive %4 Hz | %5\n%6\n"))
    .arg(sparamview::ui_language::textFor(this,QString::fromStdString(d.dc.status)))
    .arg(d.dc.originalStartHz,0,'g',12).arg(d.dc.effectiveStartHz,0,'g',12)
    .arg(d.dc.firstPositiveHz,0,'g',12)
    .arg(d.dc.limited?sparamview::ui_language::textFor(this,QStringLiteral("LIMITED")):sparamview::ui_language::textFor(this,QStringLiteral("LOCAL CHECKS PASSED")))
    .arg(sparamview::ui_language::textFor(this,QString::fromStdString(d.dc.method)));
  const QString acText=d.dc.acModel?sparamview::ui_language::textFor(this,QStringLiteral(
    "AC-like pole %1 Hz | Fit residual %2 | RC time constant %3 us | Analytic frame droop %4% | Full baseline wander NOT QUALIFIED\n"))
    .arg(d.dc.acPoleHz,0,'g',7).arg(d.dc.acFitMaxResidual,0,'g',7)
    .arg(d.acTimeConstantSeconds*1e6,0,'g',7).arg(d.acFrameDroopFraction*100,0,'g',7)+
      sparamview::ui_language::textFor(this,QStringLiteral("Ideal RC only: longest periodic run %1 bits, droop %2%; at %3 bits (>=5 tau), remaining %4%.\n"))
      .arg(d.acRunBits,0,'g',7).arg(d.acRunDroopFraction*100,0,'g',7)
      .arg(d.acFiveTauBits,0,'g',12).arg(d.acFiveTauRemainingFraction*100,0,'g',7):QString();
  QString longText;
  if(d.dc.acModel) {
    if(d.acLongModelAvailable)
      longText=sparamview::ui_language::textFor(this,QStringLiteral("Isolated modeled step [1/3/5 tau] = %1 / %2 / %3 V/V | grid delta %4 | %5 (not physical qualification)\n"))
        .arg(d.acLongStepVPerV[0],0,'g',7).arg(d.acLongStepVPerV[1],0,'g',7)
        .arg(d.acLongStepVPerV[2],0,'g',7).arg(d.acLongGridMaxDelta,0,'g',7)
        .arg(d.acLongModelConverged?sparamview::ui_language::textFor(this,QStringLiteral("GRID AGREEMENT")):sparamview::ui_language::textFor(this,QStringLiteral("GRID LIMITED")));
    else longText=sparamview::ui_language::textFor(this,QStringLiteral("Isolated modeled long step: NOT EVALUATED\n"));
  }
  eyeMetrics_->setText(assumption+dcText+sparamview::ui_language::textFor(this,QStringLiteral("Coupling model: %1 (not physical topology proof)\n")).arg(sparamview::ui_language::textFor(this,QString::fromStdString(d.dc.couplingModel)))+acText+longText+sparamview::ui_language::textFor(this,QStringLiteral(
    "Simulated Channel Eye — Not Measured / Not PHY Compliance\n"
    "Height %1 mV | Width %2 ps (%3 UI) | Max-height phase %4 UI | Frame alignment %5 ps\n"
    "Low maximum %6 mV | High minimum %7 mV\n"
    "Original RX samples [%8, %9] mV | Fourier-interpolated RX [%10, %11] mV\n"
    "Bit rate %12 Gbps | Reference %13 GHz | Analysis cap %14 GHz"))
    .arg(d.eyeHeightV*1000,0,'g',7).arg(d.eyeWidthSeconds*1e12,0,'g',7)
    .arg(d.eyeWidthUI,0,'g',7).arg(d.samplingPhaseUI,0,'g',7)
    .arg(d.estimatedDelaySeconds*1e12,0,'g',7)
    .arg(d.maximumLowV*1000,0,'g',7).arg(d.minimumHighV*1000,0,'g',7)
    .arg(d.minimumReceivedV*1000,0,'g',7).arg(d.maximumReceivedV*1000,0,'g',7)
    .arg(d.minimumInterpolatedReceivedV*1000,0,'g',7)
    .arg(d.maximumInterpolatedReceivedV*1000,0,'g',7)
    .arg(d.bitRateHz/1e9,0,'g',7).arg(d.referenceFrequencyHz/1e9,0,'g',7)
    .arg(d.analysisStopHz/1e9,0,'g',7)+
    sparamview::ui_language::textFor(this,QStringLiteral("\nAbsolute transit delay: NOT QUALIFIED; frame alignment is circular."))+
    (d.phaseSlopeDelaySeconds && std::isfinite(*d.phaseSlopeDelaySeconds*1e12)?sparamview::ui_language::textFor(this,QStringLiteral("\nLinear phase-slope delay %1 ps (assumes no hidden phase wraps)."))
      .arg(*d.phaseSlopeDelaySeconds*1e12,0,'g',12):
      sparamview::ui_language::textFor(this,QStringLiteral("\nLinear phase-slope delay: NOT AVAILABLE.")))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nApplication %1 | Algorithm %2 (%3)"))
      .arg(QCoreApplication::applicationVersion(),
           QString::fromStdString(d.provenance.algorithm),
           QString::fromStdString(d.provenance.version))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nEye Width: sub-sample Fourier; threshold crossings interpolated | FFT %1 | UI %2 ps"))
      .arg(qulonglong(d.settings.fftLength)).arg(d.unitIntervalSeconds*1e12,0,'g',7)+
    sparamview::ui_language::textFor(this,QStringLiteral("\nPhase interpolation: %1 | Frequency cap: Brick-wall"))
      .arg(sparamview::ui_language::textFor(this,d.phaseAwareInterpolationUsed?
        QStringLiteral("Phase-aware"):QStringLiteral("Complex-linear")))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nFFT %1 | Original Samples/UI %2 | Sample interval %3 ps | Fourier factor %4x | Interpolated Samples/UI %5 | Grid %6 UI / %7 ps"))
      .arg(qulonglong(d.fftLength)).arg(qulonglong(d.originalSamplesPerUI))
      .arg(d.originalSampleIntervalSeconds*1e12,0,'g',12)
      .arg(qulonglong(d.fourierInterpolationFactor)).arg(qulonglong(d.interpolatedSamplesPerUI))
      .arg(d.interpolationGridIntervalUI,0,'g',12)
      .arg(d.interpolationGridIntervalSeconds*1e12,0,'g',12)+
    sparamview::ui_language::textFor(this,QStringLiteral("\nEye Width method: %1 | Threshold crossings: %2"))
      .arg(sparamview::ui_language::textFor(this,QString::fromStdString(d.eyeWidthCalculationMethod)),
           sparamview::ui_language::textFor(this,QString::fromStdString(d.thresholdCrossingMethod)))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nGrid interval is the sampling spacing, not the final Eye Width error bound."))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nPhase-aware: %1 | Applied delay: %2 ps | Phase slope: %3 ps | Complex-linear fallback: %4 | RX range validation: %5"))
      .arg(sparamview::ui_language::textFor(this,d.phaseAwareInterpolationUsed?QStringLiteral("YES"):QStringLiteral("NO")))
      .arg(d.phaseAwareInterpolationUsed?QString::number(d.interpolationDelaySeconds*1e12,'g',12):
           sparamview::ui_language::textFor(this,QStringLiteral("NOT_APPLIED")))
      .arg(d.phaseSlopeDelaySeconds?QString::number(*d.phaseSlopeDelaySeconds*1e12,'g',12):
           sparamview::ui_language::textFor(this,QStringLiteral("NOT_AVAILABLE")))
      .arg(sparamview::ui_language::textFor(this,d.complexLinearFallbackUsed?QStringLiteral("YES"):QStringLiteral("NO")))
      .arg(sparamview::ui_language::textFor(this,d.rxLinearRangeValidated?QStringLiteral("PASS"):QStringLiteral("NOT_VALIDATED")))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nDeterministic simulated NRZ; statistical BER not evaluated."))+
    (d.dc.originalStartHz>0?sparamview::ui_language::textFor(this,QStringLiteral("\nUnmeasured DC: below-band poles cannot be excluded.")):QString())+
    sparamview::ui_language::textFor(this,QStringLiteral("\n%1 | %2 | Frame %3 bits | Overlay %4 traces | Samples/UI %5 | Phase threshold: %6"))
      .arg(QString::fromStdString(d.transferParameter))
      .arg(d.reverse?sparamview::ui_language::textFor(this,QStringLiteral("Reverse")):sparamview::ui_language::textFor(this,QStringLiteral("Forward")))
      .arg(qulonglong(d.frameBitCount)).arg(qulonglong(d.overlayV.size()))
      .arg(qulonglong(d.settings.samplesPerUI))
      .arg(d.samplingPhaseThresholdOpen?sparamview::ui_language::textFor(this,QStringLiteral("OPEN")):sparamview::ui_language::textFor(this,QStringLiteral("NOT OPEN")))+
    (d.samplingPhaseThresholdOpen?sparamview::ui_language::textFor(this,QStringLiteral("\nDecision margin exists at selected phase under this model (not a mask PASS).")):
      sparamview::ui_language::textFor(this,QStringLiteral("\nAttention: threshold not open at selected phase under this model."))));
}
// The accepted EyeData is immutable and shared with the plot and PNG worker.
// This function owns only value captures and a worker-local atomic save file.
static ExportOutcome writeEyeCsv(const std::shared_ptr<const si::channel::EyeData> &data,
    const QString &sourceFilename,const QString &applicationVersion,
    const QString &destination,const si::ProtectedPaths &paths,ExportJob &job,
    const ExportStageProbe &probe,qint64 captureNs) {
  QElapsedTimer total,stage;total.start();stage.start();
  if(job.cancelled())return {ExportStatus::Cancelled,{}};
  ProtectedSaveFile file(destination,paths);
  if(!file.open(QIODevice::WriteOnly|QIODevice::Text))
    return {ExportStatus::Failed,QStringLiteral("Cannot open Eye CSV: ")+file.errorString()};
  const auto openNs=stage.nsecsElapsed();stage.restart();
  QTextStream out(&file);
  const auto &d=*data;
  const auto &eyeSettings=d.settings;
  std::string customBits;
  for(auto bit:eyeSettings.customBits) customBits.push_back(bit?'1':'0');
  auto safe=[](const std::string &s) {
    QString v=QString::fromStdString(s);
    v.replace(QLatin1Char('\r'),QLatin1Char(' '));
    v.replace(QLatin1Char('\n'),QLatin1Char(' '));
    v.replace(QStringLiteral("\""),QStringLiteral("\"\""));
    const QString trimmed=v.trimmed();
    if(!trimmed.isEmpty() && QStringLiteral("=+-@").contains(trimmed.front()))
      v.prepend(QLatin1Char('\''));
    return QStringLiteral("\"")+v+QStringLiteral("\"");
  };
  const auto n=[](double v){return QString::number(v,'g',17);};
  out<<"# warning,\"Simulated Channel Eye — Not Measured / Not PHY Compliance\"\n"
     <<"# input_mode,"<<(d.provenance.settingsIdentity.ends_with("|AUTO_PREVIEW_ASSUMED_MATCHED_400mVpp")?"AUTO_PREVIEW_ASSUMED":"MANUAL")<<"\n"
     <<"# source_filename,"<<safe(sourceFilename.toStdString())<<"\n"
     <<"# algorithm,"<<safe(d.provenance.algorithm)<<"\n"
     <<"# version,"<<safe(d.provenance.version)<<"\n"
     <<"# dc_status,"<<safe(d.dc.status)<<"\n"
     <<"# original_start_hz,"<<n(d.dc.originalStartHz)<<"\n"
     <<"# effective_start_hz,"<<n(d.dc.effectiveStartHz)<<"\n"
     <<"# first_positive_hz,"<<n(d.dc.firstPositiveHz)<<"\n"
     <<"# dc_method,"<<safe(d.dc.method)<<"\n"
     <<"# dc_real,"<<n(d.dc.value)<<"\n"
     <<"# dc_model_spread,"<<(d.dc.modelSpreadAvailable?n(d.dc.modelSpread):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# dc_quality,"<<(d.dc.limited?"LIMITED":"LOCAL_CHECKS_PASSED")<<"\n"
     <<"# coupling_model,"<<d.dc.couplingModel.c_str()<<"\n"
     <<"# ac_pole_hz,"<<(d.dc.acModel?n(d.dc.acPoleHz):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_fit_max_residual,"<<(d.dc.acModel?n(d.dc.acFitMaxResidual):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_time_constant_s,"<<(d.dc.acModel?n(d.acTimeConstantSeconds):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_analytic_frame_droop_fraction,"<<(d.dc.acModel?n(d.acFrameDroopFraction):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_longest_periodic_run_bits,"<<(d.dc.acModel?n(d.acRunBits):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_ideal_run_droop_fraction,"<<(d.dc.acModel?n(d.acRunDroopFraction):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_five_tau_run_bits,"<<(d.dc.acModel?n(d.acFiveTauBits):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_five_tau_remaining_fraction,"<<(d.dc.acModel?n(d.acFiveTauRemainingFraction):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_long_step_model,"<<(d.acLongModelAvailable?(d.acLongModelConverged?"GRID_AGREEMENT":"GRID_LIMITED"):"NOT_EVALUATED")<<"\n"
     <<"# ac_long_step_1tau_v_per_v,"<<(d.acLongModelAvailable?n(d.acLongStepVPerV[0]):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_long_step_3tau_v_per_v,"<<(d.acLongModelAvailable?n(d.acLongStepVPerV[1]):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_long_step_5tau_v_per_v,"<<(d.acLongModelAvailable?n(d.acLongStepVPerV[2]):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# ac_long_step_grid_delta,"<<(d.acLongModelAvailable?n(d.acLongGridMaxDelta):QStringLiteral("NOT_EVALUATED"))<<"\n"
     <<"# baseline_wander_coverage,NOT_QUALIFIED\n"
     <<"# dc_acknowledged,"<<(d.dc.requiresConfirmation && eyeSettings.acceptLimitedDc?"true":"false")<<"\n"
     <<"# transfer_parameter,"<<safe(d.transferParameter)<<"\n"
     <<"# victim_id,"<<safe(d.victimId)<<"\n"
     <<"# direction,"<<(d.reverse?"Reverse":"Forward")<<"\n"
     <<"# frame_bits,"<<d.frameBitCount<<"\n"
     <<"# overlay_count,"<<d.overlayV.size()<<"\n"
     <<"# custom_bits,"<<safe(customBits)<<"\n"
     <<"# sampling_phase_threshold_open,"<<(d.samplingPhaseThresholdOpen?"true":"false")<<"\n"
     <<"# frame_model,PERIODIC_FRAME\n"
     <<"# bit_rate_gbps,"<<n(d.bitRateHz/1e9)<<"\n"
     <<"# reference_frequency_ghz,"<<n(d.referenceFrequencyHz/1e9)<<"\n"
     <<"# analysis_stop_ghz,"<<n(d.analysisStopHz/1e9)<<"\n"
     <<"# samples_per_ui,"<<eyeSettings.samplesPerUI<<"\n"
     <<"# pattern,"<<int(eyeSettings.pattern)<<"\n"
     <<"# mode,"<<int(eyeSettings.mode)<<"\n"
     <<"# tx_low_incident_mv,"<<n(eyeSettings.electrical.txLowV*1000)<<"\n"
     <<"# tx_high_incident_mv,"<<n(eyeSettings.electrical.txHighV*1000)<<"\n"
     <<"# tx_source_ohm,"<<n(eyeSettings.electrical.txSourceOhm)<<"\n"
     <<"# rx_termination_ohm,"<<n(eyeSettings.electrical.rxTerminationOhm)<<"\n"
     <<"# rx_threshold_mv,"<<n(eyeSettings.electrical.rxThresholdV*1000)<<"\n"
     <<"# rx_input_min_mv,"<<n(eyeSettings.electrical.rxInputMinimumV*1000)<<"\n"
     <<"# rx_input_max_mv,"<<n(eyeSettings.electrical.rxInputMaximumV*1000)<<"\n"
     <<"# rx_range_tolerance_mv,"<<n(si::channel::kEyeRxRangeToleranceV*1000)<<"\n"
     <<"# eye_height_mv,"<<n(d.eyeHeightV*1000)<<"\n"
     <<"# eye_width_ui,"<<n(d.eyeWidthUI)<<"\n"
     <<"# eye_width_ps,"<<n(d.eyeWidthSeconds*1e12)<<"\n"
     <<"# sampling_phase_ui,"<<n(d.samplingPhaseUI)<<"\n"
     <<"# estimated_delay_ps,"<<n(d.estimatedDelaySeconds*1e12)<<"\n"
     <<"# estimated_delay_definition,CIRCULAR_IMPULSE_PEAK_ALIGNMENT\n"
     <<"# absolute_delay_status,NOT_QUALIFIED\n"
     <<"# phase_slope_assumption,LINEAR_MEASURED_PHASE_NO_HIDDEN_WRAPS\n"
     <<"# unmeasured_dc_status,"<<(d.dc.originalStartHz>0?"BELOW_BAND_UNIDENTIFIABLE":"MEASURED_DC_PRESENT")<<"\n"
     <<"# high_min_mv,"<<n(d.minimumHighV*1000)<<"\n"
     <<"# low_max_mv,"<<n(d.maximumLowV*1000)<<"\n"
     <<"# min_received_mv,"<<n(d.minimumReceivedV*1000)<<"\n"
     <<"# max_received_mv,"<<n(d.maximumReceivedV*1000)<<"\n"
     <<"# band_limited,"<<(d.bandLimited?"true":"false")<<"\n";
  for(const auto &field:eyeExportFields(d,applicationVersion)) {
    out<<"# "<<field.key<<",";
    if(field.quote) out<<safe(field.value.toStdString());
    else out<<field.value;
    out<<"\n";
  }
  out<<"# status,SIMULATED_ONLY\n"
     <<"Time_ps,TX_mV,RX_mV,Impulse_Unit,Unit_Pulse\n";
  out.flush();
  if(out.status()!=QTextStream::Ok) {
    return {ExportStatus::Failed,QStringLiteral("Eye CSV metadata write failed: ")+file.errorString()};
  }
  const auto metadataNs=stage.nsecsElapsed();
  if(job.cancelled())return {ExportStatus::Cancelled,{}};
  if(probe)probe(ExportStage::BeforeEncoding);
  if(job.cancelled())return {ExportStatus::Cancelled,{}};
  // Keep the metadata formatter unchanged. Numeric rows are ASCII; write
  // bounded batches instead of constructing a QString and inserting into a
  // QTextStream for every field. Windows' locale-independent to_chars uses
  // 17 significant digits (binary64 round-trip); keep Qt's formatting on
  // the other platforms and for nonfinite/zero values.
  const auto appendNumber=[](QByteArray &bytes,double value) {
#ifdef Q_OS_WIN
    if(std::isfinite(value) && value!=0.) {
      char buffer[64];
      const auto converted=std::to_chars(buffer,buffer+sizeof(buffer),value,
                                         std::chars_format::general,17);
      if(converted.ec==std::errc{}) {
        bytes.append(buffer,qsizetype(converted.ptr-buffer));
        return;
      }
    }
#endif
    bytes.append(QByteArray::number(value,'g',17));
  };
  constexpr qsizetype batchBytes=64*1024;
  QByteArray batch;
  batch.reserve(batchBytes+256);
  qint64 writeNs=0;
  const auto flushBatch=[&] {
    if(job.cancelled())return false;
    if(batch.isEmpty())return true;
    QElapsedTimer writeClock;writeClock.start();
    const auto count=file.write(batch);
    writeNs+=writeClock.nsecsElapsed();
    if(count!=batch.size())return false;
    batch.clear();
    batch.reserve(batchBytes+256);
    return true;
  };
  const auto batchFailure=[&]()->ExportOutcome {
    if(job.cancelled())return {ExportStatus::Cancelled,{}};
    return {ExportStatus::Failed,QStringLiteral("Eye CSV numerical write failed: ")+file.errorString()};
  };
  QElapsedTimer rowClock;
  rowClock.start();
  for(size_t i=0;i<d.timeSeconds.size();++i) {
    appendNumber(batch,d.timeSeconds[i]*1e12);batch.append(',');
    appendNumber(batch,d.transmittedV[i]*1000);batch.append(',');
    appendNumber(batch,d.receivedV[i]*1000);batch.append(',');
    appendNumber(batch,d.impulse.values[i]);batch.append(',');
    appendNumber(batch,d.unitPulse.values[i]);batch.append('\n');
    if(batch.size()>=batchBytes && !flushBatch())return batchFailure();
  }
  batch.append("Overlay_Index,Phase_UI,Received_mV\n");
  // Each overlay uses the same phase grid; format it once.
  std::vector<QByteArray> phaseText(d.overlayPhaseUI.size());
  for(size_t i=0;i<phaseText.size();++i)appendNumber(phaseText[i],d.overlayPhaseUI[i]);
  for(size_t k=0;k<d.overlayV.size();++k) {
    const auto index=QByteArray::number(qulonglong(k));
    for(size_t i=0;i<d.overlayV[k].size();++i) {
      batch.append(index);batch.append(',');
      batch.append(phaseText[i]);batch.append(',');
      appendNumber(batch,d.overlayV[k][i]*1000);batch.append('\n');
      if(batch.size()>=batchBytes && !flushBatch())return batchFailure();
    }
  }
  if(!flushBatch())return batchFailure();
  const auto rowsNs=rowClock.nsecsElapsed();
  if(probe)probe(ExportStage::BeforeCommit);
  if(!job.beginCommit())return {ExportStatus::Cancelled,{}};
  if(probe)probe(ExportStage::CommitAuthorized);
  rowClock.restart();
  const bool okay=file.commit();
  const auto commitNs=rowClock.nsecsElapsed();
  if(qEnvironmentVariableIsSet("SPARAMVIEW_EYE_CSV_TIMING")) {
    const auto ms=[](qint64 ns){return double(ns)/1e6;};
    std::ostringstream line;
    line<<std::fixed<<std::setprecision(6)<<"032_16A_CSV_WORKER fft="<<d.fftLength
      <<" samples="<<d.originalSamplesPerUI<<" gui_capture_ms="<<ms(captureNs)
      <<" file_open_ms="<<ms(openNs)<<" metadata_ms="<<ms(metadataNs)
      <<" rows_ms="<<ms(rowsNs)<<" row_format_and_serialize_ms="<<ms(rowsNs-writeNs)
      <<" batch_write_ms="<<ms(writeNs)<<" commit_ms="<<ms(commitNs)
      <<" worker_total_ms="<<ms(total.nsecsElapsed())<<" success="<<okay;
    std::cerr<<line.str()<<std::endl;
  }
  if(!okay)return {ExportStatus::Failed,QStringLiteral("Eye CSV write/commit failed: ")+file.errorString()};
  return {ExportStatus::Saved,{}};
}
void AnalysisWindow::exportEyeCsv() {
  if(!eyeResult_ || eyeExportRunning())return;
  const QString name=QFileDialog::getSaveFileName(this,
      sparamview::ui_language::textFor(this,QStringLiteral("Export simulated Eye numerical data")),sparamview::preferences::saveSuggestion(QStringLiteral("Eye.csv")),
      QStringLiteral("CSV (*.csv)"));
  if(name.isEmpty())return;
  if(!startEyeCsvExport(name,[this,name](const ExportOutcome &outcome) {
    if(outcome.status==ExportStatus::Saved)sparamview::preferences::rememberFile(name);
    else if(outcome.status==ExportStatus::Failed && !exportError_.isEmpty())showExportError();
  }) && !exportError_.isEmpty())showExportError();
}
bool AnalysisWindow::startEyeCsvExport(const QString &name, ExportCompletion completion, ExportStageProbe probe) {
  exportError_.clear();
  using S=si::channel::Status;
  if(!eyeResult_ || name.isEmpty() || !scheduler_ || !completion || closing_ ||
     eyeExportRunning() || scheduler_->exportRunning() ||
     (status_!=S::Warning && status_!=S::Valid))return false;
  if(!eyeResult_->rxLinearRangeValidated) {
    exportError_=QStringLiteral("Eye RX linear-range validation is not complete");
    return false;
  }
  if(scheduler_->exportSuspended()) {
    exportError_=QStringLiteral("Workspace operation in progress. Retry after it finishes.");
    return false;
  }
  QElapsedTimer capture;capture.start();
  const auto data=eyeResult_;
  const auto sourceFilename=eyeSourceFilename_;
  const auto applicationVersion=QCoreApplication::applicationVersion();
  const auto paths=context_.protectedPaths;
  const auto destination=QFileInfo(name).absoluteFilePath();
  const auto captureNs=capture.nsecsElapsed();
  try {
    eyeExportJob_=scheduler_->submitExport(this,
      [data,sourceFilename,applicationVersion,paths,destination,captureNs,probe=std::move(probe)](ExportJob &job) {
        return writeEyeCsv(data,sourceFilename,applicationVersion,destination,paths,job,probe,captureNs);
      },[this,completion=std::move(completion),capture](const ExportOutcome &outcome) {
        QElapsedTimer restore;restore.start();
        eyeExportJob_.reset();
        if(closing_)return;
        exportError_=outcome.error;
        if(exportStatusLabel_)exportStatusLabel_->setText(outcome.status==ExportStatus::Saved?QStringLiteral("CSV: OK"):
          outcome.status==ExportStatus::Cancelled?QStringLiteral("CSV: ")+sparamview::ui_language::textFor(this,QStringLiteral("Cancelled")):QStringLiteral("CSV: ERROR"));
        refreshEyeExportControls();
        if(qEnvironmentVariableIsSet("SPARAMVIEW_EYE_CSV_TIMING"))
          qInfo().nospace()<<"032_16A_CSV_GUI completion_ms="<<restore.nsecsElapsed()/1e6
            <<" request_to_completion_ms="<<capture.nsecsElapsed()/1e6;
        completion(outcome);
      });
  } catch(const std::exception &e) {
    exportError_=QString::fromUtf8(e.what());
    return false;
  }
  if(!eyeExportJob_)return false;
  if(exportStatusLabel_)exportStatusLabel_->setText(QStringLiteral("CSV…"));
  refreshEyeExportControls();
  return true;
}
void AnalysisWindow::exportEyePng() {
  if(!eyeResult_ || eyeExportRunning())return;
  const QString name=QFileDialog::getSaveFileName(this,
      sparamview::ui_language::textFor(this,QStringLiteral("Export simulated Eye graph")),sparamview::preferences::saveSuggestion(QStringLiteral("Eye.png")),
      QStringLiteral("PNG (*.png)"));
  if(name.isEmpty()) return;
  if(!startEyePngExport(name,[this,name](const ExportOutcome &outcome) {
    if(outcome.status==ExportStatus::Saved)sparamview::preferences::rememberFile(name);
    else if(outcome.status==ExportStatus::Failed && !exportError_.isEmpty())showExportError();
  }) && !exportError_.isEmpty())showExportError();
}
AnalysisWindow::~AnalysisWindow() { cancelWindowExports(); }
void AnalysisWindow::cancelWindowExports() {
  cancelEyeExport();
  if(ildPngJob_)ildPngJob_->cancel();
}
void AnalysisWindow::setProtectedPaths(const si::ProtectedPaths &paths) {
  cancelWindowExports();
  context_.protectedPaths=paths;
}
void AnalysisWindow::cancelEyeExport() {
  if(eyeExportJob_)eyeExportJob_->cancel();
}
void AnalysisWindow::refreshEyeExportControls() {
  if(feature_!=Feature::Eye)return;
  const bool ready=eyeResult_ && (status_==si::channel::Status::Valid || status_==si::channel::Status::Warning) &&
                    !eyeExportRunning();
  csv_->setEnabled(ready);
  png_->setEnabled(ready);
  if(cancelExport_) {
    cancelExport_->setEnabled(eyeExportRunning());
    cancelExport_->setVisible(eyeExportRunning());
  }
  if(exportStatusLabel_)exportStatusLabel_->setVisible(!exportStatusLabel_->text().isEmpty());
}
bool AnalysisWindow::startEyePngExport(const QString &name, ExportCompletion completion, ExportStageProbe probe) {
  exportError_.clear();
  using S=si::channel::Status;
  if(!eyeResult_ || !eyeGraph_ || name.isEmpty() || !scheduler_ || !completion ||
     closing_ || eyeExportRunning() || scheduler_->exportRunning() ||
     (status_!=S::Warning && status_!=S::Valid))return false;
  if(!eyeResult_->rxLinearRangeValidated) {
    exportError_=QStringLiteral("Eye RX linear-range validation is not complete");
    return false;
  }
  if(scheduler_->exportSuspended()) {
    exportError_=QStringLiteral("Workspace operation in progress. Retry after it finishes.");
    return false;
  }
  QElapsedTimer capture;capture.start();
  const auto &d=*eyeResult_;
  auto panel=static_cast<EyePlotPanel *>(eyeGraph_)->snapshot();
  const auto selected=ThemeManager::pngColors();
  const auto outputColors=selected.value_or(reportColors(Feature::Eye));
  panel.background=outputColors.canvas;
  for(auto &plot:panel.plots) {
    plot.colors=outputColors;
    plot.report=!selected;
  }
  const auto background=panel.background, foreground=panel.plots[0].colors.ink;
  const auto paths=context_.protectedPaths;
  const auto destination=QFileInfo(name).absoluteFilePath();
  // Resolve all GUI language and provenance values at acceptance.
  QFont font=eyeGraph_->font();
  font.setPointSizeF(10);
  const QString caption=sparamview::ui_language::textFor(this,QStringLiteral(
    "Simulated Channel Eye — Not Measured / Not PHY Compliance\n"
    "File: %1 | Revision: %2 | Channel: %3 | %4\n"
    "SHA-256: %5\n"
    "Bit rate: %6 Gbps | Reference: %7 GHz | Cap: %8 GHz"));
  const QString inputMode=d.provenance.settingsIdentity.ends_with("|AUTO_PREVIEW_ASSUMED_MATCHED_400mVpp")?
    QStringLiteral("\nAUTO PREVIEW: assumed 400 mVpp / matched Zref / PRBS7; not actual PHY settings."):QStringLiteral("\nMANUAL SETTINGS");
  const QString rangeSummary=sparamview::ui_language::textFor(this,QStringLiteral(
    "\nOriginal RX samples [%1, %2] mV | Fourier-interpolated RX [%3, %4] mV"))
    .arg(eyeResult_->minimumReceivedV*1000,0,'g',9)
    .arg(eyeResult_->maximumReceivedV*1000,0,'g',9)
    .arg(eyeResult_->minimumInterpolatedReceivedV*1000,0,'g',9)
    .arg(eyeResult_->maximumInterpolatedReceivedV*1000,0,'g',9);
  const QString applicationSummary=sparamview::ui_language::textFor(this,QStringLiteral("\nApplication %1 | Algorithm %2 (%3)"))
    .arg(QCoreApplication::applicationVersion(),QString::fromStdString(d.provenance.algorithm),
         QString::fromStdString(d.provenance.version));
  const QString gridSummary=sparamview::ui_language::textFor(this,QStringLiteral("\nFFT %1 | Original Samples/UI %2 | Sample interval %3 ps | Fourier factor %4x | Interpolated Samples/UI %5 | Grid %6 UI / %7 ps"))
    .arg(qulonglong(d.fftLength)).arg(qulonglong(d.originalSamplesPerUI))
    .arg(d.originalSampleIntervalSeconds*1e12,0,'g',12)
    .arg(qulonglong(d.fourierInterpolationFactor)).arg(qulonglong(d.interpolatedSamplesPerUI))
    .arg(d.interpolationGridIntervalUI,0,'g',12)
    .arg(d.interpolationGridIntervalSeconds*1e12,0,'g',12);
  const QString methodSummary=sparamview::ui_language::textFor(this,QStringLiteral("\nEye Width method: %1 | Threshold crossings: %2"))
    .arg(sparamview::ui_language::textFor(this,QString::fromStdString(d.eyeWidthCalculationMethod)),
         sparamview::ui_language::textFor(this,QString::fromStdString(d.thresholdCrossingMethod)))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nGrid interval is the sampling spacing, not the final Eye Width error bound."))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nFrequency cap: Brick-wall"));
  const QString interpolationSummary=sparamview::ui_language::textFor(this,QStringLiteral("\nPhase-aware: %1 | Applied delay: %2 ps | Phase slope: %3 ps | Complex-linear fallback: %4 | RX range validation: %5"))
    .arg(sparamview::ui_language::textFor(this,d.phaseAwareInterpolationUsed?QStringLiteral("YES"):QStringLiteral("NO")))
    .arg(d.phaseAwareInterpolationUsed?QString::number(d.interpolationDelaySeconds*1e12,'g',12):
         sparamview::ui_language::textFor(this,QStringLiteral("NOT_APPLIED")))
    .arg(d.phaseSlopeDelaySeconds?QString::number(*d.phaseSlopeDelaySeconds*1e12,'g',12):
         sparamview::ui_language::textFor(this,QStringLiteral("NOT_AVAILABLE")))
    .arg(sparamview::ui_language::textFor(this,d.complexLinearFallbackUsed?QStringLiteral("YES"):QStringLiteral("NO")))
    .arg(sparamview::ui_language::textFor(this,d.rxLinearRangeValidated?QStringLiteral("PASS"):QStringLiteral("NOT_VALIDATED")));
  const QString labeled=caption.arg(eyeSourceFilename_,
     QString::fromStdString(d.provenance.revision),
     QString::fromStdString(eyeResult_->victimId),
     sparamview::ui_language::textFor(this,eyeResult_->reverse?QStringLiteral("Reverse"):QStringLiteral("Forward")),
     QString::fromStdString(d.provenance.sourceSha256),
     QString::number(eyeResult_->bitRateHz/1e9,'g',7),
     QString::number(eyeResult_->referenceFrequencyHz/1e9,'g',7),
     QString::number(eyeResult_->analysisStopHz/1e9,'g',7))+sparamview::ui_language::textFor(this,inputMode)+rangeSummary+
    applicationSummary+gridSummary+methodSummary+interpolationSummary+
    sparamview::ui_language::textFor(this,QStringLiteral("\nDC: %1 | Original %2 Hz | Effective %3 Hz | %4"))
      .arg(sparamview::ui_language::textFor(this,QString::fromStdString(eyeResult_->dc.status)))
      .arg(eyeResult_->dc.originalStartHz,0,'g',12).arg(eyeResult_->dc.effectiveStartHz,0,'g',12)
      .arg(sparamview::ui_language::textFor(this,eyeResult_->dc.limited?QStringLiteral("LIMITED"):QStringLiteral("LOCAL CHECKS PASSED")))+
    sparamview::ui_language::textFor(this,QStringLiteral("\nAbsolute transit delay: NOT QUALIFIED; frame alignment is circular."))+
    (eyeResult_->dc.originalStartHz>0?sparamview::ui_language::textFor(this,QStringLiteral("\nUnmeasured DC: below-band poles cannot be excluded.")):QString());
  QMap<QString,QString> metadata;
  metadata.insert(QStringLiteral("AbsoluteDelayStatus"),QStringLiteral("NOT_QUALIFIED"));
  metadata.insert(QStringLiteral("FrameAlignmentPs"),QString::number(eyeResult_->estimatedDelaySeconds*1e12,'g',17));
  metadata.insert(QStringLiteral("OriginalRxMinimumMv"),QString::number(eyeResult_->minimumReceivedV*1000,'g',17));
  metadata.insert(QStringLiteral("OriginalRxMaximumMv"),QString::number(eyeResult_->maximumReceivedV*1000,'g',17));
  metadata.insert(QStringLiteral("InterpolatedRxMinimumMv"),QString::number(eyeResult_->minimumInterpolatedReceivedV*1000,'g',17));
  metadata.insert(QStringLiteral("InterpolatedRxMaximumMv"),QString::number(eyeResult_->maximumInterpolatedReceivedV*1000,'g',17));
  metadata.insert(QStringLiteral("RxRangeToleranceMv"),QString::number(si::channel::kEyeRxRangeToleranceV*1000,'g',17));
  metadata.insert(QStringLiteral("UnmeasuredDCStatus"),eyeResult_->dc.originalStartHz>0?QStringLiteral("BELOW_BAND_UNIDENTIFIABLE"):QStringLiteral("MEASURED_DC_PRESENT"));
  metadata.insert(QStringLiteral("SourceSHA256"),
                 QString::fromStdString(d.provenance.sourceSha256));
  metadata.insert(QStringLiteral("SourceFile"),eyeSourceFilename_);
  metadata.insert(QStringLiteral("Revision"),
                 QString::fromStdString(d.provenance.revision));
  metadata.insert(QStringLiteral("MappingIdentity"),
                 QString::fromStdString(d.provenance.mappingIdentity));
  metadata.insert(QStringLiteral("SettingsIdentity"),
                 QString::fromStdString(d.provenance.settingsIdentity));
  metadata.insert(QStringLiteral("Algorithm"),
                 QString::fromStdString(d.provenance.algorithm));
  metadata.insert(QStringLiteral("AlgorithmVersion"),
                 QString::fromStdString(d.provenance.version));
  metadata.insert(QStringLiteral("TransferParameter"),QString::fromStdString(eyeResult_->transferParameter));
  metadata.insert(QStringLiteral("VictimId"),QString::fromStdString(eyeResult_->victimId));
  metadata.insert(QStringLiteral("Direction"),eyeResult_->reverse?QStringLiteral("Reverse"):QStringLiteral("Forward"));
  metadata.insert(QStringLiteral("FrameBits"),QString::number(qulonglong(eyeResult_->frameBitCount)));
  metadata.insert(QStringLiteral("PhaseThresholdOpen"),eyeResult_->samplingPhaseThresholdOpen?QStringLiteral("true"):QStringLiteral("false"));
  metadata.insert(QStringLiteral("InputMode"),inputMode.trimmed());
  metadata.insert(QStringLiteral("DCStatus"),QString::fromStdString(eyeResult_->dc.status));
  metadata.insert(QStringLiteral("DCMethod"),QString::fromStdString(eyeResult_->dc.method));
  metadata.insert(QStringLiteral("OriginalStartHz"),QString::number(eyeResult_->dc.originalStartHz,'g',17));
  metadata.insert(QStringLiteral("EffectiveStartHz"),QString::number(eyeResult_->dc.effectiveStartHz,'g',17));
  metadata.insert(QStringLiteral("DCQuality"),eyeResult_->dc.limited?QStringLiteral("LIMITED"):QStringLiteral("LOCAL_CHECKS_PASSED"));
  metadata.insert(QStringLiteral("DCReal"),QString::number(eyeResult_->dc.value,'g',17));
  metadata.insert(QStringLiteral("CouplingModel"),QString::fromStdString(eyeResult_->dc.couplingModel));
  metadata.insert(QStringLiteral("BaselineWanderCoverage"),QStringLiteral("NOT_QUALIFIED"));
  if(eyeResult_->dc.acModel) {
    metadata.insert(QStringLiteral("ACPoleHz"),QString::number(eyeResult_->dc.acPoleHz,'g',17));
    metadata.insert(QStringLiteral("ACFitMaxResidual"),QString::number(eyeResult_->dc.acFitMaxResidual,'g',17));
    metadata.insert(QStringLiteral("ACTimeConstantSeconds"),QString::number(eyeResult_->acTimeConstantSeconds,'g',17));
    metadata.insert(QStringLiteral("ACAnalyticFrameDroopFraction"),QString::number(eyeResult_->acFrameDroopFraction,'g',17));
    metadata.insert(QStringLiteral("ACLongestPeriodicRunBits"),QString::number(eyeResult_->acRunBits,'g',17));
    metadata.insert(QStringLiteral("ACIdealRunDroopFraction"),QString::number(eyeResult_->acRunDroopFraction,'g',17));
    metadata.insert(QStringLiteral("ACFiveTauRunBits"),QString::number(eyeResult_->acFiveTauBits,'g',17));
    metadata.insert(QStringLiteral("ACFiveTauRemainingFraction"),QString::number(eyeResult_->acFiveTauRemainingFraction,'g',17));
    metadata.insert(QStringLiteral("ACLongStepModel"),eyeResult_->acLongModelAvailable?
      (eyeResult_->acLongModelConverged?QStringLiteral("GRID_AGREEMENT"):QStringLiteral("GRID_LIMITED")):
      QStringLiteral("NOT_EVALUATED"));
    if(eyeResult_->acLongModelAvailable) {
      metadata.insert(QStringLiteral("ACLongStep1TauVPerV"),QString::number(eyeResult_->acLongStepVPerV[0],'g',17));
      metadata.insert(QStringLiteral("ACLongStep3TauVPerV"),QString::number(eyeResult_->acLongStepVPerV[1],'g',17));
      metadata.insert(QStringLiteral("ACLongStep5TauVPerV"),QString::number(eyeResult_->acLongStepVPerV[2],'g',17));
      metadata.insert(QStringLiteral("ACLongGridDelta"),QString::number(eyeResult_->acLongGridMaxDelta,'g',17));
    }
  }
  metadata.insert(QStringLiteral("DCModelSpread"),eyeResult_->dc.modelSpreadAvailable?
    QString::number(eyeResult_->dc.modelSpread,'g',17):QStringLiteral("NOT_EVALUATED"));
  for(const auto &field:eyeExportFields(d,QCoreApplication::applicationVersion()))
    metadata.insert(field.key,field.value);
  metadata.insert(QStringLiteral("DCAcknowledged"),eyeResult_->dc.requiresConfirmation &&
    eyeResult_->settings.acceptLimitedDc?QStringLiteral("true"):QStringLiteral("false"));
  metadata.insert(QStringLiteral("PlotView"),QString::number(eyeView_->currentIndex()));
  metadata.insert(QStringLiteral("SimulationStatus"),
                 QStringLiteral("SIMULATED_ONLY / NOT_PHY_COMPLIANCE"));
  try {
    const auto captureNs=capture.nsecsElapsed();
    eyeExportJob_=scheduler_->submitExport(this,
      [panel,background,foreground,paths,destination,font,labeled,metadata,captureNs,probe=std::move(probe)](ExportJob &job)->ExportOutcome {
        QElapsedTimer total,stage;total.start();stage.start();
        if(job.cancelled())return {ExportStatus::Cancelled,{}};
        // Reuse the same file preservation contract as synchronous exporters.
        // No QWidget, QPixmap, or live analysis state is touched by the worker.
        EyePngTiming timing;
        TimedEyeSaveFile file(destination,paths,timing);
        if(!file.open(QIODevice::WriteOnly))
          return {ExportStatus::Failed,QStringLiteral("Eye PNG open failed: ")+file.errorString()};
        const auto openNs=stage.nsecsElapsed();stage.restart();
        const QImage graph=renderEyePanel(panel,job,timing);
        const auto graphNs=stage.nsecsElapsed();stage.restart();
        if(job.cancelled())return {ExportStatus::Cancelled,{}};
        if(graph.isNull())return {ExportStatus::Failed,QStringLiteral("Eye graph cannot be rendered")};
        const int flags=Qt::AlignLeft|Qt::AlignTop|Qt::TextWrapAnywhere;
        const int footerHeight=std::max(208,QFontMetrics(font,&graph)
            .boundingRect(QRect(0,0,graph.width()-20,16000),flags,labeled).height()+16);
        if(footerHeight>2048) {
          return {ExportStatus::Failed,QStringLiteral("Eye PNG provenance exceeds export size budget")};
        }
        const auto footerMeasureNs=stage.nsecsElapsed();stage.restart();
        QImage output(graph.width(),graph.height()+footerHeight,
                      QImage::Format_ARGB32_Premultiplied);
        if(output.isNull()) {
          return {ExportStatus::Failed,QStringLiteral("Eye graph cannot be rendered")};
        }
        output.fill(background);
        timing.allocation+=stage.nsecsElapsed();stage.restart();
        QPainter p(&output);
        p.drawImage(0,0,graph);
        p.setPen(foreground);
        p.setFont(font);
        p.drawText(QRect(10,graph.height()+4,output.width()-20,footerHeight-8),flags,labeled);
        p.end();
        const auto footerNs=footerMeasureNs+stage.nsecsElapsed();stage.restart();
        for(auto it=metadata.cbegin();it!=metadata.cend();++it)output.setText(it.key(),it.value());
        const auto metaNs=stage.nsecsElapsed();stage.restart();
        if(job.cancelled())return {ExportStatus::Cancelled,{}};
        if(probe)probe(ExportStage::BeforeEncoding);
        if(job.cancelled())return {ExportStatus::Cancelled,{}};
        if(!output.save(&file,"PNG"))
          return {ExportStatus::Failed,QStringLiteral("Eye PNG write failed: ")+file.errorString()};
        // Cancellation and protection changes revoke authorization until
        // beginCommit wins. After that, report the actual atomic commit result.
        const auto encodeNs=stage.nsecsElapsed();stage.restart();
        if(probe)probe(ExportStage::BeforeCommit);
        if(!job.beginCommit())return {ExportStatus::Cancelled,{}};
        if(probe)probe(ExportStage::CommitAuthorized);
        if(!file.commit())return {ExportStatus::Failed,QStringLiteral("Eye PNG commit failed: ")+file.errorString()};
        if(qEnvironmentVariableIsSet("SPARAMVIEW_EYE_PNG_TIMING")) {
          const auto ms=[](qint64 ns){return double(ns)/1e6;};
          std::ostringstream line;
          line<<std::fixed<<std::setprecision(6)<<"032_15_PNG_WORKER fft="<<panel.plots[0].data->fftLength
            <<" samples="<<panel.plots[0].data->originalSamplesPerUI<<" view="<<metadata.value(QStringLiteral("PlotView")).toStdString()
            <<" gui_capture_ms="<<ms(captureNs)<<" file_open_ms="<<ms(openNs)<<" graph_ms="<<ms(graphNs)
            <<" graph_render_ms="<<ms(timing.render)<<" panel_composition_ms="<<ms(timing.panelComposition)
            <<" image_allocation_ms="<<ms(timing.allocation)<<" footer_ms="<<ms(footerNs)<<" metadata_apply_ms="<<ms(metaNs)
            <<" encode_and_write_ms="<<ms(encodeNs)<<" file_writeData_ms="<<ms(timing.write)
            <<" encode_excluding_writeData_ms="<<ms(encodeNs-timing.write)<<" commit_ms="<<ms(stage.nsecsElapsed())
            <<" worker_total_ms="<<ms(total.nsecsElapsed());
          std::cerr<<line.str()<<std::endl;
        }
        return {ExportStatus::Saved,{}};
      },[this,completion=std::move(completion)](const ExportOutcome &outcome) {
        eyeExportJob_.reset();
        if(closing_)return;
        exportError_=outcome.error;
        if(exportStatusLabel_)exportStatusLabel_->setText(outcome.status==ExportStatus::Saved?QStringLiteral("PNG: OK"):
          outcome.status==ExportStatus::Cancelled?QStringLiteral("PNG: ")+sparamview::ui_language::textFor(this,QStringLiteral("Cancelled")):QStringLiteral("PNG: ERROR"));
        refreshEyeExportControls();
        completion(outcome);
      });
  } catch(const std::exception &e) {
    exportError_=QString::fromUtf8(e.what());
    return false;
  }
  if(!eyeExportJob_)return false;
  if(exportStatusLabel_)exportStatusLabel_->setText(QStringLiteral("PNG…"));
  refreshEyeExportControls();
  return true;
}

void AnalysisWindow::closeEvent(QCloseEvent *event) {
  closing_=true;
  cancelWindowExports();
  dismissEyeDcPrompt();
  if (scheduler_ && scheduler_->running(feature_)) cancelWork();
  progressPoll_.stop();
  QWidget::closeEvent(event);
}

AnalysisWindowManager::AnalysisWindowManager(QMainWindow *owner)
    : QObject(owner), owner_(owner), scheduler_(this) {
  retirementPoll_.setInterval(50);
  connect(&retirementPoll_, &QTimer::timeout, this, [this] {
    if (scheduler_.inFlight() != 0) return;
    retirementPoll_.stop();
    for (auto &workspace : retiredWorkspaces_)
      if (workspace && !workspace->remove()) {
        qWarning() << "SParamView: retired analysis workspace cleanup deferred";
        sparamview::ui_language::status(owner_->statusBar(),"Previous cache could not be removed; cleanup will be retried on exit.");
      }
    retiredWorkspaces_.clear();
  });
}
AnalysisWindowManager::~AnalysisWindowManager() {
  scheduler_.invalidate();
  retirementPoll_.stop();
  closeAllWindows();
  // The scheduler member is destroyed (and its workers joined) before the
  // retained cache vector is destroyed; this ordering is intentional.
}
void AnalysisWindowManager::installMenu() {
  auto *menu = owner_->menuBar()->addMenu(QStringLiteral("Analysis"));
  menu->setObjectName(QStringLiteral("channelAnalysisMenu"));
  for (int i = 0; i < featureCount; ++i) {
    const auto feature = static_cast<Feature>(i);
    if (!isReleaseFeature(feature)) continue;
    auto *action = menu->addAction(labelFor(feature));
    const QStringList names = {QStringLiteral("ILD"), QStringLiteral("ICN"),
                               QStringLiteral("Eye")};
    action->setObjectName(QStringLiteral("analysisAction") + names[i]);
    action->setEnabled(false);
    action->setToolTip(QStringLiteral("Available after the numerical engine is verified"));
    connect(action, &QAction::triggered, this, [this, feature] {
      if (available_[int(feature)]) openWindow(feature);
    });
    actions_[i] = action;
  }
}
void AnalysisWindowManager::refreshLanguage(const QString &codeValue) {
  for(auto &window:windows_) if(window) window->refreshLanguage(codeValue);
}
void AnalysisWindowManager::setContext(AnalysisContext context) {
  scheduler_.cancelExport();
  context.generation = ++contextGeneration_;
  context_ = std::move(context);
  scheduler_.invalidate();
  for (auto &window : windows_)
    if (window) window->setContext(context_);
}
void AnalysisWindowManager::setProtectedPaths(const si::ProtectedPaths &paths) {
  scheduler_.cancelExport();
  context_.protectedPaths = paths;
  for (auto &window : windows_)
    if (window) window->setProtectedPaths(paths);
}
void AnalysisWindowManager::closeAllWindows() {
  scheduler_.cancelExport();
  for (auto &window : windows_) {
    if (auto *current = window.data()) {
      // WA_DeleteOnClose defers destruction. Detach the registry immediately
      // so a subsequent open never reuses a retiring window.
      window.clear();
      current->close();
    }
  }
}
void AnalysisWindowManager::retireWorkspace(std::shared_ptr<QTemporaryDir> workspace) {
  if (!workspace) return;
  if (scheduler_.inFlight() == 0) {
    if (!workspace->remove()) {
      qWarning() << "SParamView: retired workspace cleanup deferred";
      sparamview::ui_language::status(owner_->statusBar(),"Previous cache could not be removed; cleanup will be retried on exit.");
    }
    return;
  }
  retiredWorkspaces_.push_back(std::move(workspace));
  retirementPoll_.start();
}
void AnalysisWindowManager::setIldSourceProvider(IldSourceProvider provider) {
  ildProvider_=std::move(provider);
  if(windows_[int(Feature::Ild)])
    windows_[int(Feature::Ild)]->setIldSourceProvider(ildProvider_);
  setEngineAvailable(Feature::Ild,bool(ildProvider_));
}
void AnalysisWindowManager::setIcnSourceProvider(IcnSourceProvider provider) {
  icnProvider_=std::move(provider);
  if(windows_[int(Feature::Icn)])
    windows_[int(Feature::Icn)]->setIcnSourceProvider(icnProvider_);
  setEngineAvailable(Feature::Icn,bool(icnProvider_));
}
void AnalysisWindowManager::setEyeSourceProvider(EyeSourceProvider provider) {
  eyeProvider_=std::move(provider);
  if(windows_[int(Feature::Eye)])
    windows_[int(Feature::Eye)]->setEyeSourceProvider(eyeProvider_);
  setEngineAvailable(Feature::Eye,bool(eyeProvider_));
}
void AnalysisWindowManager::setEngineAvailable(Feature feature, bool available) {
  if (!isReleaseFeature(feature)) return;
  available_[int(feature)] = available;
  if (auto *action = actions_[int(feature)])
    action->setEnabled(available);
}
AnalysisWindow *AnalysisWindowManager::openWindow(Feature feature) {
  if (!isReleaseFeature(feature)) return nullptr;
  const int index = int(feature);
  if (windows_[index]) {
    windows_[index]->show();
    windows_[index]->raise();
    windows_[index]->activateWindow();
    return windows_[index];
  }
  auto *window = new AnalysisWindow(feature, &scheduler_, owner_);
  if(feature == Feature::Ild) window->setIldSourceProvider(ildProvider_);
  if(feature == Feature::Icn) window->setIcnSourceProvider(icnProvider_);
  if(feature == Feature::Eye) window->setEyeSourceProvider(eyeProvider_);
  window->setContext(context_);
  window->refreshLanguage(sparamview::ui_language::code(sparamview::ui_language::current(owner_)));
  windows_[index] = window;
  // QPointer clears itself on destruction. An old deferred deletion must
  // not clear the registry entry for a replacement window.
  window->show();
  window->raise();
  window->activateWindow();
  return window;
}
detail::EyeLiveRaster detail::renderEyeRaster(const EyeLiveKey &key) {
  EyeLiveRaster result;
  const QSize pixels=eyePixels(key.logicalSize,key.dpr);
  result.image=QImage(pixels,QImage::Format_ARGB32_Premultiplied);
  if(result.image.isNull())return result;
  result.image.setDevicePixelRatio(key.dpr);
  result.image.fill(key.plot.colors.canvas);
  QPainter rasterPainter(&result.image);
  rasterPainter.setFont(key.plot.font);
  drawEyeStaticPlot(rasterPainter,key.plot,key.logicalSize,
    [&result](int,double x0,double x1,double y0,double y1) {
      result.axes={x0,x1,y0,y1};
      result.axesValid=true;
    });
  rasterPainter.end();
  return result;
}
} // namespace si::gui
