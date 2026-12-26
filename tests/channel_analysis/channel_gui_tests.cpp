// 012_04: event-loop and worker lifecycle tests (no numerical engine needed).
#include "si/exact_value.hpp"
#include "gui/analysis/analysis_windows.hpp"
#include "../../src/gui/analysis/plot_axis.hpp"
#include "../gui_responsiveness_03213.hpp"
#include <QApplication>
#include <QMenu>
#include "gui/theme_manager.hpp"
#include "../custom_plot_theme.hpp"
#include "gui/analysis/eye_raster.hpp"
#include <QPixmap>
#include <QLabel>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QDir>
#include <QEvent>
#include <QPointer>
#include <QThread>
#include <QTimer>
#include <iostream>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <filesystem>
#include <QTemporaryDir>
#include <QFile>
#include <QImage>
#include <QMap>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QScrollBar>
#include <QVariant>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPalette>
#include <QColor>
#include <stdexcept>

using namespace si::gui;
using S = si::channel::Status;
namespace {
void check(bool condition, const char *message) {
  if (!condition) throw std::runtime_error(message);
}
// Optional evidence capture; only on explicitly configured qualification runs.
void capture016(AnalysisWindow *window,const QString &name) {
  const auto path=qEnvironmentVariable("SPARAMVIEW_ANALYSIS_CAPTURE_DIR");
  if(path.isEmpty())return;
  check(QDir().mkpath(path),"016 capture directory failed");
  const auto original=window->size();
  window->resize(1024,768);
  QApplication::processEvents();
  // Multi-view raster completion is asynchronous at every FFT size. Preserve
  // the real screenshot evidence: do not capture a visible loading panel.
  if(window->feature()==Feature::Eye) {
    QElapsedTimer deadline;deadline.start();
    const auto ready=[&] {
      for(const auto *id:{"eyeResultGraph","eyeWaveformGraph","eyeResponseGraph"}) {
        const auto *plot=window->findChild<QWidget *>(id);
        if(plot && plot->isVisible() && !plot->visibleRegion().isEmpty() &&
           !plot->property("eyeLiveRasterReady").toBool())return false;
      }
      return true;
    };
    while(!ready() && deadline.elapsed()<10000) {
      QCoreApplication::processEvents(QEventLoop::AllEvents,30);
      QThread::msleep(2);
    }
    check(ready(),"032_16A visible multi-view raster not ready for evidence");
  }
  check(window->grab().save(QDir(path).filePath(name)),"016 actual GUI capture failed");
  window->resize(original);
  QApplication::processEvents();
}
bool pumpUntil(const std::function<bool()> &predicate, int timeoutMs = 6000) {
  QElapsedTimer elapsed;
  elapsed.start();
  while (!predicate() && elapsed.elapsed() < timeoutMs) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 30);
    QThread::msleep(2);
  }
  QCoreApplication::processEvents();
  return predicate();
}
bool saveIldPng(AnalysisWindow *window,const QString &path,ExportStageProbe probe=[](ExportStage){}) {
  auto result=std::make_shared<std::optional<ExportOutcome>>();
  if(!window->startIldPngExport(path,[result](const ExportOutcome &o){*result=o;},std::move(probe)))return false;
  check(pumpUntil([&]{return result->has_value();},15000),"033_11 missing ILD completion");
  return (*result)->status==ExportStatus::Saved;
}
// All old PNG assertions now exercise the production asynchronous request and
// terminal callback. Keep the wait in the test harness only.
bool saveEyePng(AnalysisWindow *window,const QString &path) {
  auto result=std::make_shared<std::optional<ExportOutcome>>();
  if(!window->startEyePngExport(path,[result](const ExportOutcome &outcome){*result=outcome;}))return false;
  check(pumpUntil([&]{return result->has_value();},15000),"032_15 Eye PNG export did not complete");
  check(!window->eyeExportRunning(),"032_15 terminal callback before GUI restoration");
  const bool success=(*result)->status==ExportStatus::Saved;
  const auto evidence=qEnvironmentVariable("SPARAMVIEW_EYE_EXPORT_EVIDENCE");
  if(success && !evidence.isEmpty() && !path.endsWith(QStringLiteral("eye-async-recovery.png"))) {
    static int sequence=0;
    check(QDir().mkpath(evidence),"032_15 evidence directory");
    const QString target=QDir(evidence).filePath(QString::number(++sequence)+QStringLiteral(".png"));
    check(QFile::copy(path,target),"032_15 copy PNG evidence");
  }
  return success;
}
// CSV follows the same production completion path; only the harness pumps events.
bool saveEyeCsv(AnalysisWindow *window,const QString &path) {
  auto result=std::make_shared<std::optional<ExportOutcome>>();
  if(!window->startEyeCsvExport(path,[result](const ExportOutcome &outcome){*result=outcome;}))return false;
  check(pumpUntil([&]{return result->has_value();},15000),"032_16A Eye CSV export did not complete");
  check(!window->eyeExportRunning(),"032_16A terminal callback before GUI restoration");
  return (*result)->status==ExportStatus::Saved;
}
// Wait for the normal event loop to paint the new data; grab() would
// itself force painting and can mask a native window update regression.
QVariantList paintedAxes(QWidget *plot,int panel) {
  const QByteArray key=QByteArray("paintedAxes")+QByteArray::number(panel);
  const bool painted=pumpUntil([&]{return plot->property(key.constData()).toList().size()==4;});
  if(!painted)
    std::cerr<<"022 PAINT DIAGNOSTIC: widget="<<plot->objectName().toStdString()
             <<" panel="<<panel<<" size="<<plot->width()<<"x"<<plot->height()
             <<" visible="<<plot->isVisible()<<" exposedRegion="<<!plot->visibleRegion().isEmpty()<<std::endl;
  check(painted,"Analysis result did not reach normal paint event");
  const auto axes=plot->property(key.constData()).toList();
  for(const auto &v:axes) check(std::isfinite(v.toDouble()),"Nonfinite painted axis");
  check(axes[1].toDouble()>axes[0].toDouble() &&
        axes[3].toDouble()>axes[2].toDouble(),"Degenerate painted axis");
  return axes;
}
// Exercise the real result widget without submitting another analysis job.
void checkChannelThemes(QApplication &app,AnalysisWindow *window,QWidget *plot,int panel) {
  using namespace sparamview::theme;
  const auto axes=paintedAxes(plot,panel);
  const auto palette=app.palette();
  const auto sheet=app.styleSheet();
  const auto original=ThemeManager::current();
  const auto *label=window->findChild<QLabel *>("analysisStatus");
  check(label!=nullptr,"Missing channel status");
  const auto summary=label->text();
  for(auto base:std::array<std::optional<Id>,6>{Id::Light,Id::Graphite,Id::Navy,std::nullopt,Id::Forest,original}) {
    const auto colors=plot_test::applyCase(app,base);
    const auto id=colors.id;
    const auto image=plot->grab().toImage();
    check(!image.isNull() && image.pixelColor(0,0)==colors.canvas,
          "Channel graph canvas did not follow theme");
    check(paintedAxes(plot,panel)==axes && label->text()==summary,
          "Changing theme changed channel axes or results");
    // The exact-fit ILD fixture can cover the entire raw trace.
    // Inspect the fitted curve or the RMS total, allowing antialiasing.
    const auto target=panel==0 ? colors.trace(2) : colors.ink;
    bool found=false;
    const int margin=int(24*image.devicePixelRatio());
    for(int y=margin;y<image.height()-margin && !found;++y)
      for(int x=image.width()/3;x<2*image.width()/3;++x) {
        const auto pixel=image.pixelColor(x,y);
        if(std::abs(pixel.red()-target.red())<16 &&
           std::abs(pixel.green()-target.green())<16 &&
           std::abs(pixel.blue()-target.blue())<16) {
          found=true;
          break;
        }
      }
    check(found,"Missing themed fit or RMS total");
    if(id==Id::Navy) {
      QTemporaryDir out;
      QMenu view;
      ThemeManager::installMenu(view);
      auto *toggle=view.findChild<QAction *>("pngFollowScreen");
      check(out.isValid() && toggle && !toggle->isChecked(),"Channel PNG default selection");
      const auto save=[&](const QString &file) {
        const auto path=out.filePath(file);
        check(panel==0 ? saveIldPng(window,path) : window->saveIcnPng(path),"Channel PNG write");
        return QImage(path);
      };
      const auto light=save("light.png");
      toggle->trigger();
      const auto current=save("current.png");
      toggle->trigger();
      check(light.size()==image.size() && current.size()==image.size() &&
            light.pixelColor(0,0)==Qt::white && current.pixelColor(0,0)==colors.canvas &&
            light.textKeys()==current.textKeys() && ThemeManager::current()==id &&
            paintedAxes(plot,panel)==axes,"Channel PNG palette, size, metadata or axes");
      for(const auto &key:light.textKeys())
        check(light.text(key)==current.text(key),"Channel PNG provenance changed");
    }
  }
  app.setStyleSheet(sheet);
  app.setPalette(palette);
}
// Exercise the worker renderer with odd logical dimensions at fractional DPR.
void checkEyeRasters() {
  using namespace sparamview::theme;
  auto data=std::make_shared<si::channel::EyeData>();
  data->overlayPhaseUI={0,1,2};
  data->overlayV={{-0.4,0.4,-0.4},{0.4,-0.4,0.4}};
  data->minimumHighV=0.3;
  data->maximumLowV=-0.3;
  data->samplingPhaseThresholdOpen=true;
  data->samplingPhaseUI=0.25;
  data->timeStepSeconds=1e-12;
  data->timeSeconds={0,1e-12,2e-12};
  data->transmittedV=data->unitPulse.values=data->overlayV.front();
  data->receivedV=data->impulse.values=data->overlayV.back();
  si::gui::detail::EyeLiveKey key{};
  key.logicalSize={401,233};
  key.plot.data=data;
  for(int view=0;view<3;++view) {
    key.plot.view=view;
    std::optional<std::array<double,4>> axes;
    for(auto id:{Id::Light,Id::Graphite,Id::Navy,Id::Forest}) {
      const auto colors=ThemeManager::colors(id);
      key.plot.colors=colors;
      for(int percent:{100,125,150,200}) {
        key.dpr=percent/100.0;
        auto stale=key;
        stale.dpr+=0.25;
        check(!(key==stale),"Eye raster key ignored DPR");
        stale=key;
        stale.plot.colors=ThemeManager::colors(id==Id::Light?Id::Navy:Id::Light);
        check(!(key==stale),"Eye raster key ignored theme");
        stale=key;
        stale.plot.colors.traces[3]=QColor("#123456");
        check(!(key==stale),"Eye raster key ignored a single trace edit");
        stale=key;
        ++stale.paletteKey;
        check(!(key==stale),"Eye raster key ignored palette");
        const auto raster=si::gui::detail::renderEyeRaster(key);
        const auto &image=raster.image;
        check(raster.axesValid && (!axes || *axes==raster.axes),"Eye raster axes changed");
        axes=raster.axes;
        check(image.size()==QSize((401*percent+99)/100,(233*percent+99)/100) &&
              si::exactValue(image.devicePixelRatio(),key.dpr) &&
              image.pixelColor(0,0)==colors.canvas,"Eye raster dimensions or canvas");
        const auto target=view==0?colors.ng:colors.trace(3);
        bool found=false;
        for(int y=int(49*key.dpr);y<int(180*key.dpr) && !found;++y)
          for(int x=int(76*key.dpr);x<int(375*key.dpr);++x) {
            const auto pixel=image.pixelColor(x,y);
            if(std::abs(pixel.red()-target.red())<20 &&
               std::abs(pixel.green()-target.green())<20 &&
               std::abs(pixel.blue()-target.blue())<20) {
              found=true;
              break;
            }
          }
        check(found,"Missing Eye threshold or RX/impulse color");
      }
    }
  }
}

void checkReadout(QWidget *plot,const QString &expected) {
  const auto move=[plot](QPoint pos) {
    QMouseEvent event(QEvent::MouseMove,QPointF(pos),QPointF(plot->mapToGlobal(pos)),
                      Qt::NoButton,Qt::NoButton,Qt::NoModifier);
    QCoreApplication::sendEvent(plot,&event);
  };
  move(QPoint(90,68));
  auto *label=plot->findChild<QLabel *>(QStringLiteral("plotReadout"));
  check(label && !label->isHidden() && label->text().contains(expected),
        "Missing analysis readout or wrong unit");
  move(QPoint(1,1));
  check(label->isHidden(),"Stale readout outside plot area");
}
void sendPlotWheel(QWidget *plot,QPoint pixels,QPoint angles) {
  const QPoint center=plot->rect().center();
  QWheelEvent event(QPointF(center),QPointF(plot->mapToGlobal(center)),
                    pixels,angles,Qt::NoButton,Qt::NoModifier,
                    Qt::ScrollUpdate,false);
  QCoreApplication::sendEvent(plot,&event);
}
void checkBand(const QVariantList &axes,double start,double stop) {
  check(std::abs(axes[0].toDouble()-start)<1 &&
        std::abs(axes[1].toDouble()-stop)<1,"Painted frequency range is stale");
}
AnalysisContext context(const QString &sha = QStringLiteral("fixture-sha-256"),
                        bool confirmed = true) {
  AnalysisContext result;
  result.activeSource = 0;
  SourceItem source;
  source.revision = QStringLiteral("Fixture Revision A");
  source.sha256 = sha;
  source.mappingDigest = QStringLiteral("physical-mapping-fixture");
  source.channels = {QStringLiteral("Victim A"), QStringLiteral("Aggressor B")};
  source.mappingConfirmed = confirmed;
  result.sources.append(source);
  return result;
}
AsyncWork slowWork(int loops = 90) {
  return [loops](const std::atomic_bool &cancel, std::atomic_int &progress) -> WorkOutcome {
    for (int i = 0; i < loops; ++i) {
      if (cancel.load()) return {S::Cancelled, QStringLiteral("Cancellation observed")};
      progress.store(i * 100 / loops);
      QThread::msleep(3);
    }
    return {S::Valid, QStringLiteral("Fixture-only completion; not a real analysis")};
  };
}
void drain(AsyncScheduler &scheduler) {
  check(pumpUntil([&] { return scheduler.inFlight() == 0; }),
        "Worker did not drain before timeout");
}
// The application actions must stay in the client area even when the
// settings, plot or diagnostic text needs its own scrollbar.
void checkCompactLayout(AnalysisWindow *window) {
  auto *splitter=window->findChild<QSplitter *>(QStringLiteral("analysisWorkspaceSplitter"));
  auto *plot=window->findChild<QScrollArea *>(QStringLiteral("analysisPlotScroll"));
  auto *details=window->findChild<QTabWidget *>(QStringLiteral("analysisDetailsTabs"));
  auto *toggle=window->findChild<QToolButton *>(QStringLiteral("analysisSettingsToggle"));
  auto *settings=window->findChild<QScrollArea *>(window->feature()==Feature::Eye
      ?QStringLiteral("eyeSettingsScroll"):QStringLiteral("analysisSettingsScroll"));
  check(splitter && plot && details && toggle && settings,"Compact analysis workspace missing");
  const auto originalSize=window->size();
  const bool originalSettings=toggle->isChecked();
  toggle->setChecked(true);
  for(const QSize size:{QSize(984,648),QSize(640,480)}) {
    window->resize(size);
    QCoreApplication::processEvents();
    check(window->width()<=size.width() && window->height()<=size.height(),
          "Analysis content prevents small-window resizing");
    const QStringList actions={QStringLiteral("analysisRun"),
      QStringLiteral("analysisCancel"),QStringLiteral("analysisCsv"),
      QStringLiteral("analysisPng"),window->feature()==Feature::Eye
      ?QStringLiteral("eyeAutoPreview"):QStringLiteral("analysisAuto")};
    for(const auto &name:actions) {
      auto *button=window->findChild<QPushButton *>(name);
      check(button && button->isVisibleTo(window) &&
          window->rect().contains(QRect(button->mapTo(window,QPoint(0,0)),button->size())),
          "Analysis action clipped or hidden at compact size");
    }
    check(plot->isVisibleTo(window) && plot->viewport()->width()>100 &&
        plot->viewport()->height()>80,"Plot viewport is not usable at compact size");
    check(settings->isVisibleTo(window) && settings->viewport()->width()>80,
          "Settings viewport unavailable at compact size");
    if(size.width()==984)
      check(plot->verticalScrollBar()->maximum()==0,
            "Default analysis plot must fit in the reference compact client area");
    details->setCurrentIndex(0);
    QCoreApplication::processEvents();
    const QSize plotBefore=plot->viewport()->size();
    const int detailsBefore=details->height();
    details->setCurrentIndex(1);
    QCoreApplication::processEvents();
    auto *guide=window->findChild<QScrollArea *>("analysisGuideScroll");
    check(guide && guide->isVisibleTo(window) &&
          guide->verticalScrollBar()->maximum()>0,
          "Long interpretation must remain scrollable");
    guide->verticalScrollBar()->setValue(guide->verticalScrollBar()->maximum());
    check(plot->viewport()->size()==plotBefore && details->height()==detailsBefore,
          "Interpretation tab must not shrink plot viewport");
    details->setCurrentIndex(0);
    QCoreApplication::processEvents();
    check(plot->viewport()->size()==plotBefore,"Returning to result tab resized plot");
    if(window->feature()==Feature::Eye) {
      auto *tabs=window->findChild<QTabWidget *>(QStringLiteral("eyeManualSettingsTabs"));
      check(tabs && tabs->count()==3,"Eye manual settings must be grouped");
      const QStringList representatives={QStringLiteral("eyeBitRateGbps"),
          QStringLiteral("eyeFftLength"),QStringLiteral("eyeRxMaximumMv")};
      for(int i=0;i<tabs->count();++i) {
        tabs->setCurrentIndex(i);
        auto *field=tabs->widget(i)->findChild<QWidget *>(representatives[i]);
        check(field && field->isVisibleTo(settings->widget()),
              "Eye manual field inaccessible on its settings tab");
        settings->ensureWidgetVisible(field,2,2);
        QCoreApplication::processEvents();
        check(settings->viewport()->rect().intersects(
            QRect(field->mapTo(settings->viewport(),QPoint(0,0)),field->size())),
            "Eye manual field cannot be reached by scrolling");
      }
      tabs->setCurrentIndex(0);
    }
    const int expandedWidth=plot->viewport()->width();
    toggle->setChecked(false);
    QCoreApplication::processEvents();
    check(settings->isHidden() && plot->viewport()->width()>=expandedWidth,
          "Collapsing settings must release plot space");
    toggle->setChecked(true);
    QCoreApplication::processEvents();
  }
  toggle->setChecked(originalSettings);
  window->resize(originalSize);
  QCoreApplication::processEvents();
}
}

int main(int argc, char **argv) {
  qputenv("SPARAMVIEW_EYE_CSV_TIMING","1");
  QApplication app(argc, argv);
  app.setProperty("sparamview.automated",true);
  QCoreApplication::setApplicationVersion(QString::fromUtf8(si::version));
  std::cout << "Analysis GUI platform: " << QGuiApplication::platformName().toStdString() << std::endl;
  try {
  check(QCoreApplication::applicationVersion()==QString::fromUtf8(SI_GUI_TEST_CMAKE_VERSION) &&
        QCoreApplication::applicationVersion()==QString::fromUtf8(si::version),
        "CMake, Core and Application product versions disagree");
  // Offscreen Windows has no usable default system font in some runners.
  // Load the same bundled font used by the actual application.
  const auto captureFont=qEnvironmentVariable("SPARAMVIEW_ANALYSIS_CAPTURE_FONT");
  if(!qEnvironmentVariable("SPARAMVIEW_ANALYSIS_CAPTURE_DIR").isEmpty()) {
    check(!captureFont.isEmpty(),"016 capture font path missing");
    const int id=QFontDatabase::addApplicationFont(captureFont);
    check(id>=0,"016 bundled capture font could not be loaded");
    const auto families=QFontDatabase::applicationFontFamilies(id);
    check(!families.isEmpty(),"016 capture font has no family");
    QFont font(families.front(),9);
    app.setFont(font);
    const QFontMetrics metrics(font);
    check(metrics.inFont(QChar('A')) && metrics.inFont(QChar('0')),
          "016 capture font lacks basic glyphs");
  }
  // Numeric display bounds are independent of the analysis engine and mode.
  using si::gui::detail::PlotBounds;
  {
    PlotBounds negativeDb;negativeDb.include(-80);negativeDb.include(-75);
    check(negativeDb.pad(0.08,false,false,0.05) && negativeDb.low<-80 && negativeDb.high>-75 && negativeDb.high<0,"dB axis incorrectly includes zero");
    PlotBounds tiny; tiny.include(0);tiny.include(1e-8);
    check(tiny.pad(0.08,true,true) && tiny.low==0 && tiny.high>1e-8 && tiny.high<2e-8,"Tiny linear ICN axis flattened by absolute padding");
    PlotBounds zero;zero.include(0);
    check(zero.pad(0.08,true,true) && zero.low==0 && zero.high>0,"Zero-only data axis degenerate");
    PlotBounds deviation;deviation.include(1e-13);
    check(deviation.pad(0.08,true,false,0.05) && deviation.low<0 && deviation.high>=0.05,"ILD residual axis lacks meaningful zero-reference scale");
    PlotBounds invalid;invalid.include(std::numeric_limits<double>::quiet_NaN());
    check(!invalid.pad(0.08),"Nonfinite plot data accepted");
    PlotBounds endpoint,interior,focused;
    interior.include(-0.2);interior.include(0.3);
    endpoint=interior;endpoint.include(23.9259);
    check(si::gui::detail::firstSampleFocus(endpoint,interior,1e6,20e9,true,focused) &&
          focused.low< -0.2 && focused.high>0.3 && focused.high<1,
          "Isolated first-frequency peak flattens detail axis");
    check(!si::gui::detail::firstSampleFocus(endpoint,interior,1e9,20e9,true,focused),
          "Wide low-frequency interval must not be focused away");
    check(!si::gui::detail::firstSampleFocus(interior,interior,1e6,20e9,true,focused),
          "Normal data must retain full autoscaling");
    PlotBounds interiorPeak=interior;interiorPeak.include(22);
    check(!si::gui::detail::firstSampleFocus(endpoint,interiorPeak,1e6,20e9,true,focused),
          "Broad/second peak must remain in displayed bounds");
  }
    QMainWindow main;
    AnalysisWindowManager manager(&main);
    manager.installMenu();
    auto *analysisMenu = main.menuBar()->findChild<QMenu *>(QStringLiteral("channelAnalysisMenu"));
    check(analysisMenu && analysisMenu->actions().size() == 3,
          "Analysis menu must expose exactly ILD, ICN and Eye");
    check(!manager.action(static_cast<Feature>(3)) && !manager.existingWindow(static_cast<Feature>(3)),
          "Archived feature ID 3 must not expose an action or window");
    manager.setEngineAvailable(static_cast<Feature>(3), true);
    check(!manager.action(static_cast<Feature>(3)) && !manager.openWindow(static_cast<Feature>(3)) &&
          !manager.existingWindow(static_cast<Feature>(3)),
          "Archived feature ID 3 must remain inaccessible even after enable request");
    constexpr int releaseFeatureCount = featureCount;
    static_assert(featureCount == 3);
    for (int i = 0; i < releaseFeatureCount; ++i) {
      auto *action = manager.action(static_cast<Feature>(i));
      check(action && !action->isEnabled(), "Unimplemented engine is exposed as ready");
    }

    auto longContext=context();
    longContext.sources[0].revision=QString(180,QLatin1Char('X'));
    longContext.sources[0].channels[0]=QString(120,QLatin1Char('V'));
    auto alternate=longContext.sources[0];
    alternate.revision=QString(180,QLatin1Char('Y'));
    alternate.channels[0]=QString(120,QLatin1Char('W'));
    longContext.sources.append(alternate);
    manager.setContext(longContext);
    AnalysisWindow *windows[featureCount]{};
    const auto checkFeatureWindow = [&](int i) {
      auto feature = static_cast<Feature>(i);
      windows[i] = manager.openWindow(feature);
      check(windows[i] && windows[i]->isWindow() && windows[i]->isVisible(),
            "Analysis must open in a non-modal top-level window");
      check(windows[i]->runButton() && !windows[i]->runButton()->isEnabled(),
            "An unfinished numerical engine must not run");
      check(manager.openWindow(feature) == windows[i], "Duplicate analysis window created");
      QCoreApplication::processEvents();
      if(QGuiApplication::screens().size()==1) {
        const QRect work=windows[i]->screen()->availableGeometry();
        const QSize preferred(std::max(640,qRound(work.width()*.75)),
                              std::max(480,qRound(work.height()*.75)));
        const QSize expected=preferred.boundedTo(QSize(std::max(300,work.width()-40),
                                                      std::max(240,work.height()-80)));
        const auto actual=windows[i]->size();
        // Cocoa may settle the available work area during the first native show;
        // accept only the measured two-logical-pixel vertical rounding delta.
        const int cocoaHeightTolerance =
          QGuiApplication::platformName()==QStringLiteral("cocoa") ? 2 : 0;
        const bool followsWorkArea =
          actual.width()==expected.width() &&
          actual.height()<=expected.height() &&
          actual.height()>=expected.height()-cocoaHeightTolerance &&
          actual.width()<=std::max(300,work.width()-40) &&
          actual.height()<=std::max(240,work.height()-80);
        std::cerr<<"022 ANALYSIS GEOMETRY feature="<<i
          <<" work="<<work.width()<<"x"<<work.height()
          <<" expected="<<expected.width()<<"x"<<expected.height()
          <<" actual="<<actual.width()<<"x"<<actual.height()
          <<" cocoa_height_tolerance="<<cocoaHeightTolerance
          <<" minimum="<<windows[i]->minimumWidth()<<"x"<<windows[i]->minimumHeight()
          <<" hint="<<windows[i]->minimumSizeHint().width()<<"x"<<windows[i]->minimumSizeHint().height()
          <<" frame="<<windows[i]->frameGeometry().width()<<"x"<<windows[i]->frameGeometry().height()<<std::endl;
        check(followsWorkArea,
              "Initial analysis size must follow logical screen work area within the native Cocoa tolerance");
      }
      checkCompactLayout(windows[i]);
      auto *sourceCombo=windows[i]->findChild<QComboBox *>(QStringLiteral("analysisSource"));
      auto *victimCombo=windows[i]->findChild<QComboBox *>(QStringLiteral("analysisVictim"));
      check(sourceCombo && victimCombo,"Source/victim selector missing");
      check(sourceCombo->toolTip()==longContext.sources[0].revision &&
            victimCombo->toolTip()==longContext.sources[0].channels[0],
            "Initial full-name tooltip missing");
      sourceCombo->setCurrentIndex(1);
      check(sourceCombo->toolTip()==alternate.revision &&
            victimCombo->toolTip()==alternate.channels[0],
            "Source change did not refresh full-name tooltip");
      victimCombo->setCurrentIndex(1);
      check(victimCombo->toolTip()==alternate.channels[1],
            "Victim change did not refresh full-name tooltip");
      windows[i]->setContext(AnalysisContext{});
      check(sourceCombo->toolTip().isEmpty() && victimCombo->toolTip().isEmpty(),
            "Cleared context retained stale tooltip");
      windows[i]->setContext(longContext);
      check(sourceCombo->toolTip()==longContext.sources[0].revision &&
            victimCombo->toolTip()==longContext.sources[0].channels[0],
            "Restored context did not refresh full-name tooltip");
      for (int j = 0; j < i; ++j)
        check(windows[i] != windows[j], "Distinct analysis features share a window");
    };
    for (int i = 0; i < releaseFeatureCount; ++i) checkFeatureWindow(i);
    manager.setContext(context());
    // The three release menu actions stay disabled until an engine registers.
    // Only the isolated test manager enables the action to check focus/reuse.
    manager.setEngineAvailable(Feature::Ild, true);
    manager.action(Feature::Ild)->trigger();
    check(manager.existingWindow(Feature::Ild) == windows[0],
          "Repeated Analysis action did not reuse the existing window");
    manager.setEngineAvailable(Feature::Ild, false);

    // The main event loop must remain responsive during a background job.
    bool timerFired = false;
    QTimer::singleShot(20, &main, [&] { timerFired = true; });
    check(windows[0]->startWork(slowWork()), "Test job failed to start");
    check(pumpUntil([&] { return timerFired; }, 1000),
          "A worker blocked the Qt event loop");
    gui03213::measure("fixture_cancel_request_to_drain",[&]{
      windows[0]->cancelButton()->click();
      drain(manager.scheduler());
    });
    check(windows[0]->status() == S::Cancelled,
          "Cancelled job must not publish a VALID result");

    // A completed result is invalidated on context and mapping transitions.
    check(windows[1]->startWork(slowWork(5)), "Short job failed to start");
    drain(manager.scheduler());
    check(windows[1]->status() == S::Valid, "Fixture job completion missing");
    manager.setContext(context(QStringLiteral("different-source-sha")));
    check(windows[1]->status() == S::Stale,
          "Context change must invalidate previously completed results");

    // A result from the older source is never published as the current result.
    check(windows[2]->startWork(slowWork()), "Stale test job did not start");
    manager.setContext(context(QStringLiteral("newer-source-sha")));
    drain(manager.scheduler());
    check(windows[2]->status() == S::Stale, "Older source result was not discarded");

    // Exceptions from worker threads are carried to the GUI without terminate.
    check(windows[1]->startWork([](const std::atomic_bool &,
                                   std::atomic_int &) -> WorkOutcome {
      throw std::runtime_error("synthetic engine failure");
    }), "Exception test job did not start");
    drain(manager.scheduler());
    check(windows[1]->status() == S::Error, "Worker exception status not propagated");
    check(windows[1]->startWork([](const std::atomic_bool &,
                                   std::atomic_int &) -> WorkOutcome {
      throw si::Cancelled();
    }),"Cancelled exception test did not start");
    drain(manager.scheduler());
    check(windows[1]->status()==S::Cancelled,
          "Cooperative cancellation exception reported as ERROR");


    // Deleting a window while its worker is alive must not use a dangling QObject.
    check(windows[0]->startWork(slowWork()), "Close-while-busy job did not start");
    QPointer<AnalysisWindow> closed(windows[0]);
    windows[0]->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
    check(!closed, "Closed window was not deleted");
    drain(manager.scheduler());
    auto *reopened = manager.openWindow(Feature::Ild);
    check(reopened && reopened->isVisible(), "Closed analysis window did not reopen");

    // No silently valid result from unconfirmed mappings.
    manager.setContext(context(QStringLiteral("unknown"), false));
    check(!reopened->startWork(slowWork(1)), "Unconfirmed mapping accepted");
    check(reopened->status() == S::InvalidSource, "Invalid mapping not diagnosed");

    // An old project workspace must remain alive while a cancelled/retired
    // worker can still read its SourceSnapshot, then be removed on drain.
    manager.setContext(context());
    check(reopened->startWork(slowWork()), "Retired workspace fixture did not start");
    auto retired = std::make_shared<QTemporaryDir>();
    check(retired->isValid(), "Temporary project workspace could not be created");
    const QString retiredPath = retired->path();
    manager.retireWorkspace(retired);
    retired.reset();
    check(QDir(retiredPath).exists(), "Workspace removed while analysis worker was running");
    manager.scheduler().cancel(Feature::Ild);
    drain(manager.scheduler());
    check(pumpUntil([&] { return !QDir(retiredPath).exists(); }),
          "Retired workspace was not removed after workers drained");

    manager.setContext(context());
    for (int i = 0; i < releaseFeatureCount; ++i) {
      auto *w = manager.existingWindow(static_cast<Feature>(i));
      check(w && w->isVisible(), "One feature close affected an unrelated window");
    }

    // 012_05 real channel fixture: verified cached Touchstone -> independent ILD
    // numerical worker -> GUI results, without fake completed jobs.
    QTemporaryDir ildDir;
    check(ildDir.isValid(), "ILD fixture temp directory");
    const auto snp=si::pathFromUtf8((ildDir.path()+QStringLiteral("/ild.s2p")).toStdString());
    {
      std::ofstream out(snp);
      out<<std::setprecision(17)<<"# GHz S RI R 50\n";
      for(int i=0;i<=16;++i) {
        const double x=double(i)/16.0;
        const double loss=1.5+2.0*std::sqrt(x)+3.0*x+0.25*x*x;
        const double v=std::pow(10.0,-loss/20.0);
        out<<i<<" 0 0 "<<v<<" 0 "<<v*0.5<<" 0 0 0\n";
      }
    }
    auto cache=si::Cache::open(snp,
      si::pathFromUtf8((ildDir.path()+QStringLiteral("/cache")).toStdString()),
      nullptr,true);
    si::Channel channel;
    channel.id="victim";channel.name="Victim";channel.nearP=0;channel.farP=1;
    AnalysisContext numericContext;
    numericContext.activeSource=0;
    numericContext.protectedPaths={snp};
    SourceItem numericSource;
    numericSource.sha256=QString::fromStdString(cache->meta().sha256);
    numericSource.mappingDigest=QStringLiteral("confirmed-physical-map");
    numericSource.revision=QStringLiteral("ILD fixture revision");
    numericSource.mappingConfirmed=true;
    numericSource.channels={QStringLiteral("Victim")};
    numericSource.channelIds={QStringLiteral("victim")};
    numericContext.sources.append(numericSource);
    bool rejectIldSource=false;
    manager.setIldSourceProvider([cache,channel,&rejectIldSource](int index)
      -> std::optional<IldSourceInput> {
      if(index!=0 || rejectIldSource)return std::nullopt;
      return IldSourceInput{cache,{channel},"ILD fixture revision",
                            cache->meta().sha256,1,1};
    });
    manager.setContext(numericContext);
    auto *ild=manager.openWindow(Feature::Ild);
    check(manager.action(Feature::Ild)->isEnabled(), "ILD menu not enabled");
    check(ild->runButton()->isEnabled(), "Verified ILD Run disabled");
    auto *ildModel=ild->findChild<QComboBox *>(QStringLiteral("ildFitModel"));
    check(ildModel && ildModel->currentIndex()==1,"ILD default must be root-linear");
    auto *ildAuto=ild->findChild<QPushButton *>(QStringLiteral("analysisAuto"));
    check(ildAuto && ildAuto->isEnabled(),"ILD auto action missing");
    gui03213::measure("ild_auto",[&]{ildAuto->click();drain(manager.scheduler());});
    check(ild->status()==S::Valid,"ILD automatic measured-band fit failed");
    const QString autoIldPath=ildDir.filePath(QStringLiteral("ild-auto.csv"));
    check(ild->saveIldCsv(autoIldPath),"ILD auto CSV failed");
    QFile autoIldFile(autoIldPath);
    check(autoIldFile.open(QIODevice::ReadOnly),"ILD auto CSV read");
    const auto autoIldBytes=autoIldFile.readAll();
    check(autoIldBytes.contains("# analysis_mode,AUTO") &&
          autoIldBytes.contains("|stop_hz=16000000000|fit=1|AUTO_ILD"),
          "ILD resolved auto provenance absent");
    capture016(ild,"04_ILD.png");
    check(ildModel->currentIndex()==1 &&
          std::abs(ild->findChild<QDoubleSpinBox *>("ildStopGhz")->value()-16)<1e-8,
          "ILD Auto did not seed fit and measured band");
    gui03213::measure("ild_manual",[&]{ild->runButton()->click();drain(manager.scheduler());});
    check(ild->status()==S::Valid,"Unedited Auto-to-Manual ILD failed");
    auto sameNumericalCsv=[&](const QString &autoPath,const QString &manualPath,
                             const QByteArray &header) {
      QFile a(autoPath),m(manualPath);
      check(a.open(QIODevice::ReadOnly) && m.open(QIODevice::ReadOnly),
            "016 numerical CSV readback failed");
      const auto aa=a.readAll(),mm=m.readAll();
      const auto ai=aa.indexOf(header),mi=mm.indexOf(header);
      check(ai>=0 && mi>=0 && aa.mid(ai)==mm.mid(mi),
            "016 unedited Auto/Manual numerical rows differ");
    };
    const auto manualIldPath=ildDir.filePath(QStringLiteral("ild-auto-replay.csv"));
    check(ild->saveIldCsv(manualIldPath),"ILD replay CSV failed");
    sameNumericalCsv(autoIldPath,manualIldPath,"Frequency_GHz,IL_dB,Fitted_IL_dB,ILD_dB");
    ildModel->setCurrentIndex(2); // fixture is an exact quadratic-root model
    ild->runButton()->click();
    drain(manager.scheduler());
    check(ild->status()==S::Valid, "Real ILD worker did not produce VALID result");
    check(ild->findChild<QWidget *>(QStringLiteral("ildResultGraph"))!=nullptr,
          "Actual ILD graph widget missing");
    checkCompactLayout(ild);
    auto *ildStart=ild->findChild<QDoubleSpinBox *>("ildStartGhz");
    auto *ildStop=ild->findChild<QDoubleSpinBox *>("ildStopGhz");
    auto *ildPlot=ild->findChild<QWidget *>("ildResultGraph");
    check(ildStart && ildStop && ildPlot,"Missing ILD manual scale controls");
    const auto ildFullAxes=paintedAxes(ildPlot,0);
    checkChannelThemes(app,ild,ildPlot,0);
    checkReadout(ildPlot,QStringLiteral("ILD "));
    checkBand(ildFullAxes,0,16e9);
    ildStart->setValue(4);ildStop->setValue(12);
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Valid,"ILD manual band analysis failed");
    const auto ildNarrow=paintedAxes(ildPlot,0);
    checkBand(ildNarrow,4e9,12e9);
    // Independent analytical fixture: loss=1.5+2sqrt(x)+3x+0.25x².
    const double expectedLow=1.5+2*std::sqrt(.25)+3*.25+.25*.25*.25;
    const double expectedHigh=1.5+2*std::sqrt(.75)+3*.75+.25*.75*.75;
    const double padding=std::max(.05,(expectedHigh-expectedLow)*.08);
    check(std::abs(ildNarrow[2].toDouble()-(expectedLow-padding))<1e-7 &&
          std::abs(ildNarrow[3].toDouble()-(expectedHigh+padding))<1e-7,
          "ILD actual painted Y range does not match independent oracle");
    ildStart->setValue(0);ildStop->setValue(30);
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Valid,"ILD original manual settings restore failed");
    check(paintedAxes(ildPlot,0)==ildFullAxes,"ILD full manual axis restore failed");
    const auto fullDrawSamples=ildPlot->property("ildVisibleSampleCount").toULongLong();
    check(fullDrawSamples>4,"ILD full-band draw sample count missing");
    // Pixel-only wheel input (trackpad), followed by ordinary mouse-wheel input.
    sendPlotWheel(ildPlot,QPoint(0,30),QPoint());
    check(pumpUntil([&]{return ildPlot->property("paintedAxes0").toList()!=ildFullAxes;}),
          "ILD pixel-only trackpad input did not zoom");
    const auto ildPixelZoom=paintedAxes(ildPlot,0);
    const double pixelSpan=ildPixelZoom[1].toDouble()-ildPixelZoom[0].toDouble();
    check(std::abs(pixelSpan/16e9-std::pow(.8,.25))<1e-9,
          "ILD trackpad zoom must be fractional, not a full mouse notch");
    sendPlotWheel(ildPlot,QPoint(),QPoint(0,120));
    check(pumpUntil([&]{return ildPlot->property("paintedAxes0").toList()!=ildPixelZoom;}),
          "ILD mouse wheel did not zoom");
    const auto ildWheelZoom=paintedAxes(ildPlot,0);
    check(std::abs((ildWheelZoom[1].toDouble()-ildWheelZoom[0].toDouble())/pixelSpan-.8)<1e-9,
          "ILD conventional one-notch wheel zoom changed");
    const auto zoomDrawSamples=ildPlot->property("ildVisibleSampleCount").toULongLong();
    check(zoomDrawSamples>=2 && zoomDrawSamples<fullDrawSamples,
          "ILD zoom did not restrict draw sample work");
    std::cout << "012_60 ILD full_samples=" << fullDrawSamples
              << " zoom_samples=" << zoomDrawSamples << std::endl;
    ild->runButton()->click();drain(manager.scheduler());
    check(paintedAxes(ildPlot,0)==ildFullAxes,"ILD manual rerun must reset zoom");
    auto *csv=ild->findChild<QPushButton *>(QStringLiteral("analysisCsv"));
    auto *png=ild->findChild<QPushButton *>(QStringLiteral("analysisPng"));
    check(csv && csv->isEnabled() && png && png->isEnabled(),
          "Verified ILD exports not enabled");
    {
      const auto before=si::sha256File(snp);
      const auto path=QString::fromStdString(si::utf8(snp));
      const auto *label=ild->findChild<QLabel *>("analysisStatus");
      check(label!=nullptr,"020 result label missing");
      const auto summary=label->text();
      const auto status=ild->status();
      check(!ild->saveIldCsv(path),"Ild attempted CSV source overwrite");
      check(!saveIldPng(ild,path),"Ild attempted PNG source overwrite");
      check(label->text()==summary && ild->status()==status,"020 export failure mutated accepted analysis");
      check(si::sha256File(snp)==before,"Ild source bytes changed");
      std::cout<<"020 Ild source SHA-256 before/after "<<before<<std::endl;
    }
    const QString csvPath=ildDir.filePath(QStringLiteral("ild-result.csv"));
    const QString pngPath=ildDir.filePath(QStringLiteral("ild-result.png"));
    check(gui03213::measure("ild_csv",[&]{return ild->saveIldCsv(csvPath);}),"Actual ILD CSV file export failed");
    check(gui03213::measure("ild_png",[&]{return saveIldPng(ild,pngPath);}),"Actual ILD PNG file export failed");
    QFile csvFile(csvPath);
    check(csvFile.open(QIODevice::ReadOnly),"ILD CSV cannot be read back");
    const QByteArray csvBytes=csvFile.readAll();
    check(csvBytes.contains("Frequency_GHz,IL_dB,Fitted_IL_dB,ILD_dB") &&
          csvBytes.contains("# source_sha256,") &&
          csvBytes.contains("# fitting_model,"),
          "CSV numerical/provenance columns missing");
    check(csvBytes.count('\n')>=32,"CSV numeric row count suspicious");
    check(csvBytes.contains("# fit_weighting,trapezoidal_bandwidth_cell") &&
          csvBytes.contains("# rms_definition,band_integral_piecewise_linear") &&
          csvBytes.contains("# peak_frequency_hz,") &&
          csvBytes.contains("# requested_stop_hz,30000000000"),
          "ILD export calculation contract incomplete");
    auto normalizedIld=QByteArray(csvBytes).replace("\r\n","\n");
    const QByteArray ildHeader="Frequency_GHz,IL_dB,Fitted_IL_dB,ILD_dB\n";
    const auto ildAt=normalizedIld.indexOf(ildHeader);
    check(ildAt>=0,"ILD CSV header missing");
    const auto ildRows=normalizedIld.mid(ildAt+ildHeader.size()).split('\n');
    check(ildRows.size()==18 && ildRows.back().isEmpty(),"ILD CSV exact row count");
    const auto checkForwardIldRow = [&](int i) {
      const auto fields=ildRows[i].split(',');
      check(fields.size()==4,"ILD CSV column count");
      bool fOk=false,ilOk=false,fitOk=false,resOk=false;
      const double f=fields[0].toDouble(&fOk), il=fields[1].toDouble(&ilOk),
                   fit=fields[2].toDouble(&fitOk), residual=fields[3].toDouble(&resOk);
      const double x=double(i)/16, expected=1.5+2*std::sqrt(x)+3*x+0.25*x*x;
      check(fOk&&ilOk&&fitOk&&resOk&&std::abs(f-i)<1e-9&&
            std::abs(il-expected)<1e-8&&std::abs(fit-expected)<1e-8&&
            std::abs(residual)<1e-8,"ILD CSV independent analytical numeric row");
    };
    for(int i=0;i<=16;++i) checkForwardIldRow(i);
    QImage actualPng(pngPath);
    check(!actualPng.isNull() && actualPng.width()>200 &&
          actualPng.height()>200,"PNG not a usable rendered plot");

    check(actualPng.text("SourceSHA256")==numericSource.sha256 &&
          actualPng.text("FitStartHz").toDouble()==0.0 && actualPng.textKeys().contains("FitStartHz") &&
          actualPng.text("FitStopHz").toDouble()==16e9 &&
          actualPng.textKeys().contains("AnalysisMode") && actualPng.textKeys().contains("ConfigurationReason"),
          "033_11 ILD PNG provenance changed");
    {
      const auto slowPath=ildDir.filePath("ild-slow.png");
      check(gui03213::measure("ild_png_slow",[&]{
        return saveIldPng(ild,slowPath,[](ExportStage stage){
          if(stage==ExportStage::BeforeCommit)QThread::msleep(300);
        });
      }),"033_11 slow export failed");
      check(QImage(slowPath)==actualPng && png->isEnabled(),"033_11 ILD pixels or controls changed");
      auto reached=std::make_shared<std::atomic_bool>(false);
      auto resume=std::make_shared<std::atomic_bool>(false);
      auto terminal=std::make_shared<std::optional<ExportOutcome>>();
      auto barrier=[reached,resume](ExportStage stage) {
        if(stage!=ExportStage::BeforeCommit)return;
        reached->store(true);
        QElapsedTimer limit;limit.start();
        while(!resume->load() && limit.elapsed()<3000)QThread::msleep(2);
      };
      const auto protectedFile=si::pathFromUtf8(slowPath.toUtf8().toStdString());
      const auto before=si::sha256File(protectedFile);
      check(ild->startIldPngExport(slowPath,[terminal](const ExportOutcome &o){*terminal=o;},barrier) &&
            !png->isEnabled() && !ild->startIldPngExport(pngPath,[](const ExportOutcome &){}),
            "033_11 duplicate request guard");
      check(pumpUntil([&]{return reached->load();},15000),"033_11 missing commit barrier");
      const auto previous=manager.context().protectedPaths;
      auto updated=previous;
      updated.push_back(protectedFile);
      manager.setProtectedPaths(updated);
      resume->store(true);
      check(pumpUntil([&]{return terminal->has_value();},15000) && (*terminal)->status==ExportStatus::Cancelled &&
            si::sha256File(protectedFile)==before && png->isEnabled(),"033_11 revoked commit or recovery failed");
      manager.setProtectedPaths(previous);
      check(!saveIldPng(ild,ildDir.filePath("missing/ild.png")) && png->isEnabled(),
            "033_11 open failure or restoration");
    }
    auto *ildStatus=ild->findChild<QLabel *>(QStringLiteral("analysisStatus"));
    check(ildStatus && ildStatus->text().contains("Band RMS") &&
          ildStatus->text().contains("0–16 GHz"),"ILD actual band and RMS definition missing");
    auto *seDirection=ild->findChild<QComboBox *>(QStringLiteral("analysisDirection"));
    check(seDirection,"Single-ended ILD direction missing");
    seDirection->setCurrentIndex(1);
    check(ild->status()==S::Stale && !csv->isEnabled() && !png->isEnabled(),
          "ILD direction change must invalidate outputs");
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Valid,"Single-ended reverse ILD failed");
    const auto reverseName=ildDir.filePath(QStringLiteral("ild-reverse.csv"));
    check(ild->saveIldCsv(reverseName),"Single-ended reverse ILD CSV failed");
    QFile reverseFile(reverseName);
    check(reverseFile.open(QIODevice::ReadOnly),"Single-ended reverse CSV read failed");
    auto reverseBytes=QByteArray(reverseFile.readAll()).replace("\r\n","\n");
    check(reverseBytes.contains("# parameter,\"S12\""),"Single-ended reverse parameter");
    const auto reverseAt=reverseBytes.indexOf(ildHeader);
    check(reverseAt>=0,"Single-ended reverse CSV header");
    auto reverseRows=reverseBytes.mid(reverseAt+ildHeader.size()).split('\n');
    check(reverseRows.size()==18,"Single-ended reverse CSV row count");
    const auto checkReverseIldRow = [&](int i) {
      const auto fields=reverseRows[i].split(',');
      check(fields.size()==4,"Reverse CSV columns");
      bool ok=false,fitOk=false,resOk=false;
      const double x=double(i)/16, expected=1.5+2*std::sqrt(x)+3*x+0.25*x*x+20*std::log10(2.0);
      const double loss=fields[1].toDouble(&ok), fit=fields[2].toDouble(&fitOk),
                   residual=fields[3].toDouble(&resOk);
      check(ok&&fitOk&&resOk&&std::abs(loss-expected)<1e-8&&
            std::abs(fit-expected)<1e-8&&std::abs(residual)<1e-8,"Reverse ILD independent oracle");
    };
    for(int i=0;i<=16;++i) checkReverseIldRow(i);
    // Invalid unmeasured band must not publish or export previous data.
    check(ildStart&&ildStop,"ILD range controls missing");
    ildStart->setValue(20);ildStop->setValue(30);
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Error && !csv->isEnabled() && !png->isEnabled() &&
          !ild->saveIldCsv(ildDir.filePath("unmeasured-ild.csv")) &&
          !saveIldPng(ild,ildDir.filePath("unmeasured-ild.png")),"Unmeasured ILD band exported");
    ildStart->setValue(0);seDirection->setCurrentIndex(0);
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Valid,"ILD did not recover after invalid band");
    // No UI selection change: provider failure alone must retire a valid result.
    rejectIldSource=true;
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::InvalidSource && !csv->isEnabled() && !png->isEnabled() &&
          !ild->saveIldCsv(ildDir.filePath("021-invalid-source.csv")) &&
          !saveIldPng(ild,ildDir.filePath("021-invalid-source.png")),
          "021 invalid provider retained a previous successful result");
    rejectIldSource=false;
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Valid,"021 valid source did not recover");
    numericContext.sources[0].sha256=QStringLiteral("stale-sha");
    manager.setContext(numericContext);
    check(ild->status()==S::Stale,"Context replacement failed to mark ILD STALE");
    check(!csv->isEnabled() && !png->isEnabled(),"Stale ILD allowed export");
    check(!ild->saveIldCsv(ildDir.filePath(QStringLiteral("stale.csv"))) &&
          !saveIldPng(ild,ildDir.filePath(QStringLiteral("stale.png"))),
          "STALE result was exported as current");
    // Reproduce a narrow low-frequency endpoint peak without customer data.
    const auto endpointPath=si::pathFromUtf8(ildDir.filePath("endpoint.s2p").toStdString());
    {
      std::ofstream out(endpointPath);
      out<<std::setprecision(17)<<"# GHz S RI R 50\n";
      for(int i=0;i<=1000;++i) {
        const double f=i==0?1e-6:i*0.02;
        const double loss=i==0?25.5:1.5+0.5*std::sqrt(f/20)+f/20;
        const double v=std::pow(10.,-loss/20.);
        out<<f<<" 0 0 "<<v<<" 0 "<<v<<" 0 0 0\n";
      }
    }
    auto endpointCache=si::Cache::open(endpointPath,
      si::pathFromUtf8(ildDir.filePath("endpoint-cache").toStdString()),nullptr,true);
    numericContext.sources[0].sha256=QString::fromStdString(endpointCache->meta().sha256);
    manager.setIldSourceProvider([endpointCache,channel](int index)->std::optional<IldSourceInput>{
      if(index!=0)return std::nullopt;
      return IldSourceInput{endpointCache,{channel},"ILD fixture revision",
                            endpointCache->meta().sha256,1,1};
    });
    manager.setContext(numericContext);
    ildModel->setCurrentIndex(1);
    ildStart->setValue(0);ildStop->setValue(30);
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Valid,"Manual isolated-endpoint ILD analysis failed");
    auto *detailY=ild->findChild<QCheckBox *>("ildDetailYRange");
    check(detailY && !detailY->isChecked(),"ILD full range must be default on every OS");
    const auto endpointFull=paintedAxes(ildPlot,0);
    check(endpointFull[3].toDouble()>25.5,"Full range excluded endpoint");
    const auto fullCsv=ildDir.filePath("endpoint-full.csv");
    check(ild->saveIldCsv(fullCsv),"Endpoint full CSV failed");
    detailY->setChecked(true);
    const auto endpointDetail=paintedAxes(ildPlot,0);
    check(endpointDetail[3].toDouble()<5,"Detail range did not focus isolated endpoint");
    const auto detailCsv=ildDir.filePath("endpoint-detail.csv");
    check(ild->saveIldCsv(detailCsv),"Endpoint detail CSV failed");
    QFile detailFile(detailCsv),fullFile(fullCsv);
    check(detailFile.open(QIODevice::ReadOnly) && fullFile.open(QIODevice::ReadOnly) &&
          detailFile.readAll()==fullFile.readAll(),"Plot focus changed numerical CSV");
    detailY->setChecked(false);
    check(paintedAxes(ildPlot,0)==endpointFull,"Full Y toggle did not restore range");
    ildStart->setValue(.02);
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Valid,"Manual endpoint exclusion band failed");
    const auto endpointNarrow=paintedAxes(ildPlot,0);
    checkBand(endpointNarrow,20e6,20e9);
    check(endpointNarrow[3].toDouble()<5,"Manual Y range retained prior endpoint");
    ildStart->setValue(0);
    ild->runButton()->click();drain(manager.scheduler());
    check(ild->status()==S::Valid && paintedAxes(ildPlot,0)==endpointFull,
          "Manual endpoint full-band restore failed");
    // 012_06: real 4-port Touchstone, two mapped channels, separate NEXT/FEXT
    // paths -> generic NRZ ICN worker -> GUI -> CSV/PNG -> stale protection.
    const auto icnPath=si::pathFromUtf8(
      (ildDir.path()+QStringLiteral("/icn.s4p")).toStdString());
    {
      std::ofstream out(icnPath);
      out<<std::setprecision(17)<<"# GHz S RI R 50\n";
      for(int f=0;f<=8;++f) {
        out<<f;
        for(int responsePort=0;responsePort<4;++responsePort)
          for(int sourcePort=0;sourcePort<4;++sourcePort) {
            double value=0;
            if(responsePort==0 && sourcePort==2) value=0.04;
            if(responsePort==1 && sourcePort==2) value=0.08;
            if(responsePort==1 && sourcePort==3) value=0.12;
            if(responsePort==0 && sourcePort==3) value=0.16;
            if(sourcePort/2==responsePort/2 && sourcePort!=responsePort)
              value=sourcePort<2?0.85:0.425; // two distinct mapped THRU gains
            out<<" "<<value<<" 0";
          }
        out<<"\n";
      }
    }
    auto icnCache=si::Cache::open(icnPath,
       si::pathFromUtf8((ildDir.path()+QStringLiteral("/icn-cache")).toStdString()),
       nullptr,true);
    si::Channel icnVictim;
    icnVictim.id="victim";icnVictim.name="Victim";icnVictim.nearP=0;icnVictim.farP=1;
    si::Channel icnAggressor;
    icnAggressor.id="aggressor";icnAggressor.name="Aggressor";
    icnAggressor.nearP=2;icnAggressor.farP=3;
    AnalysisContext icnContext;
    icnContext.activeSource=0;
    icnContext.protectedPaths={icnPath,snp};
    SourceItem icnSource;
    icnSource.revision=QStringLiteral("ICN s4p fixture");
    icnSource.sha256=QString::fromStdString(icnCache->meta().sha256);
    icnSource.mappingDigest=QStringLiteral("icn-physical-map");
    icnSource.mappingConfirmed=true;
    icnSource.channels={QStringLiteral("Victim"),QStringLiteral("Aggressor")};
    icnSource.channelIds={QStringLiteral("victim"),QStringLiteral("aggressor")};
    icnContext.sources.append(icnSource);
    manager.setIcnSourceProvider([icnCache,icnVictim,icnAggressor](int idx)
        ->std::optional<IldSourceInput> {
      if(idx!=0) return std::nullopt;
      return IldSourceInput{icnCache,{icnVictim,icnAggressor},
         "ICN s4p fixture",icnCache->meta().sha256,1,1};
    });
    manager.setContext(icnContext);
    auto *icn=manager.openWindow(Feature::Icn);
    check(manager.action(Feature::Icn)->isEnabled() && icn->runButton()->isEnabled(),
          "ICN menu/run unavailable with verified source provider");
    auto *items=icn->findChild<QListWidget *>(QStringLiteral("icnAggressorList"));
    check(items && items->count()==2,"Expected NEXT and FEXT aggressor choices");
    auto *icnAuto=icn->findChild<QPushButton *>(QStringLiteral("analysisAuto"));
    check(icnAuto && icnAuto->isEnabled(),"ICN auto action missing");
    gui03213::measure("icn_auto",[&]{icnAuto->click();drain(manager.scheduler());});
    check(icn->status()==S::Valid || icn->status()==S::Warning,"ICN automatic mapped paths failed");
    const QString autoIcnPath=ildDir.filePath(QStringLiteral("icn-auto.csv"));
    check(icn->saveIcnCsv(autoIcnPath),"ICN auto CSV failed");
    QFile autoIcnFile(autoIcnPath);
    check(autoIcnFile.open(QIODevice::ReadOnly),"ICN auto CSV read");
    const auto autoIcnBytes=autoIcnFile.readAll();
    check(autoIcnBytes.contains("# analysis_mode,AUTO") &&
          autoIcnBytes.contains("|stop_hz=8000000000|baud=4500000000|") &&
          autoIcnBytes.contains("|rss=1|path_hex=616767726573736f72:NEXT|path_hex=616767726573736f72:FEXT|AUTO_ICN"),
          "ICN resolved auto provenance absent");
    capture016(icn,"05_ICN.png");
    check(items->item(0)->checkState()==Qt::Checked &&
          items->item(1)->checkState()==Qt::Checked,
          "ICN Auto did not seed selected NEXT/FEXT paths");
    auto *rss=icn->findChild<QCheckBox *>(QStringLiteral("icnIndependentAssumption"));
    check(rss && rss->isChecked() && rss->text().contains("assumed"),"Default exploratory RSS assumption must be visible");
    gui03213::measure("icn_manual",[&]{icn->runButton()->click();drain(manager.scheduler());});
    check(icn->status()==S::Valid || icn->status()==S::Warning,"Default multi-path ICN failed");
    const auto manualIcnPath=ildDir.filePath(QStringLiteral("icn-auto-replay.csv"));
    check(icn->saveIcnCsv(manualIcnPath),"ICN replay CSV failed");
    sameNumericalCsv(autoIcnPath,manualIcnPath,"Frequency_GHz,NEXT_Power_dB,FEXT_Power_dB,");
    // The subsequent independent directional oracle deliberately uses the
    // original explicit 4 GBd, 800 mVpp, 30 ps, 10 GHz RX, 0..30 GHz request.
    // Do not accidentally test that oracle with the newly seeded Auto values.
    auto *manualRate=icn->findChild<QDoubleSpinBox *>("icnSymbolRate");
    auto *manualVpp=icn->findChild<QDoubleSpinBox *>("icnTxVpp");
    auto *manualRise=icn->findChild<QDoubleSpinBox *>("icnRiseTime");
    auto *manualRx=icn->findChild<QDoubleSpinBox *>("icnRxBandwidth");
    auto *manualStart=icn->findChild<QDoubleSpinBox *>("icnStartGhz");
    auto *manualStop=icn->findChild<QDoubleSpinBox *>("icnStopGhz");
    check(manualRate && manualVpp && manualRise && manualRx &&
          manualStart && manualStop,"ICN manual oracle controls missing");
    check(manualRate->value()==4.5 && manualVpp->value()==400 &&
          manualRise->value()==30 && manualRx->value()==8 &&
          manualStart->value()==0 && manualStop->value()==8,
          "ICN Auto did not populate resolved electrical and band settings");
    manualRate->setValue(4);manualVpp->setValue(800);
    manualRise->setValue(30);manualRx->setValue(10);
    manualStart->setValue(0);manualStop->setValue(30);
    rss->setChecked(false);
    icn->runButton()->click();
    check(icn->status()==S::NotEvaluated,"Disabling RSS must still block multiple paths");
    rss->setChecked(true);
    auto *scroll=icn->findChild<QScrollArea *>(QStringLiteral("analysisPageScroll"));
    auto *toggle=icn->findChild<QToolButton *>(QStringLiteral("analysisSettingsToggle"));
    check(scroll && toggle,"Scrollable/collapsible analysis layout missing");
    icn->resize(640,480);QCoreApplication::processEvents();
    check(icn->height()<=480 && icn->width()<=640,"ICN small-window size constrained by contents");
    toggle->setChecked(false);QCoreApplication::processEvents();
    check(icn->findChild<QScrollArea *>(QStringLiteral("analysisSettingsScroll"))->isHidden(),"Collapse settings failed");
    toggle->setChecked(true);
    auto *icnView=icn->findChild<QComboBox *>(QStringLiteral("icnPlotView"));
    check(icnView && icnView->currentIndex()==3,"Default compact cumulative plot missing");
    icnView->setCurrentIndex(0);
    icnView->setCurrentIndex(3);
    icn->runButton()->click();
    drain(manager.scheduler());
    check(icn->status()==S::Valid || icn->status()==S::Warning,
          "Real ICN did not produce qualified result");
    check(icn->findChild<QWidget *>(QStringLiteral("icnResultGraph"))!=nullptr,
          "Actual ICN result graph missing");
    checkCompactLayout(icn);
    auto *icnStart=icn->findChild<QDoubleSpinBox *>("icnStartGhz");
    auto *icnStop=icn->findChild<QDoubleSpinBox *>("icnStopGhz");
    auto *icnPlot=icn->findChild<QWidget *>("icnResultGraph");
    check(icnStart && icnStop && icnPlot,"Missing ICN manual scale controls");
    const auto icnFull=paintedAxes(icnPlot,2);
    checkChannelThemes(app,icn,icnPlot,2);
    checkReadout(icnPlot,QStringLiteral("RMS "));
    checkBand(icnFull,0,8e9);
    icnStart->setValue(1);icnStop->setValue(4);
    icn->runButton()->click();drain(manager.scheduler());
    check(icn->status()==S::Valid || icn->status()==S::Warning,"ICN manual band analysis failed");
    const auto icnNarrow=paintedAxes(icnPlot,2);
    checkBand(icnNarrow,1e9,4e9);
    check(icnNarrow[2].toDouble()==0 && icnNarrow[3].toDouble()<icnFull[3].toDouble(),
          "ICN cumulative RMS Y range did not decrease with narrower band");
    icnStart->setValue(0);icnStop->setValue(30);
    icn->runButton()->click();drain(manager.scheduler());
    check(icn->status()==S::Valid || icn->status()==S::Warning,"ICN original manual settings restore failed");
    check(paintedAxes(icnPlot,2)==icnFull,"ICN full manual axes restore failed");
    auto *icnCsv=icn->findChild<QPushButton *>(QStringLiteral("analysisCsv"));
    auto *icnPng=icn->findChild<QPushButton *>(QStringLiteral("analysisPng"));
    check(icnCsv && icnCsv->isEnabled() && icnPng && icnPng->isEnabled(),
          "ICN CSV/PNG exports unavailable");
    {
      const auto before=si::sha256File(icnPath);
      const auto path=QString::fromStdString(si::utf8(icnPath));
      const auto *label=icn->findChild<QLabel *>("analysisStatus");
      check(label!=nullptr,"020 result label missing");
      const auto summary=label->text();
      const auto status=icn->status();
      check(!icn->saveIcnCsv(path),"Icn attempted CSV source overwrite");
      check(!icn->saveIcnPng(path),"Icn attempted PNG source overwrite");
      check(label->text()==summary && icn->status()==status,"020 export failure mutated accepted analysis");
      check(si::sha256File(icnPath)==before,"Icn source bytes changed");
      std::cout<<"020 Icn source SHA-256 before/after "<<before<<std::endl;
    }
    {
      const auto before=si::sha256File(snp);
      const auto path=QString::fromStdString(si::utf8(snp));
      check(!icn->saveIcnCsv(path) && !icn->saveIcnPng(path),
            "ICN attempted non-active source overwrite");
      check(si::sha256File(snp)==before,"Non-active source bytes changed");
    }
    const QString icnCsvPath=ildDir.filePath(QStringLiteral("icn-result.csv"));
    const QString icnPngPath=ildDir.filePath(QStringLiteral("icn-result.png"));
    check(gui03213::measure("icn_csv",[&]{return icn->saveIcnCsv(icnCsvPath);}) && gui03213::measure("icn_png",[&]{return icn->saveIcnPng(icnPngPath);}),
          "Real ICN file export failed");
    QFile output(icnCsvPath);
    check(output.open(QIODevice::ReadOnly),"ICN CSV readback failed");
    const QByteArray content=output.readAll();
    check(content.contains("# total_rms_mV,") &&
          content.contains("# path_0_type,NEXT") &&
          content.contains("# path_1_type,FEXT") &&
          content.contains("Total_Cumulative_RMS_mV") &&
          content.count('\n')>=25,"ICN CSV columns or provenances missing");
    check(content.contains("# correlation_assumption,independent_path_rss") &&
          content.contains("# symbol_rate_baud,4000000000") &&
          content.contains("# requested_stop_hz,30000000000") &&
          content.contains("# actual_stop_hz,8000000000") &&
          content.contains("# band_limited,true"),"ICN reproducibility metadata missing");
    auto verifyIcnRows=[&](QByteArray bytes,double next,double fext) {
      bytes.replace("\r\n","\n");
      const auto offset=bytes.indexOf("Frequency_GHz,NEXT_Power_dB");
      check(offset>=0,"ICN numeric CSV header");
      const auto rows=bytes.mid(offset).split('\n');
      check(rows.size()==11 && rows.back().isEmpty(),"ICN exact CSV row count");
      double integral=0;
      const double pi=std::acos(-1.);
      const auto psd=[&](double f) {
        const double x=pi*f/4e9;
        const double sinc=f==0?1:std::sin(x)/x;
        const double edge=2*pi*f*30e-12/2.5631031310892007;
        return .32/4e9*sinc*sinc*std::exp(-edge*edge)/(1+std::pow(f/10e9,2));
      };
      for(int i=0;i<=8;++i) {
        const auto fields=rows[i+1].split(',');
        check(fields.size()==12,"ICN CSV numeric columns");
        double v[12]{};
        for(int k=0;k<12;++k) {bool ok=false;v[k]=fields[k].toDouble(&ok);
          check(ok&&std::isfinite(v[k]),"ICN finite CSV value");}
        const double f=i*1e9;
        const double density=psd(f);
        if(i) {
          constexpr int n=4096;
          const double lo=f-1e9,step=1e9/n;
          double sum=psd(lo)+density;
          for(int j=1;j<n;++j) sum+=(j%2?4:2)*psd(lo+j*step);
          integral+=sum*step/3;
        }
        check(std::abs(v[0]-i)<1e-10 &&
          std::abs(v[1]-20*std::log10(next))<1e-9 &&
          std::abs(v[2]-20*std::log10(fext))<1e-9 &&
          std::abs(v[3]-density*next*next)<1e-22 &&
          std::abs(v[4]-density*fext*fext)<1e-22 &&
          std::abs(v[5]-1000*next*std::sqrt(integral))<1e-8 &&
          std::abs(v[6]-1000*fext*std::sqrt(integral))<1e-8 &&
          std::abs(v[7]-1000*std::hypot(next,fext)*std::sqrt(integral))<1e-8 &&
          std::abs(v[8]-v[3])<1e-22 && std::abs(v[9]-v[5])<1e-8 &&
          std::abs(v[10]-v[4])<1e-22 && std::abs(v[11]-v[6])<1e-8,
          "ICN independent directional CSV oracle");
      }
    };
    check(content.contains("# victim_id,\"victim\"") && content.contains("# direction,\"forward\""),"ICN forward provenance");
    verifyIcnRows(content,.04,.08);
    auto *icnDir=icn->findChild<QComboBox *>(QStringLiteral("analysisDirection"));
    check(icnDir,"ICN direction control missing");
    icnDir->setCurrentIndex(1);
    check(icn->status()==S::Stale && !icnCsv->isEnabled() && !icnPng->isEnabled(),"ICN direction invalidation");
    icn->runButton()->click();drain(manager.scheduler());
    check(icn->status()==S::Warning,"ICN reverse band warning");
    const auto revPath=ildDir.filePath(QStringLiteral("icn-reverse.csv"));
    check(icn->saveIcnCsv(revPath),"ICN reverse export");
    QFile icnRev(revPath);check(icnRev.open(QIODevice::ReadOnly),"ICN reverse readback");
    const auto revContent=icnRev.readAll();
    check(revContent.contains("# direction,\"reverse\""),"ICN reverse provenance");
    verifyIcnRows(revContent,.12,.16);
    auto *icnVpp=icn->findChild<QDoubleSpinBox *>(QStringLiteral("icnTxVpp"));
    check(icnVpp,"ICN Vpp control missing");
    icnVpp->setValue(0);icn->runButton()->click();drain(manager.scheduler());
    check(icn->status()==S::Error && !icnCsv->isEnabled() && !icnPng->isEnabled() &&
          !icn->saveIcnCsv(ildDir.filePath("invalid-icn.csv")),"Invalid ICN Vpp exported");
    icnVpp->setValue(800);icnDir->setCurrentIndex(0);
    icn->runButton()->click();drain(manager.scheduler());
    check(icn->status()==S::Warning,"ICN recovery failed");
    QImage icnImage(icnPngPath);
    check(!icnImage.isNull() && icnImage.width()>200 && icnImage.height()>200,
          "ICN PNG not an actual rendered plot");
    // Stale metadata and path selection must prevent all exports.
    icnContext.sources[0].sha256=QStringLiteral("changed-icn-sha");
    manager.setContext(icnContext);
    check(icn->status()==S::Stale && !icnCsv->isEnabled() && !icnPng->isEnabled(),
          "Stale ICN result remained exportable");
    check(!icn->saveIcnCsv(ildDir.filePath(QStringLiteral("stale-icn.csv"))) &&
          !icn->saveIcnPng(ildDir.filePath(QStringLiteral("stale-icn.png"))),
          "Stale ICN export was accepted");

    // 012_08: real SHA-qualified s2p -> SourceSnapshot -> phase-preserving
    // single-ended Eye worker -> graphs + CSV/PNG; no fabricated PHY voltage.
    numericContext.sources[0].sha256=QString::fromStdString(cache->meta().sha256);
    manager.setEyeSourceProvider([cache,channel](int index)
      -> std::optional<IldSourceInput> {
      if(index!=0)return std::nullopt;
      return IldSourceInput{cache,{channel},"ILD fixture revision",
                            cache->meta().sha256,1,1};
    });
    manager.setContext(numericContext);
    auto *eyeAnalysisWindow=manager.openWindow(Feature::Eye);
    check(manager.action(Feature::Eye)->isEnabled() &&
          eyeAnalysisWindow->runButton()->isEnabled(),"Verified Eye action unavailable");
    auto *profile=eyeAnalysisWindow->findChild<QComboBox *>(QStringLiteral("eyeProfile"));
    auto *mode=eyeAnalysisWindow->findChild<QComboBox *>(QStringLiteral("eyeMode"));
    auto *baud=eyeAnalysisWindow->findChild<QDoubleSpinBox *>(QStringLiteral("eyeBitRateGbps"));
    auto *reference=eyeAnalysisWindow->findChild<QDoubleSpinBox *>(QStringLiteral("eyeReferenceGhz"));
    auto *analysisStopFrequencyControl=eyeAnalysisWindow->findChild<QDoubleSpinBox *>(QStringLiteral("analysisStopFrequency"));
    // Common stop-frequency spin gets an explicit ID in 012_08.
    if(!analysisStopFrequencyControl)analysisStopFrequencyControl=eyeAnalysisWindow->findChild<QDoubleSpinBox *>(QStringLiteral("eyeAnalysisCapGhz"));
    check(!profile && mode && baud && reference && analysisStopFrequencyControl,
          "Eye profile must be removed; explicit controls must remain");
    eyeAnalysisWindow->runButton()->click();
    check(eyeAnalysisWindow->status()==S::NotEvaluated,
          "Manual without electrical inputs must fail closed");
    auto *preview=eyeAnalysisWindow->findChild<QPushButton *>(QStringLiteral("eyeAutoPreview"));
    check(preview && preview->isEnabled(),"Auto Preview unavailable");
    gui03213::measure("eye_auto",[&]{preview->click();drain(manager.scheduler());});
    check(eyeAnalysisWindow->status()==S::Warning,"Auto Preview did not simulate verified DC source");
    const auto previewCsv=ildDir.filePath(QStringLiteral("auto-preview-eye.csv"));
    check(saveEyeCsv(eyeAnalysisWindow,previewCsv),"Auto Preview CSV failed");
    QFile previewData(previewCsv);
    check(previewData.open(QIODevice::ReadOnly),"Auto Eye CSV read");
    const auto previewBytes=previewData.readAll();
    check(previewBytes.contains("# input_mode,AUTO_PREVIEW_ASSUMED") &&
          previewBytes.contains("|rate_hz=4500000000|reference_hz=2250000000|cap_hz=10000000000|") &&
          previewBytes.contains("|AUTO_PREVIEW_ASSUMED_MATCHED_400mVpp"),
          "Resolved Auto Eye provenance or assumptions missing");
    auto *captureView=eyeAnalysisWindow->findChild<QComboBox *>("eyePlotView");
    check(captureView,"Eye capture view missing");
    const int previousView=captureView->currentIndex();
    captureView->setCurrentIndex(3);
    capture016(eyeAnalysisWindow,"06_Eye_Multi_View.png");
    if(!qEnvironmentVariable("SPARAMVIEW_ANALYSIS_CAPTURE_DIR").isEmpty())
      check(saveEyePng(eyeAnalysisWindow,QDir(qEnvironmentVariable("SPARAMVIEW_ANALYSIS_CAPTURE_DIR")).filePath("07_Eye_Multi_Plot.png")),
            "016 actual combined Eye PNG failed");
    captureView->setCurrentIndex(previousView);
    check(mode->currentIndex()==1 && baud->value()>0 &&
          std::abs(reference->value()-baud->value()/2)<1e-8,
          "Eye Auto Preview did not seed manual signal fields");
    check(eyeAnalysisWindow->findChild<QLineEdit *>("eyeTxLowMv")->text().toDouble()==-200 &&
          eyeAnalysisWindow->findChild<QLineEdit *>("eyeTxHighMv")->text().toDouble()==200,
          "Eye Auto Preview did not seed manual electrical fields");
    gui03213::measure("eye_manual",[&]{eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());});
    check(eyeAnalysisWindow->status()==S::Warning,"Unedited Auto-to-Manual Eye failed");
    const auto manualEyePath=ildDir.filePath(QStringLiteral("eye-auto-replay.csv"));
    check(saveEyeCsv(eyeAnalysisWindow,manualEyePath),"Eye replay CSV failed");
    sameNumericalCsv(previewCsv,manualEyePath,"Time_ps,TX_mV,RX_mV,Impulse_Unit,Unit_Pulse");
    mode->setCurrentIndex(1);
    baud->setValue(4.5);
    check(std::abs(reference->value()-2.25)<1e-9,
          "Reference was not coupled to bit rate");
    reference->setValue(1.5);
    check(std::abs(baud->value()-3.0)<1e-9,
          "Changing NRZ reference did not update bit rate");
    baud->setValue(4.5);
    analysisStopFrequencyControl->setValue(10);
    const QStringList electricalNames={
      QStringLiteral("eyeTxLowMv"),QStringLiteral("eyeTxHighMv"),
      QStringLiteral("eyeTxSourceOhm"),QStringLiteral("eyeRxTerminationOhm"),
      QStringLiteral("eyeRxThresholdMv"),QStringLiteral("eyeRxMinimumMv"),
      QStringLiteral("eyeRxMaximumMv")};
    const QStringList electricalValues={
      QStringLiteral("0"),QStringLiteral("400"),
      QStringLiteral("50"),QStringLiteral("50"),
      QStringLiteral("180"),QStringLiteral("-500"),
      QStringLiteral("1000")};
    for(int i=0;i<electricalNames.size();++i) {
      auto *field=eyeAnalysisWindow->findChild<QLineEdit *>(electricalNames[i]);
      check(field!=nullptr,"Missing Eye electrical field");
      field->setText(electricalValues[i]);
    }
    // Wrong termination must not be converted silently into an Eye result.
    auto *rxTerm=eyeAnalysisWindow->findChild<QLineEdit *>(QStringLiteral("eyeRxTerminationOhm"));
    rxTerm->setText(QStringLiteral("60"));
    eyeAnalysisWindow->runButton()->click();
    drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Error && !saveEyeCsv(eyeAnalysisWindow,
        ildDir.filePath(QStringLiteral("bad-eye.csv"))),
        "Mismatched impedance produced a usable simulated Eye");
    rxTerm->setText(QStringLiteral("50"));
    eyeAnalysisWindow->runButton()->click();
    drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning,
          "Real single-ended s2p Eye must produce SIMULATED_ONLY WARNING");
    auto *eyeGraph=eyeAnalysisWindow->findChild<QWidget *>(QStringLiteral("eyeResultGraph"));
    auto *metrics=eyeAnalysisWindow->findChild<QLabel *>(QStringLiteral("eyeMetrics"));
    check(eyeGraph && metrics &&
          metrics->text().contains(QStringLiteral("Height")) &&
          metrics->text().contains(QStringLiteral("Width")) &&
          metrics->text().contains(QStringLiteral("Not Measured")),
          "Eye numerical display and caution missing");
    check(metrics->text().contains(QStringLiteral("sub-sample Fourier")) &&
          metrics->text().contains(QStringLiteral("Frequency cap: Brick-wall")) &&
          metrics->text().contains(QStringLiteral("statistical BER not evaluated")) &&
          !metrics->text().contains(QStringLiteral("Width grid")) &&
          (metrics->text().contains(QStringLiteral("Phase interpolation: Phase-aware")) ||
           metrics->text().contains(QStringLiteral("Phase interpolation: Complex-linear"))),
          "031_03 Eye diagnostics missing or stale");
    const QString englishEyeMetrics=metrics->text();
    eyeAnalysisWindow->refreshLanguage(QStringLiteral("ko"));
    check(metrics->text().contains(QStringLiteral("위상 보간:")) &&
          metrics->text().contains(QStringLiteral("통계적 BER 미평가")),
          "031_03 Korean Eye diagnostics not refreshed");
    eyeAnalysisWindow->refreshLanguage(QStringLiteral("ja"));
    check(metrics->text().contains(QStringLiteral("位相補間：")) &&
          metrics->text().contains(QStringLiteral("統計的 BER は未評価")),
          "031_03 Japanese Eye diagnostics not refreshed");
    eyeAnalysisWindow->refreshLanguage(QStringLiteral("en"));
    check(metrics->text()==englishEyeMetrics,"031_03 Eye language round trip changed result");
    checkCompactLayout(eyeAnalysisWindow);
    auto *eyeView=eyeAnalysisWindow->findChild<QComboBox *>("eyePlotView");
    auto *txHigh=eyeAnalysisWindow->findChild<QLineEdit *>("eyeTxHighMv");
    check(eyeView && txHigh,"Missing Eye manual scale controls");
    eyeView->setCurrentIndex(1);
    const auto eyeFull=paintedAxes(eyeGraph,1);
    baud->setValue(3.0);txHigh->setText("800");
    eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning,"Eye manual rate/voltage analysis failed");
    const auto eyeChanged=paintedAxes(eyeGraph,1);
    check(eyeChanged[3].toDouble()>eyeFull[3].toDouble() &&
          eyeChanged[3].toDouble()>=800,"Eye actual Y range did not reflect TX voltage change");
    baud->setValue(4.5);txHigh->setText("400");
    eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning,"Eye original manual settings restore failed");
    check(paintedAxes(eyeGraph,1)==eyeFull,"Eye manual axes restore failed");
    eyeView->setCurrentIndex(0);
    const auto eyeOverlayAxes=paintedAxes(eyeGraph,0);
    checkEyeRasters();
    {
      using namespace sparamview::theme;
      const auto original=ThemeManager::current();
      const auto palette=app.palette();
      const auto sheet=app.styleSheet();
      const auto summary=metrics->text();
      for(auto base:std::array<std::optional<Id>,6>{Id::Graphite,Id::Navy,std::nullopt,Id::Forest,Id::Light,original}) {
        const auto colors=plot_test::applyCase(app,base);
        check(eyeGraph->grab().toImage().pixelColor(0,0)==colors.canvas &&
              paintedAxes(eyeGraph,0)==eyeOverlayAxes && metrics->text()==summary,
              "Eye static layer theme or metrics mismatch");
      }
      app.setStyleSheet(sheet);
      app.setPalette(palette);
      QCoreApplication::processEvents();
    }
    checkReadout(eyeGraph,QStringLiteral("Vth "));
    auto staticRenders=[&]{return eyeGraph->property("eyeStaticRenderCount").toULongLong();};
    auto paintCount=[&]{return eyeGraph->property("eyePaintCount").toULongLong();};
    const auto initialRenderCount=staticRenders();
    check(initialRenderCount>0,"Eye backing layer was not built");
    QElapsedTimer cursorTiming;cursorTiming.start();
    for(int i=0;i<30;++i) {
      const QPoint local(80+i*3,80);
      const auto previousPaint=paintCount();
      QMouseEvent move(QEvent::MouseMove,QPointF(local),
          QPointF(eyeGraph->mapToGlobal(local)),Qt::NoButton,Qt::NoButton,Qt::NoModifier);
      QCoreApplication::sendEvent(eyeGraph,&move);
      check(pumpUntil([&]{return paintCount()>previousPaint;}),
            "Eye cursor move did not paint");
    }
    check(staticRenders()==initialRenderCount,
          "Eye cursor-only updates rebuilt the static waveform layer");
    check(paintedAxes(eyeGraph,0)==eyeOverlayAxes,"Eye cursor move changed axes");
    std::cout << "012_60 Eye cursor paints=30 static_rebuilds=0 elapsed_ms="
              << cursorTiming.elapsed() << std::endl;
    sendPlotWheel(eyeGraph,QPoint(0,30),QPoint());
    check(pumpUntil([&]{return staticRenders()>initialRenderCount;}),
          "Eye trackpad zoom did not rebuild backing layer");
    const auto eyeZoom=paintedAxes(eyeGraph,0);
    check(std::abs((eyeZoom[1].toDouble()-eyeZoom[0].toDouble())/2.0-
                   std::pow(.8,.25))<1e-9,"Eye trackpad zoom span incorrect");
    const auto zoomRenders=staticRenders();
    eyeView->setCurrentIndex(1);
    check(pumpUntil([&]{return staticRenders()>zoomRenders;}),
          "Eye view change did not invalidate backing layer");
    check(paintedAxes(eyeGraph,1)==eyeFull,"Eye time-view axes changed after cache invalidation");
    eyeView->setCurrentIndex(0);
    check(paintedAxes(eyeGraph,0)==eyeOverlayAxes,"Eye overlay axes not restored");
    const auto beforePalette=staticRenders();
    const QPalette originalPalette=eyeGraph->palette();
    QPalette changedPalette=originalPalette;
    changedPalette.setColor(QPalette::Base,QColor("#f5f6f7"));
    eyeGraph->setPalette(changedPalette);
    eyeGraph->update();
    check(pumpUntil([&]{return staticRenders()>beforePalette;}),
          "Eye palette change did not invalidate backing layer");
    const auto afterPalette=staticRenders();
    eyeGraph->setPalette(originalPalette);
    eyeGraph->update();
    check(pumpUntil([&]{return staticRenders()>afterPalette;}),
          "Eye palette restore did not invalidate backing layer");
    check(paintedAxes(eyeGraph,0)==eyeOverlayAxes,"Palette changed Eye numerical axes");
    const auto originalWindowSize=eyeAnalysisWindow->size();
    const auto originalGraphSize=eyeGraph->size();
    const auto beforeResize=staticRenders();
    eyeAnalysisWindow->resize(originalWindowSize.width()-32,originalWindowSize.height());
    check(pumpUntil([&]{return eyeGraph->size()!=originalGraphSize &&
                              staticRenders()>beforeResize;}),
          "Eye resized plot did not rebuild backing layer");
    check(paintedAxes(eyeGraph,0)==eyeOverlayAxes,"Resize changed Eye numerical axes");
    eyeAnalysisWindow->resize(originalWindowSize);
    QCoreApplication::processEvents();
    auto *eyeCsv=eyeAnalysisWindow->findChild<QPushButton *>(QStringLiteral("analysisCsv"));
    auto *eyePng=eyeAnalysisWindow->findChild<QPushButton *>(QStringLiteral("analysisPng"));
    check(eyeCsv && eyeCsv->isEnabled() && eyePng && eyePng->isEnabled(),
          "Verified simulated Eye exports unavailable");
    {
      const auto before=si::sha256File(snp);
      const auto path=QString::fromStdString(si::utf8(snp));
      const auto *label=eyeAnalysisWindow->findChild<QLabel *>("analysisStatus");
      check(label!=nullptr,"020 result label missing");
      const auto summary=label->text();
      const auto status=eyeAnalysisWindow->status();
      check(!saveEyeCsv(eyeAnalysisWindow,path),"Eye attempted CSV source overwrite");
      check(!saveEyePng(eyeAnalysisWindow,path),"Eye attempted PNG source overwrite");
      check(label->text()==summary && eyeAnalysisWindow->status()==status,"020 export failure mutated accepted analysis");
      check(si::sha256File(snp)==before,"Eye source bytes changed");
      std::cout<<"020 Eye source SHA-256 before/after "<<before<<std::endl;
    }
    const QString eyeCsvPath=ildDir.filePath(QStringLiteral("eye-result.csv"));
    const QString eyePngPath=ildDir.filePath(QStringLiteral("eye-result.png"));
    check(gui03213::measure("eye_csv",[&]{return saveEyeCsv(eyeAnalysisWindow,eyeCsvPath);}) && gui03213::measure("eye_png",[&]{return saveEyePng(eyeAnalysisWindow,eyePngPath);}),
          "Eye CSV/PNG export failed");
    QFile eyeRead(eyeCsvPath);
    check(eyeRead.open(QIODevice::ReadOnly),"Eye CSV not readable");
    const QByteArray eyeContent=eyeRead.readAll();
    check(eyeContent.contains("# source_filename,") &&
          eyeContent.contains("# source_sha256,") &&
          eyeContent.contains("# eye_height_mv,") &&
          eyeContent.contains("# reference_frequency_ghz,") &&
          eyeContent.contains("Time_ps,TX_mV,RX_mV") &&
          eyeContent.contains("Overlay_Index,Phase_UI,Received_mV") &&
          eyeContent.contains("# frame_bits,256") &&
          eyeContent.contains("# overlay_count,64") &&
          eyeContent.contains("# direction,Forward") &&
          eyeContent.contains("# sampling_phase_threshold_open,") &&
          eyeContent.contains("SIMULATED_ONLY"),
          "Eye CSV missing numerical/provenance data");
    QImage eyeImage(eyePngPath);
    check(!eyeImage.isNull() && eyeImage.width()==1200 && eyeImage.height()>=628 &&
          eyeImage.text("AbsoluteDelayStatus")=="NOT_QUALIFIED",
          "Eye PNG readable canvas or delay qualification missing");
    check(eyeImage.text(QStringLiteral("SourceSHA256")) ==
          QString::fromStdString(cache->meta().sha256) &&
          eyeImage.text(QStringLiteral("SettingsIdentity")).startsWith(QStringLiteral("victim_hex=")) &&
          eyeImage.text(QStringLiteral("SettingsIdentity")).contains(QStringLiteral("|rate_hz=4500000000|reference_hz=2250000000|cap_hz=10000000000|")) &&
          eyeImage.text(QStringLiteral("SettingsIdentity")).endsWith(QStringLiteral("|MANUAL")) &&
          eyeContent.contains(QByteArray("# settings_identity,\"")+
            eyeImage.text(QStringLiteral("SettingsIdentity")).toUtf8()+QByteArray("\"")) &&
          eyeImage.text(QStringLiteral("Direction"))==QStringLiteral("Forward") &&
          eyeImage.text(QStringLiteral("FrameBits"))==QStringLiteral("256") &&
          eyeImage.text(QStringLiteral("SimulationStatus")).contains(QStringLiteral("SIMULATED_ONLY")),
          "Eye PNG lost original source SHA, numerical settings or simulation disclaimer");
    // 014: simultaneous views share the accepted result; no worker restart.
    eyeView->setCurrentIndex(2);
    const auto responseAxes=paintedAxes(eyeGraph,2);
    const auto metricsBeforeMulti=metrics->text();
    auto *multiPanel=eyeAnalysisWindow->findChild<QWidget *>("eyePlotPanel");
    auto *waveform=eyeAnalysisWindow->findChild<QWidget *>("eyeWaveformGraph");
    auto *response=eyeAnalysisWindow->findChild<QWidget *>("eyeResponseGraph");
    check(multiPanel && waveform && response && eyeView->count()==4,
          "Eye multi-view widgets unavailable");
    eyeView->setCurrentIndex(3);
    QCoreApplication::processEvents();
    check(waveform->isVisible() && response->isVisible() &&
          manager.scheduler().inFlight()==0 && metrics->text()==metricsBeforeMulti,
          "Multi-view restarted analysis or lost accepted metrics");
    auto *eyeScroll=eyeAnalysisWindow->findChild<QScrollArea *>("analysisPlotScroll");
    check(eyeScroll,"Eye plot scroll viewport unavailable");
    // A hidden/occluded lower plot need not receive a normal paint. The
    // independent export must not force live painting or move the scrollbar.
    const auto visibleAxes=[&](QWidget *plot,int view) {
      eyeScroll->ensureWidgetVisible(plot,0,0);
      check(pumpUntil([&]{return !plot->visibleRegion().isEmpty();}),
            "Multi-view plot cannot be reached by scrolling");
      const auto axes=paintedAxes(plot,view);
      check(plot->property("eyeLiveRasterReady").toBool(),
            "032_16A visible multi-view plot did not use completed worker raster");
      return axes;
    };
    const QString multiPngPath=ildDir.filePath("eye-multi.png");
    const QString multiCsvPath=ildDir.filePath("eye-multi.csv");
    const auto scrollBeforeExport=eyeScroll->verticalScrollBar()->value();
    check(gui03213::measure("eye_png_multi",[&]{return saveEyePng(eyeAnalysisWindow,multiPngPath);}) && saveEyeCsv(eyeAnalysisWindow,multiCsvPath) &&
          eyeScroll->verticalScrollBar()->value()==scrollBeforeExport,
          "Eye multi-view export failed or changed live scroll position");
    check(visibleAxes(eyeGraph,0)==eyeOverlayAxes &&
          visibleAxes(waveform,1)==eyeFull &&
          visibleAxes(response,2)==responseAxes,
          "Multi-view numerical axes differ from single-view");
    {
      using namespace sparamview::theme;
      const auto original=ThemeManager::current();
      const auto palette=app.palette();
      const auto sheet=app.styleSheet();
      // Queue a custom raster, then return to the same built-in base during export.
      const auto custom=plot_test::applyCase(app,std::nullopt);
      (void)response->grab();
      // Exercise theme changes independently of the timed view-change test.
      QMenu viewMenu;
      ThemeManager::installMenu(viewMenu);
      auto *pngOption=viewMenu.findChild<QAction *>("pngFollowScreen");
      check(pngOption && !pngOption->isChecked(),"Eye PNG option default");
      const auto frozenPath=ildDir.filePath("eye-frozen-theme.png");
      auto saved=std::make_shared<std::optional<ExportOutcome>>();
      pngOption->trigger();
      check(eyeAnalysisWindow->startEyePngExport(frozenPath,[saved](const ExportOutcome &o){*saved=o;}),
            "Eye themed export rejected");
      pngOption->trigger();
      ThemeManager::apply(app,Id::Navy);
      (void)response->grab();
      check(pumpUntil([&]{return response->property("eyeLiveRasterReady").toBool();},10000) &&
            response->grab().toImage().pixelColor(0,0)==ThemeManager::colors(Id::Navy).canvas &&
            visibleAxes(response,2)==responseAxes && metrics->text()==metricsBeforeMulti,
            "Eye worker published obsolete theme or changed results");
      check(pumpUntil([&]{return saved->has_value();},15000) && (*saved)->status==ExportStatus::Saved,
            "Eye themed save failed");
      const QImage frozenPng(frozenPath);
      const auto frozenCanvas=custom.canvas;
      check(!frozenPng.isNull() && frozenPng.pixelColor(0,0)==frozenCanvas &&
            frozenPng.pixelColor(0,421)==frozenCanvas && frozenPng.pixelColor(0,850)==frozenCanvas &&
            frozenPng.pixelColor(0,frozenPng.height()-1)==frozenCanvas &&
            frozenPng.text("PlotView")=="3" && frozenPng.text("SourceSHA256")==eyeImage.text("SourceSHA256") &&
            ThemeManager::currentUser().isNull() && ThemeManager::current()==Id::Navy,"Mixed Eye panel, gap, footer or provenance");
      ThemeManager::apply(app,original);
      app.setStyleSheet(sheet);
      app.setPalette(palette);
      QCoreApplication::processEvents();
    }
    QImage multiImage(multiPngPath);
    check(!multiImage.isNull() && multiImage.pixelColor(0,0)==Qt::white && multiImage.width()==1200 && multiImage.height()>=1476 &&
          multiImage.text("PlotView")=="3" &&
          multiImage.text("SourceSHA256")==eyeImage.text("SourceSHA256"),
          "Multi-view export lost plot mode or source identity");
    QFile multiCsv(multiCsvPath);
    check(multiCsv.open(QIODevice::ReadOnly) && multiCsv.readAll()==eyeContent,
          "Display mode changed original Eye CSV");
    check(visibleAxes(waveform,1)==eyeFull,"Waveform baseline axes changed");
    sendPlotWheel(waveform,QPoint(),QPoint(0,120));
    check(pumpUntil([&]{return waveform->property("paintedAxes1").toList()!=eyeFull;}),
          "Visible waveform zoom did not produce normal paint");
    const auto zoomedAxes=visibleAxes(waveform,1);
    check(zoomedAxes!=eyeFull &&
          visibleAxes(eyeGraph,0)==eyeOverlayAxes &&
          visibleAxes(response,2)==responseAxes,
          "Multi-view zoom changed another panel");
    const auto livePanelSize=multiPanel->size();
    const auto liveWindowSize=eyeAnalysisWindow->size();
    const auto liveStatus=eyeAnalysisWindow->status();
    const auto liveScroll=eyeScroll->verticalScrollBar()->value();
    check(gui03213::measure("eye_png_multi_zoom",[&]{return saveEyePng(eyeAnalysisWindow,ildDir.filePath("eye-multi-zoom.png"));}) &&
          multiPanel->size()==livePanelSize && eyeAnalysisWindow->size()==liveWindowSize &&
          eyeAnalysisWindow->status()==liveStatus && eyeScroll->verticalScrollBar()->value()==liveScroll &&
          visibleAxes(waveform,1)==zoomedAxes &&
          visibleAxes(eyeGraph,0)==eyeOverlayAxes && visibleAxes(response,2)==responseAxes,
          "High-resolution export changed live window, axes or accepted result");
    // 032_15: exercise real asynchronous completion and cancellation before
    // the worker can finish the measured multi-graph rendering.
    {
      const auto snapshotPath=ildDir.filePath("eye-async-snapshot.png");
      std::optional<ExportOutcome> completed;
      gui03213::Sample sample("eye_png_snapshot_change");
      check(eyeAnalysisWindow->startEyePngExport(snapshotPath,[&](const ExportOutcome &o){completed=o;}),
            "032_15 snapshot request rejected");
      check(!eyeAnalysisWindow->startEyePngExport(ildDir.filePath("eye-duplicate.png"),[](const ExportOutcome &){}),
            "032_15 duplicate accepted");
      eyeView->setCurrentIndex(0);
      check(pumpUntil([&]{return completed.has_value();},15000) && completed->status==ExportStatus::Saved,
            "032_15 snapshot save failed");
      sample.finish();
      QImage snapshotImage(snapshotPath);
      check(!snapshotImage.isNull() && snapshotImage.text("PlotView")=="3" &&
            snapshotImage.text("SourceSHA256")==multiImage.text("SourceSHA256"),"032_15 snapshot mixed with new view");
      eyeView->setCurrentIndex(3);
      const auto cancelPath=ildDir.filePath("eye-async-cancel.png");
      check(QFile::copy(snapshotPath,cancelPath),"032_15 seed existing file");
      QFile existing(cancelPath);
      check(existing.open(QIODevice::ReadOnly),"032_15 read existing");
      const auto original=existing.readAll();existing.close();
      completed.reset();
      gui03213::Sample cancelSample("eye_png_cancel");
      check(eyeAnalysisWindow->startEyePngExport(cancelPath,[&](const ExportOutcome &o){completed=o;}),
            "032_15 cancel request rejected");
      eyeAnalysisWindow->cancelEyeExport();
      check(pumpUntil([&]{return completed.has_value();},15000) && completed->status==ExportStatus::Cancelled,
            "032_15 cancellation did not win before commit");
      cancelSample.finish();
      check(existing.open(QIODevice::ReadOnly) && existing.readAll()==original,"032_15 cancelled save changed file");
      existing.close();
      completed.reset();
      {
        const auto delayed=ildDir.filePath("eye-async-delayed.png");
        check(QFile::copy(snapshotPath,delayed),"032_15 delayed original");
        auto arrived=std::make_shared<std::atomic_bool>(false);
        auto release=std::make_shared<std::atomic_bool>(false);
        auto probe=[arrived,release](ExportStage stage) {
          if(stage!=ExportStage::BeforeCommit)return;
          arrived->store(true);
          QElapsedTimer deadline;deadline.start();
          while(!release->load() && deadline.elapsed()<3000) QThread::msleep(2);
        };
        gui03213::Sample delayedSample("eye_png_delayed_protection");
        check(eyeAnalysisWindow->startEyePngExport(delayed,[&](const ExportOutcome &o){completed=o;},probe),
              "032_15 delayed protection request");
        check(pumpUntil([&]{return arrived->load();},15000),"032_15 before-commit probe not reached");
        const auto originalProtection=manager.context().protectedPaths;
        auto updated=originalProtection;
        updated.push_back(si::pathFromUtf8(delayed.toUtf8().toStdString()));
        manager.setProtectedPaths(updated);
        // Ensure the GUI dispatch continues throughout the simulated slow storage.
        QTimer::singleShot(300,eyeAnalysisWindow,[release]{release->store(true);});
        check(pumpUntil([&]{return completed.has_value();},15000) && completed->status==ExportStatus::Cancelled,
              "032_15 changed protected destination not cancelled");
        delayedSample.finish();
        QFile preserved(delayed);
        check(preserved.open(QIODevice::ReadOnly) && preserved.readAll()==original,
              "032_15 newly protected original was overwritten");
        preserved.close();
        manager.setProtectedPaths(originalProtection);
        completed.reset();
        arrived->store(false);release->store(false);
        const auto late=ildDir.filePath("eye-async-late-cancel.png");
        auto lateProbe=[arrived,release](ExportStage stage) {
          if(stage!=ExportStage::CommitAuthorized)return;
          arrived->store(true);
          QElapsedTimer deadline;deadline.start();
          while(!release->load() && deadline.elapsed()<3000)QThread::msleep(2);
        };
        gui03213::Sample lateSample("eye_png_commit_authorized_cancel");
        check(eyeAnalysisWindow->startEyePngExport(late,[&](const ExportOutcome &o){completed=o;},lateProbe),
              "032_15 late cancellation request");
        check(pumpUntil([&]{return arrived->load();},15000),"032_15 commit authorization probe not reached");
        eyeAnalysisWindow->cancelEyeExport();
        QTimer::singleShot(300,eyeAnalysisWindow,[release]{release->store(true);});
        check(pumpUntil([&]{return completed.has_value();},15000) && completed->status==ExportStatus::Saved &&
              !QImage(late).isNull(),"032_15 authorized commit falsely reported cancellation");
        lateSample.finish();
        completed.reset();
      }
      const auto protectedUpdate=ildDir.filePath("eye-async-protected-update.png");
      check(eyeAnalysisWindow->startEyePngExport(protectedUpdate,[&](const ExportOutcome &o){completed=o;}),
            "032_15 protection update request rejected");
      eyeAnalysisWindow->setProtectedPaths(manager.context().protectedPaths);
      check(pumpUntil([&]{return completed.has_value();},15000) &&
            completed->status==ExportStatus::Cancelled && !QFile::exists(protectedUpdate),
            "032_15 protection update failed to revoke commit");
      completed.reset();
      check(eyeAnalysisWindow->startEyePngExport(ildDir.filePath("missing-dir/eye.png"),[&](const ExportOutcome &o){completed=o;}),
            "032_15 failure request rejected");
      check(pumpUntil([&]{return completed.has_value();},15000) && completed->status==ExportStatus::Failed,
            "032_15 missing directory not reported");
      check(gui03213::measure("eye_png_recovery",[&]{return saveEyePng(eyeAnalysisWindow,ildDir.filePath("eye-async-recovery.png"));}),
            "032_15 recovery after failure");
    }
    // 032_16A: both formats use one job slot, including before atomic commit.
    {
      const auto lifecycleCsvPath=ildDir.filePath("eye-async-lifecycle.csv");
      const auto crossFormatPngPath=ildDir.filePath("eye-cross-format.png");
      auto done=std::make_shared<std::optional<ExportOutcome>>();
      auto arrived=std::make_shared<std::atomic_bool>(false);
      auto release=std::make_shared<std::atomic_bool>(false);
      const auto callback=[done](const ExportOutcome &o){*done=o;};
      const auto gate=[arrived,release](ExportStage stage) {
        if(stage!=ExportStage::BeforeCommit)return;
        arrived->store(true);
        QElapsedTimer deadline;deadline.start();
        while(!release->load() && deadline.elapsed()<3000)QThread::msleep(2);
      };
      gui03213::Sample csvSample("eye_csv_cross_format_lifecycle");
      check(eyeAnalysisWindow->startEyeCsvExport(lifecycleCsvPath,callback,gate),"032_16A CSV request");
      check(pumpUntil([&]{return arrived->load();},15000),"032_16A CSV before commit");
      check(!eyeAnalysisWindow->startEyePngExport(crossFormatPngPath,callback) &&
            !eyeAnalysisWindow->startEyeCsvExport(lifecycleCsvPath,callback),"032_16A concurrent export accepted");
      release->store(true);
      check(pumpUntil([&]{return done->has_value();},15000) &&
            (*done)->status==ExportStatus::Saved,"032_16A CSV save");
      csvSample.finish();
      QFile originalFile(lifecycleCsvPath);
      check(originalFile.open(QIODevice::ReadOnly),"032_16A CSV saved file");
      const auto original=originalFile.readAll();originalFile.close();
      done->reset();arrived->store(false);release->store(false);
      gui03213::Sample cancelledSample("eye_csv_cancel_protection");
      check(eyeAnalysisWindow->startEyeCsvExport(lifecycleCsvPath,callback,gate),"032_16A CSV cancellation request");
      check(pumpUntil([&]{return arrived->load();},15000),"032_16A CSV cancellation gate");
      const auto originalPaths=manager.context().protectedPaths;
      auto updated=originalPaths;
      updated.push_back(si::pathFromUtf8(lifecycleCsvPath.toUtf8().toStdString()));
      manager.setProtectedPaths(updated);
      release->store(true);
      check(pumpUntil([&]{return done->has_value();},15000) &&
            (*done)->status==ExportStatus::Cancelled,"032_16A protection revocation");
      cancelledSample.finish();
      check(originalFile.open(QIODevice::ReadOnly) && originalFile.readAll()==original,
            "032_16A cancelled CSV changed existing file");
      originalFile.close();
      manager.setProtectedPaths(originalPaths);
      done->reset();arrived->store(false);release->store(false);
      const auto latePath=ildDir.filePath("eye-csv-authorized.csv");
      const auto authorized=[arrived,release](ExportStage stage) {
        if(stage!=ExportStage::CommitAuthorized)return;
        arrived->store(true);
        QElapsedTimer deadline;deadline.start();
        while(!release->load() && deadline.elapsed()<3000)QThread::msleep(2);
      };
      gui03213::Sample lateSample("eye_csv_commit_authorized_cancel");
      check(eyeAnalysisWindow->startEyeCsvExport(latePath,callback,authorized),"032_16A late cancellation request");
      check(pumpUntil([&]{return arrived->load();},15000),"032_16A commit authorization gate");
      eyeAnalysisWindow->cancelEyeExport();
      release->store(true);
      check(pumpUntil([&]{return done->has_value();},15000) &&
            (*done)->status==ExportStatus::Saved,"032_16A authorized commit reported cancellation");
      lateSample.finish();
      QFile lateFile(latePath);
      check(lateFile.open(QIODevice::ReadOnly) && lateFile.readAll()==original,"032_16A authorized CSV output changed");
      lateFile.close();
      done->reset();arrived->store(false);release->store(false);
      check(eyeAnalysisWindow->startEyePngExport(crossFormatPngPath,callback,gate),"032_16A PNG cross-format request");
      check(pumpUntil([&]{return arrived->load();},15000),"032_16A PNG before commit");
      check(!eyeAnalysisWindow->startEyeCsvExport(lifecycleCsvPath,callback),"032_16A CSV accepted during PNG");
      release->store(true);
      check(pumpUntil([&]{return done->has_value();},15000) &&
            (*done)->status==ExportStatus::Saved,"032_16A PNG cross-format completion");
      done->reset();
      check(eyeAnalysisWindow->startEyeCsvExport(ildDir.filePath("missing-dir/eye.csv"),callback),
            "032_16A failure request");
      check(pumpUntil([&]{return done->has_value();},15000) &&
            (*done)->status==ExportStatus::Failed,"032_16A CSV failure not reported");
      check(gui03213::measure("eye_csv_recovery",[&]{return saveEyeCsv(eyeAnalysisWindow,lifecycleCsvPath);}),
            "032_16A CSV recovery");
    }
    for(int i=0;i<100;++i) {
      eyeView->setCurrentIndex(i%3);
      eyeView->setCurrentIndex(3);
    }
    eyeView->setCurrentIndex(0);
    check(!waveform->isVisible() && !response->isVisible() &&
          manager.scheduler().inFlight()==0 && metrics->text()==metricsBeforeMulti,
          "Repeated Eye view switching restarted analysis or left hidden panels visible");
    // Windows QIODevice::Text emits CRLF; validate numerical samples after
    // normalizing line endings, not against a Unix-only byte sequence.
    const QByteArray normalizedEye=QByteArray(eyeContent).replace("\r\n","\n");
    const QByteArray header("Time_ps,TX_mV,RX_mV,Impulse_Unit,Unit_Pulse\n");
    const qsizetype firstSampleAt=normalizedEye.indexOf(header);
    check(firstSampleAt>=0 && normalizedEye.mid(firstSampleAt+header.size(),6).startsWith("0,400,"),
          "PRBS7 default must start high in deterministic PRBS7 fixture");
    auto *eyePattern=eyeAnalysisWindow->findChild<QComboBox *>(QStringLiteral("eyePattern"));
    check(eyePattern && eyePattern->currentIndex()==0 &&
          eyePattern->currentData().toInt()==int(si::channel::EyePattern::Prbs7),
          "GUI PRBS7 selection must bind PRBS7, not Alternating");
    eyePattern->setCurrentIndex(1);
    check(eyePattern->currentData().toInt()==int(si::channel::EyePattern::Alternating),
          "GUI Alternating selection must bind Alternating, not PRBS7");
    eyeAnalysisWindow->runButton()->click();
    drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning,
          "Alternating Eye simulation did not produce a qualified warning");
    const QString alternatingCsv=ildDir.filePath(QStringLiteral("eye-alternating.csv"));
    check(saveEyeCsv(eyeAnalysisWindow,alternatingCsv),"Alternating Eye CSV export failed");
    QFile alternatingRead(alternatingCsv);
    check(alternatingRead.open(QIODevice::ReadOnly),"Alternating Eye CSV cannot be read");
    const QByteArray alternatingData=QByteArray(alternatingRead.readAll()).replace("\r\n","\n");
    const qsizetype alternateFirst=alternatingData.indexOf(header);
    check(alternateFirst>=0 &&
          alternatingData.mid(alternateFirst+header.size(),5).startsWith("0,0,"),
          "Alternating pattern must start low (different from PRBS7)");
    // Keep a successful Alternating result active before source change;
    // otherwise changing the pattern itself invalidates the result to NOT EVALUATED.
    numericContext.sources[0].sha256=QStringLiteral("source-hash-changed");
    manager.setContext(numericContext);
    check(eyeAnalysisWindow->status()==S::Stale && !eyeCsv->isEnabled() &&
          !eyePng->isEnabled() &&
          !saveEyeCsv(eyeAnalysisWindow,ildDir.filePath(QStringLiteral("stale-eye.csv"))),
          "STALE Eye remained exportable");

    // Explicit NRZ UI with four physical ports and a differential THRU.
    // This is only an analytical s4p fixture, NOT a PHY-conformance oracle.
    const auto diffPath=si::pathFromUtf8(
      (ildDir.path()+QStringLiteral("/eye-diff.s4p")).toStdString());
    {
      std::ofstream out(diffPath);
      out<<"# GHz S RI R 50\n";
      for(int f=0;f<=12;++f) {
        out<<f;
        // Touchstone full matrix for N >= 3: response row, stimulus column.
        // A reciprocal fixture would conceal a transposed file.
        for(int responsePort=0;responsePort<4;++responsePort)
          for(int sourcePort=0;sourcePort<4;++sourcePort) {
            double v=0;
            if((sourcePort==0&&responsePort==1) ||
               (sourcePort==2&&responsePort==3))v=0.4;
            if((sourcePort==0&&responsePort==3) ||
               (sourcePort==2&&responsePort==1))v=-0.4;
            if((sourcePort==1&&responsePort==0) ||
               (sourcePort==3&&responsePort==2))v=0.25;
            if((sourcePort==1&&responsePort==2) ||
               (sourcePort==3&&responsePort==0))v=-0.25;
            out<<" "<<v<<" 0";
          }
        out<<"\n";
      }
    }
    auto diffCache=si::Cache::open(diffPath,
      si::pathFromUtf8((ildDir.path()+QStringLiteral("/eye-diff-cache")).toStdString()),
      nullptr,true);
    si::Channel diffLane;
    diffLane.id="lane0";diffLane.name="Differential Lane 0";
    diffLane.nearP=0;diffLane.nearN=2;diffLane.farP=1;diffLane.farN=3;
    AnalysisContext diffContext;
    diffContext.activeSource=0;
    SourceItem diffSource;
    diffSource.revision=QStringLiteral("D-PHY fixture revision");
    diffSource.sha256=QString::fromStdString(diffCache->meta().sha256);
    diffSource.mappingDigest=QStringLiteral("differential-physical-map");
    diffSource.mappingConfirmed=true;
    diffSource.channels={QStringLiteral("Differential Lane 0")};
    diffSource.channelIds={QStringLiteral("lane0")};
    diffContext.sources.append(diffSource);
    manager.setEyeSourceProvider([diffCache,diffLane](int index)
        ->std::optional<IldSourceInput> {
      if(index!=0)return std::nullopt;
      return IldSourceInput{diffCache,{diffLane},"D-PHY fixture revision",
                            diffCache->meta().sha256,1,1};
    });
    manager.setContext(diffContext);
    manager.setIldSourceProvider([diffCache,diffLane](int index)
        ->std::optional<IldSourceInput> {
      if(index!=0)return std::nullopt;
      return IldSourceInput{diffCache,{diffLane},"D-PHY fixture revision",
                            diffCache->meta().sha256,1,1};
    });
    ildModel->setCurrentIndex(0);
    auto *ildDirection=ild->findChild<QComboBox *>(QStringLiteral("analysisDirection"));
    check(ildDirection,"ILD direction control missing");
    const auto checkDifferentialIld = [&](int reverse) {
      ildDirection->setCurrentIndex(reverse);
      ild->runButton()->click();drain(manager.scheduler());
      check(ild->status()==S::Valid,"Differential ILD failed");
      const auto name=ildDir.filePath(QStringLiteral("ild-diff-%1.csv").arg(reverse));
      check(ild->saveIldCsv(name),"Differential ILD export failed");
      QFile data(name);check(data.open(QIODevice::ReadOnly),"Differential ILD readback failed");
      auto bytes=QByteArray(data.readAll()).replace("\r\n","\n");
      check(bytes.contains(reverse?"Sdd12":"Sdd21"),"Differential ILD direction mismatch");
      const auto at=bytes.indexOf(ildHeader);
      check(at>=0,"Differential ILD header missing");
      const auto rows=bytes.mid(at+ildHeader.size()).split('\n');
      check(rows.size()==14,"Differential ILD row count");
      for(int i=0;i<=12;++i) {
        auto fields=rows[i].split(',');check(fields.size()==4,"Differential ILD columns");
        bool ok=false;const double loss=fields[1].toDouble(&ok);
        check(ok&&std::abs(loss+20*std::log10(reverse?0.5:0.8))<1e-8,"Differential ILD loss oracle");
      }
    };
    for(int reverse=0;reverse<=1;++reverse) checkDifferentialIld(reverse);
    mode->setCurrentIndex(2);baud->setValue(4.5);analysisStopFrequencyControl->setValue(10);
    const QStringList diffElectrical={
      QStringLiteral("-200"),QStringLiteral("200"),
      QStringLiteral("100"),QStringLiteral("100"),
      QStringLiteral("0"),QStringLiteral("-500"),
      QStringLiteral("500")};
    for(int i=0;i<electricalNames.size();++i) {
      auto *field=eyeAnalysisWindow->findChild<QLineEdit *>(electricalNames[i]);
      field->setText(diffElectrical[i]);
    }
    eyeAnalysisWindow->runButton()->click();
    drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning,
          "Explicit physically differential s4p did not simulate");
    const QString diffCsvPath=ildDir.filePath(QStringLiteral("eye-diff-result.csv"));
    check(saveEyeCsv(eyeAnalysisWindow,diffCsvPath),"Differential Eye CSV export failed");
    QFile diffRead(diffCsvPath);
    check(diffRead.open(QIODevice::ReadOnly),"forward differential Eye readback");
    const auto forwardEyeData=diffRead.readAll();
    check(forwardEyeData.contains("Sdd21"),"Differential Eye did not preserve Sdd21 mode provenance");
    auto eyeHeightFromCsv=[](const QByteArray &data) {
      const QByteArray key("# eye_height_mv,");
      const auto at=data.indexOf(key);
      if(at<0)throw std::runtime_error("missing eye height");
      bool ok=false;
      const auto val=data.mid(at+key.size()).split('\n').front().trimmed().toDouble(&ok);
      if(!ok || !std::isfinite(val))throw std::runtime_error("invalid eye height");
      return val;
    };
    auto *eyeDirection=eyeAnalysisWindow->findChild<QComboBox *>(QStringLiteral("analysisDirection"));
    check(eyeDirection,"Eye direction control missing");
    eyeDirection->setCurrentIndex(1);
    check(eyeAnalysisWindow->status()==S::Stale && !eyeCsv->isEnabled() && !eyePng->isEnabled(),
          "Eye direction did not invalidate exports");
    eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning,"reverse differential Eye failed");
    const auto reverseEyePath=ildDir.filePath(QStringLiteral("eye-diff-reverse.csv"));
    check(saveEyeCsv(eyeAnalysisWindow,reverseEyePath),"reverse Eye export failed");
    QFile reverseEyeRead(reverseEyePath);
    check(reverseEyeRead.open(QIODevice::ReadOnly),"reverse Eye readback");
    const auto reverseEyeData=reverseEyeRead.readAll();
    check(reverseEyeData.contains("Sdd12") && reverseEyeData.contains("# direction,Reverse") &&
          reverseEyeData.contains("# victim_id,\"lane0\""),"reverse Eye provenance");
    const double forwardHeight=eyeHeightFromCsv(forwardEyeData);
    const double reverseHeight=eyeHeightFromCsv(reverseEyeData);
    check(forwardHeight>0 && std::abs(reverseHeight-forwardHeight*0.625)<1e-7,
          "asymmetric nonadjacent Eye amplitude oracle");
    // Requested upper cap cannot silently exceed the measured source.
    analysisStopFrequencyControl->setValue(15);
    eyeAnalysisWindow->runButton()->click();
    drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Error &&
          !saveEyeCsv(eyeAnalysisWindow,ildDir.filePath(QStringLiteral("unmeasured-cap.csv"))),
          "Unmeasured Eye analysis cap did not fail closed");
    analysisStopFrequencyControl->setValue(10);

    // 032_01: exercise the exact differential Sdd21 RX-range regression in
    // the real GUI. First publish a wide-range result, then narrow the declared
    // range so only the Fourier-interpolated waveform exceeds it.
    const auto rxRangePath=si::pathFromUtf8(
      (ildDir.path()+QStringLiteral("/eye-rx-range.s4p")).toStdString());
    {
      std::ofstream out(rxRangePath);
      out<<std::setprecision(17)<<"# GHz S RI R 50\n";
      for(int i=0;i<=8000;++i) {
        out<<double(i)*0.01;
        for(int responsePort=0;responsePort<4;++responsePort)
          for(int sourcePort=0;sourcePort<4;++sourcePort) {
            double value=0.;
            if(responsePort==1 && sourcePort==0)value=0.45;
            if(responsePort==1 && sourcePort==2)value=-0.45;
            if(responsePort==3 && sourcePort==0)value=-0.45;
            if(responsePort==3 && sourcePort==2)value=0.45;
            out<<" "<<value<<" 0";
          }
        out<<"\n";
      }
    }
    auto rxRangeCache=si::Cache::open(rxRangePath,
      si::pathFromUtf8((ildDir.path()+QStringLiteral("/eye-rx-range-cache")).toStdString()),
      nullptr,true);
    auto rxRangeContext=diffContext;
    rxRangeContext.sources[0].revision=QStringLiteral("Eye RX range fixture revision");
    rxRangeContext.sources[0].sha256=QString::fromStdString(rxRangeCache->meta().sha256);
    rxRangeContext.protectedPaths={rxRangePath};
    manager.setEyeSourceProvider([rxRangeCache,diffLane](int index)
        ->std::optional<IldSourceInput> {
      if(index!=0)return std::nullopt;
      return IldSourceInput{rxRangeCache,{diffLane},"Eye RX range fixture revision",
                            rxRangeCache->meta().sha256,1,1};
    });
    manager.setContext(rxRangeContext);
    auto *rxRangeDirection=eyeAnalysisWindow->findChild<QComboBox *>("analysisDirection");
    check(rxRangeDirection,"032_01 Eye direction control missing");
    rxRangeDirection->setCurrentIndex(0); // The prior GUI test leaves the shared control in Reverse.
    auto *fftLength=eyeAnalysisWindow->findChild<QComboBox *>("eyeFftLength");
    auto *samplesPerUi=eyeAnalysisWindow->findChild<QComboBox *>("eyeSamplesPerUi");
    auto *pattern=eyeAnalysisWindow->findChild<QComboBox *>("eyePattern");
    check(fftLength && samplesPerUi && pattern,"032_01 Eye numerical controls missing");
    mode->setCurrentIndex(2);
    baud->setValue(5.0);reference->setValue(2.5);analysisStopFrequencyControl->setValue(20.0);
    fftLength->setCurrentText(QStringLiteral("8192"));
    samplesPerUi->setCurrentText(QStringLiteral("8"));
    pattern->setCurrentIndex(0);
    const QStringList wideRxRange={QStringLiteral("-200"),QStringLiteral("200"),
      QStringLiteral("100"),QStringLiteral("100"),QStringLiteral("0"),
      QStringLiteral("-1000"),QStringLiteral("1000")};
    for(int i=0;i<electricalNames.size();++i)
      eyeAnalysisWindow->findChild<QLineEdit *>(electricalNames[i])->setText(wideRxRange[i]);
    eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
    auto *rxRangeBaselineStatus=eyeAnalysisWindow->findChild<QLabel *>("analysisStatus");
    if(eyeAnalysisWindow->status()!=S::Warning)
      std::cerr<<"032_01 wide-range baseline status="<<static_cast<int>(eyeAnalysisWindow->status())
        <<" diagnostic="<<(rxRangeBaselineStatus?rxRangeBaselineStatus->text().toStdString():"<missing>")<<std::endl;
    check(eyeAnalysisWindow->status()==S::Warning,"032_01 wide-range differential Eye baseline failed");
    check(metrics->text().contains(QStringLiteral("Original RX samples")) &&
          metrics->text().contains(QStringLiteral("Fourier-interpolated RX")),
          "032_01 GUI metrics did not distinguish original and interpolated RX extrema");
    const auto rxRangeCsv=ildDir.filePath(QStringLiteral("eye-rx-range-wide.csv"));
    const auto rxRangePng=ildDir.filePath(QStringLiteral("eye-rx-range-wide.png"));
    check(saveEyeCsv(eyeAnalysisWindow,rxRangeCsv) && saveEyePng(eyeAnalysisWindow,rxRangePng),
          "032_01 wide-range CSV/PNG export failed");
    QFile rxRangeRead(rxRangeCsv);
    check(rxRangeRead.open(QIODevice::ReadOnly),"032_01 RX range CSV readback failed");
    const auto rxRangeBytes=rxRangeRead.readAll();
    check(rxRangeBytes.contains("# original_rx_min_mv,") &&
          rxRangeBytes.contains("# original_rx_max_mv,") &&
          rxRangeBytes.contains("# interpolated_rx_min_mv,") &&
          rxRangeBytes.contains("# interpolated_rx_max_mv,") &&
          rxRangeBytes.contains("# rx_range_tolerance_mv,"),
          "032_01 CSV did not distinguish original and interpolated RX extrema");
    const QImage rxRangeImage(rxRangePng);
    check(!rxRangeImage.isNull() &&
          !rxRangeImage.text("OriginalRxMinimumMv").isEmpty() &&
          !rxRangeImage.text("OriginalRxMaximumMv").isEmpty() &&
          !rxRangeImage.text("InterpolatedRxMinimumMv").isEmpty() &&
          !rxRangeImage.text("InterpolatedRxMaximumMv").isEmpty() &&
          !rxRangeImage.text("RxRangeToleranceMv").isEmpty(),
          "032_01 PNG did not preserve distinct RX extrema metadata");
    const QStringList narrowRxRange={QStringLiteral("-200"),QStringLiteral("200"),
      QStringLiteral("100"),QStringLiteral("100"),QStringLiteral("0"),
      QStringLiteral("-200"),QStringLiteral("200")};
    for(int i=0;i<electricalNames.size();++i)
      eyeAnalysisWindow->findChild<QLineEdit *>(electricalNames[i])->setText(narrowRxRange[i]);
    auto *rxRangeCsvButton=eyeAnalysisWindow->findChild<QPushButton *>("analysisCsv");
    auto *rxRangePngButton=eyeAnalysisWindow->findChild<QPushButton *>("analysisPng");
    check(rxRangeCsvButton && rxRangePngButton &&
          !rxRangeCsvButton->isEnabled() && !rxRangePngButton->isEnabled(),
          "032_01 settings change retained a previous exportable result");
    eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
    auto *rxRangeStatus=eyeAnalysisWindow->findChild<QLabel *>("analysisStatus");
    check(eyeAnalysisWindow->status()==S::Error && rxRangeStatus &&
          rxRangeStatus->text().contains(QStringLiteral("Fourier-interpolated RX waveform")) &&
          rxRangeStatus->text().contains(QStringLiteral("[-200, 200] mV")) &&
          rxRangeStatus->text().contains(QStringLiteral("actual minimum")),
          "032_01 interpolation range overflow did not report actual RX extrema");
    check(!rxRangeCsvButton->isEnabled() && !rxRangePngButton->isEnabled() &&
          !saveEyeCsv(eyeAnalysisWindow,ildDir.filePath(QStringLiteral("eye-rx-range-blocked.csv"))) &&
          !saveEyePng(eyeAnalysisWindow,ildDir.filePath(QStringLiteral("eye-rx-range-blocked.png"))),
          "032_01 failed interpolation result or previous result remained exportable");

    // Auto Preview uses the same RX range guard. Tune the differential gain so
    // the original PRBS samples fit ±1 V but the interpolated minimum does not.
    const auto autoRxRangePath=si::pathFromUtf8(
      (ildDir.path()+QStringLiteral("/eye-auto-rx-range.s4p")).toStdString());
    {
      constexpr double gain=3.9215073020470865;
      std::ofstream out(autoRxRangePath);
      out<<std::setprecision(17)<<"# GHz S RI R 50\n";
      for(int i=0;i<=2000;++i) {
        out<<double(i)*0.01;
        for(int responsePort=0;responsePort<4;++responsePort)
          for(int sourcePort=0;sourcePort<4;++sourcePort) {
            double value=0.;
            if(responsePort==1 && sourcePort==0)value=+gain/2.;
            if(responsePort==1 && sourcePort==2)value=-gain/2.;
            if(responsePort==3 && sourcePort==0)value=-gain/2.;
            if(responsePort==3 && sourcePort==2)value=+gain/2.;
            out<<" "<<value<<" 0";
          }
        out<<"\n";
      }
    }
    auto autoRxRangeCache=si::Cache::open(autoRxRangePath,
      si::pathFromUtf8((ildDir.path()+QStringLiteral("/eye-auto-rx-range-cache")).toStdString()),
      nullptr,true);
    auto autoRxRangeContext=diffContext;
    autoRxRangeContext.sources[0].revision=QStringLiteral("Eye Auto Preview RX range fixture");
    autoRxRangeContext.sources[0].sha256=QString::fromStdString(autoRxRangeCache->meta().sha256);
    autoRxRangeContext.protectedPaths={autoRxRangePath};
    manager.setEyeSourceProvider([autoRxRangeCache,diffLane](int index)
        ->std::optional<IldSourceInput> {
      if(index!=0)return std::nullopt;
      return IldSourceInput{autoRxRangeCache,{diffLane},"Eye Auto Preview RX range fixture",
                            autoRxRangeCache->meta().sha256,1,1};
    });
    manager.setContext(autoRxRangeContext);
    preview->click();drain(manager.scheduler());
    auto *autoRangeStatus=eyeAnalysisWindow->findChild<QLabel *>("analysisStatus");
    check(eyeAnalysisWindow->status()==S::Error && autoRangeStatus &&
          autoRangeStatus->text().contains(QStringLiteral("Fourier-interpolated RX waveform")) &&
          autoRangeStatus->text().contains(QStringLiteral("[-1000, 1000] mV")) &&
          autoRangeStatus->text().contains(QStringLiteral("actual minimum")) &&
          !saveEyeCsv(eyeAnalysisWindow,ildDir.filePath(QStringLiteral("eye-auto-rx-range-blocked.csv"))) &&
          !saveEyePng(eyeAnalysisWindow,ildDir.filePath(QStringLiteral("eye-auto-rx-range-blocked.png"))),
          "032_01 Auto Preview did not reject interpolated RX range overflow and block exports");

    // 016: a single four-port file has two mapped THRUs with a 2:1
    // transfer magnitude ratio. Duplicate display labels are intentional:
    // the immutable channel ID, not its presentation label, selects the trace.
    auto eyeMultiContext=icnContext;
    // The earlier ICN stale-source regression intentionally changed the SHA.
    eyeMultiContext.sources[0].sha256=QString::fromStdString(icnCache->meta().sha256);
    eyeMultiContext.sources[0].channels={QStringLiteral("Same label"),QStringLiteral("Same label")};
    manager.setEyeSourceProvider([icnCache,icnVictim,icnAggressor](int idx)
        ->std::optional<IldSourceInput> {
      if(idx!=0) return std::nullopt;
      return IldSourceInput{icnCache,{icnVictim,icnAggressor},
         "ICN s4p fixture",icnCache->meta().sha256,1,1};
    });
    manager.setContext(eyeMultiContext);
    auto *eyeVictim=eyeAnalysisWindow->findChild<QComboBox *>("analysisVictim");
    check(eyeVictim && eyeVictim->count()==2,"Eye two-net mapping missing");
    eyeDirection->setCurrentIndex(0);
    double multiHeight[2]{};
    const auto checkMappedEyeNet = [&](int k) {
      eyeVictim->setCurrentIndex(k);
      if(k)check(!eyeCsv->isEnabled() && !eyePng->isEnabled(),
                 "Eye net change retained prior result");
      preview->click();drain(manager.scheduler());
      check(eyeAnalysisWindow->status()==S::Warning,"Auto Eye mapped net failed");
      const auto autoPath=ildDir.filePath(QStringLiteral("eye-auto-net-%1.csv").arg(k));
      check(saveEyeCsv(eyeAnalysisWindow,autoPath),"Auto Eye mapped net export failed");
      QFile file(autoPath);
      check(file.open(QIODevice::ReadOnly),"Auto Eye mapped net readback");
      const auto bytes=file.readAll();
      check(bytes.contains(k?"# victim_id,\"aggressor\"":"# victim_id,\"victim\"") &&
            bytes.contains("# input_mode,AUTO_PREVIEW_ASSUMED"),
            "Auto Eye mapped net provenance mismatch");
      multiHeight[k]=eyeHeightFromCsv(bytes);
      eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
      check(eyeAnalysisWindow->status()==S::Warning,"Auto Eye mapped net manual replay failed");
      const auto replayPath=ildDir.filePath(QStringLiteral("eye-manual-net-%1.csv").arg(k));
      check(saveEyeCsv(eyeAnalysisWindow,replayPath),"Auto Eye mapped net replay export");
      sameNumericalCsv(autoPath,replayPath,"Time_ps,TX_mV,RX_mV,Impulse_Unit,Unit_Pulse");
    };
    for(int k=0;k<2;++k) checkMappedEyeNet(k);
    check(multiHeight[0]>0 && std::abs(multiHeight[1]-.5*multiHeight[0])<1e-6,
          "Auto Eye same-file two-net independent gain-ratio oracle");

    // 012_52: real no-DC Touchstone -> verified mapped source -> preview/manual,
    // explicit modal cancellation and acceptance, blocked results never export.
    auto setLowSource=[&](double start,int maxGhz=16) {
      const QString key=QString::number(start,'f',0)+QStringLiteral("-")+QString::number(maxGhz);
      const auto path=si::pathFromUtf8(ildDir.filePath("dc-"+key+".s2p").toStdString());
      {
        std::ofstream out(path);out<<std::setprecision(17)<<"# Hz S RI R 50\n";
        for(double f:{start,2*start,3*start})
          out<<f<<" 0 0 0.5 0 0.5 0 0 0\n";
        for(int i=1;i<=maxGhz;++i)
          out<<i*1e9<<" 0 0 0.5 0 0.5 0 0 0\n";
      }
      auto low=si::Cache::open(path,
        si::pathFromUtf8(ildDir.filePath("dc-cache-"+key).toStdString()),nullptr,true);
      auto ctx=numericContext;
      ctx.sources[0].sha256=QString::fromStdString(low->meta().sha256);
      ctx.sources[0].revision="DC fixture "+key;
      const auto revision=ctx.sources[0].revision.toStdString();
      const IldSourceInput fixture{low,{channel},revision,low->meta().sha256,1,1};
      manager.setEyeSourceProvider([fixture](int index) -> std::optional<IldSourceInput> {
        return index==0 ? std::optional<IldSourceInput>{fixture} : std::optional<IldSourceInput>{};
      });
      manager.setContext(ctx);
    };
    // A 5 GHz source resolves 10/3 Gbps; editing only the threshold
    // must not round the auto-seeded rate or reference frequency.
    setLowSource(1000,5);
    preview->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning,"Fractional-rate automatic Eye failed");
    const auto exactAuto=ildDir.filePath("eye-fractional-auto.csv");
    check(saveEyeCsv(eyeAnalysisWindow,exactAuto),"Fractional-rate Auto CSV missing");
    auto fieldFromCsv=[](const QString &path,const QByteArray &key) {
      QFile file(path);check(file.open(QIODevice::ReadOnly),"Fractional-rate CSV read");
      const auto bytes=file.readAll();const auto at=bytes.indexOf(key);
      check(at>=0,"Fractional-rate metadata missing");
      return bytes.mid(at+key.size()).split('\n').front().trimmed();
    };
    const auto autoRate=fieldFromCsv(exactAuto,"# bit_rate_gbps,");
    check(std::abs(autoRate.toDouble()-10.0/3.0)<1e-14,"Auto rate oracle");
    auto *threshold=eyeAnalysisWindow->findChild<QLineEdit *>("eyeRxThresholdMv");
    check(threshold,"Manual threshold control missing");
    threshold->setText("10");
    eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning,"Partial manual edit failed");
    const auto exactManual=ildDir.filePath("eye-fractional-manual.csv");
    check(saveEyeCsv(eyeAnalysisWindow,exactManual) &&
          fieldFromCsv(exactManual,"# bit_rate_gbps,")==autoRate &&
          fieldFromCsv(exactManual,"# reference_frequency_ghz,")==
            fieldFromCsv(exactAuto,"# reference_frequency_ghz,") &&
          fieldFromCsv(exactManual,"# rx_threshold_mv,").toDouble()==10 &&
          fieldFromCsv(exactManual,"# algorithm_version,")==fieldFromCsv(exactAuto,"# algorithm_version,") &&
          fieldFromCsv(exactManual,"# fourier_interpolation_factor,")==fieldFromCsv(exactAuto,"# fourier_interpolation_factor,") &&
          fieldFromCsv(exactManual,"# width_resolution_ui,")==fieldFromCsv(exactAuto,"# width_resolution_ui,"),
          "Auto/manual export provenance or numerical settings diverged");

    setLowSource(1000);
    preview->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning && metrics->text().contains("EXTRAPOLATED DC"),
          "1 kHz preview without DC must run automatically");
    const auto lowCsv=ildDir.filePath("dc-1k.csv"),lowPng=ildDir.filePath("dc-1k.png");
    check(saveEyeCsv(eyeAnalysisWindow,lowCsv)&&saveEyePng(eyeAnalysisWindow,lowPng),"conditioned exports");
    QFile lowRead(lowCsv);check(lowRead.open(QIODevice::ReadOnly),"DC CSV read");
    const auto lowBytes=lowRead.readAll();
    check(lowBytes.contains("# effective_start_hz,1000") &&
          lowBytes.contains("# dc_status,\"EXTRAPOLATED DC\"") &&
          lowBytes.contains("# dc_acknowledged,false"),"DC CSV provenance");
    const QImage lowImage(lowPng);
    check(lowImage.text("DCStatus")=="EXTRAPOLATED DC" &&
          lowImage.text("EffectiveStartHz")=="1000","DC PNG provenance");
    auto eyeMetadata=[&](const QByteArray &key) {
      const QByteArray prefix="# "+key+",";
      const auto at=lowBytes.indexOf(prefix);
      check(at>=0,"Eye export metadata key missing");
      QByteArray value=lowBytes.mid(at+prefix.size()).split('\n').front().trimmed();
      if(value.size()>=2 && value.front()=='"' && value.back()=='"')
        value=value.mid(1,value.size()-2).replace("\"\"", "\"");
      return value;
    };
    check(eyeMetadata("application_version")==QByteArray(si::version) &&
          eyeMetadata("algorithm_name")=="Phase-preserving deterministic NRZ Eye" &&
          eyeMetadata("algorithm_version")=="031_02-sub-sample-phase-aware-v1" &&
          eyeMetadata("rx_linear_range_validation_status")=="PASS",
          "Eye CSV application/algorithm/RX validation provenance incorrect");
    const auto exportFftLength=eyeMetadata("fft_length").toULongLong();
    const auto originalSamples=eyeMetadata("original_samples_per_ui").toULongLong();
    const auto interpolationFactor=eyeMetadata("fourier_interpolation_factor").toULongLong();
    const auto interpolatedSamples=eyeMetadata("interpolated_samples_per_ui").toULongLong();
    check((exportFftLength<=32768 && interpolationFactor==32) ||
          (exportFftLength==65536 && interpolationFactor==16),
          "Eye export did not record the actual Core Fourier interpolation factor");
    check(interpolatedSamples==originalSamples*interpolationFactor &&
          std::abs(eyeMetadata("width_resolution_ui").toDouble()-
                   eyeMetadata("interpolation_grid_interval_ui").toDouble())<1e-16 &&
          std::abs(eyeMetadata("original_grid_interval_ui").toDouble()-
                   1.0/double(originalSamples))<1e-15,
          "Eye export grid metadata does not distinguish original and interpolated grids");
    const bool phaseApplied=eyeMetadata("phase_aware_interpolation_applied")=="true";
    const bool complexFallback=eyeMetadata("complex_linear_fallback_used")=="true";
    check(phaseApplied!=complexFallback,
          "Eye export phase-aware and complex-linear fallback flags are inconsistent");
    if(phaseApplied) check(eyeMetadata("actual_interpolation_delay_ps")!="NOT_APPLIED",
                           "Applied phase-aware delay was reported as not applied");
    else check(eyeMetadata("actual_interpolation_delay_ps")=="NOT_APPLIED",
               "Non-applied interpolation delay was confused with a numeric zero");
    const char *commonKeys[]={
      "application_version","source_sha256","revision","mapping_identity","settings_identity",
      "algorithm_name","algorithm_version","fft_length","original_samples_per_ui",
      "original_sample_interval_ps","original_grid_interval_ui","fourier_interpolation_factor",
      "interpolated_samples_per_ui","interpolation_grid_interval_ui","interpolation_grid_interval_ps",
      "width_resolution_ui","eye_width_calculation_method","threshold_crossing_method",
      "phase_aware_interpolation_applied","actual_interpolation_delay_ps","phase_slope_delay_ps",
      "complex_linear_fallback_used","analysis_frequency_cap_ghz","original_rx_min_mv",
      "original_rx_max_mv","interpolated_rx_min_mv","interpolated_rx_max_mv",
      "rx_linear_range_validation_status","workspace_generation","mapping_generation"
    };
    for(const char *key:commonKeys)
      check(lowImage.text(QString::fromLatin1(key)).toUtf8()==eyeMetadata(key),
            "CSV and PNG common Eye metadata differ");
    const QString guiGrid=QString::number(eyeMetadata("interpolation_grid_interval_ui").toDouble(),'g',12);
    check(metrics->text().contains("031_02-sub-sample-phase-aware-v1") &&
          metrics->text().contains(guiGrid) &&
          metrics->text().contains(QString::number(interpolatedSamples)),
          "GUI Eye diagnostics differ from Core/CSV/PNG interpolation metadata");
    // Explicitly restore the manual NRZ settings for this source.
    mode->setCurrentIndex(1);
    baud->setValue(4.5);reference->setValue(2.25);analysisStopFrequencyControl->setValue(10);
    check(std::abs(baud->value()-4.5)<1e-9 && std::abs(reference->value()-2.25)<1e-9,
          "explicit manual DC fixture rate");
    for(int i=0;i<electricalNames.size();++i)
      eyeAnalysisWindow->findChild<QLineEdit *>(electricalNames[i])->setText(electricalValues[i]);
    eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Warning && metrics->text().contains("EXTRAPOLATED DC"),
          "manual Eye must use same DC policy");
    setLowSource(10001);
    const auto checkDcConsent = [&](bool accept) {
      preview->click();
      QPointer<QDialog> prompt;
      check(pumpUntil([&] {
        prompt=eyeAnalysisWindow->findChild<QDialog *>(QStringLiteral("eyeDcConsentDialog"));
        return prompt && prompt->isVisible();
      }),"10 kHz+ preview must request consent within bounded time");
      auto *buttons=prompt->findChild<QDialogButtonBox *>();
      check(buttons,"DC consent buttons missing");
      auto *button=buttons->button(accept?QDialogButtonBox::Ok:QDialogButtonBox::Cancel);
      check(button,"DC consent action missing");
      button->click();
      check(pumpUntil([&] {
        return eyeAnalysisWindow->status()==(accept?S::Warning:S::Cancelled) && manager.scheduler().inFlight()==0;
      }),"DC consent decision did not complete within bounded time");
      check(pumpUntil([&]{
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        return prompt.isNull();
      }),"DC consent dialog not retired");
      if(accept) {
        check(eyeAnalysisWindow->status()==S::Warning && saveEyeCsv(eyeAnalysisWindow,ildDir.filePath("dc-ack.csv")),
              "accepted DC warning must run");
        QFile accepted(ildDir.filePath("dc-ack.csv"));
        check(accepted.open(QIODevice::ReadOnly)&&accepted.readAll().contains("# dc_acknowledged,true"),
              "DC consent export provenance");
      } else check(eyeAnalysisWindow->status()==S::Cancelled && !saveEyeCsv(eyeAnalysisWindow,ildDir.filePath("dc-cancel.csv")),
                   "cancelled DC warning cannot export");
    };
    for(bool accept:{false,true}) checkDcConsent(accept);
    // Changing the immutable source while consent is pending must dismiss it;
    // an old confirmation cannot launch analysis on the new source.
    preview->click();
    QPointer<QDialog> stalePrompt;
    check(pumpUntil([&]{
      stalePrompt=eyeAnalysisWindow->findChild<QDialog *>(QStringLiteral("eyeDcConsentDialog"));
      return stalePrompt && stalePrompt->isVisible();
    }),"pending DC confirmation missing");
    setLowSource(100000);
    check(pumpUntil([&]{
          QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
          return stalePrompt.isNull();
        }) &&
          !saveEyeCsv(eyeAnalysisWindow,ildDir.filePath("dc-stale-consent.csv")),
          "source change retained DC consent or allowed export");
    preview->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Error && !saveEyeCsv(eyeAnalysisWindow,ildDir.filePath("dc-blocked.csv")) &&
          !saveEyePng(eyeAnalysisWindow,ildDir.filePath("dc-blocked.png")),"100 kHz must block preview and exports");
    eyeAnalysisWindow->runButton()->click();drain(manager.scheduler());
    check(eyeAnalysisWindow->status()==S::Error && !saveEyeCsv(eyeAnalysisWindow,ildDir.filePath("dc-blocked-manual.csv")),
          "100 kHz must block manual Eye");


    // 032_11: permanent actual-file regression derived from the 032_05
    // independent audit fixture. Explicit cases exercise both interpolation
    // branches and all supported requested grid dimensions without a patch.
    {
      using namespace si::channel;
      struct ExportCase {
        int fft, samples;
        double delayPs, rateGbps, capGhz;
        bool phaseAware, automatic;
      };
      const ExportCase cases[]={
        {8192,32,253.125,4.5,10,true,true},
        {8192,32,253.125,4.5,10,true,false},
        {32768,32,253.125,4.5,10,true,false},
        {65536,32,253.125,4.5,10,true,false},
        {65536,128,253.125,4.5,10,true,false},
        {8192,16,0,4.5,10,true,false},
        {32768,64,0,4.5,10,true,false},
        {8192,8,0,4,16,false,false}
      };
      const auto readBytes=[](const QString &name) {
        QFile file(name);
        check(file.open(QIODevice::ReadOnly),"032_11 export readback failed");
        return file.readAll();
      };
      auto number=[](double value) {return QString::number(value,'g',17).toStdString();};
      int caseIndex=0;
      for(const auto &c:cases) {
        const auto stem=QStringLiteral("03211-export-%1").arg(caseIndex++);
        std::cout<<"032_11_CASE fft="<<c.fft<<" samples="<<c.samples
                 <<" delay_ps="<<c.delayPs<<" automatic="<<c.automatic<<std::endl;
        const auto path=si::pathFromUtf8(ildDir.filePath(stem+".s2p").toStdString());
        {
          std::ofstream out(path);
          out<<std::setprecision(17)<<"# Hz S RI R 50\n";
          for(int k=0;k<=160;++k) {
            const double f=k*1e8;
            const double angle=-2.*std::acos(-1.)*f*c.delayPs*1e-12;
            const double re=.5*std::cos(angle),im=.5*std::sin(angle);
            out<<f<<" 0 0 "<<re<<' '<<im<<' '<<re<<' '<<im<<" 0 0\n";
          }
          check(bool(out),"032_11 analytic delay fixture write failed");
        }
        const auto originalSha=si::sha256File(path);
        auto delayed=si::Cache::open(path,
            si::pathFromUtf8(ildDir.filePath(stem+"-cache").toStdString()),nullptr,true);
        auto ctx=numericContext;
        ctx.sources[0].sha256=QString::fromStdString(originalSha);
        ctx.sources[0].revision=stem;
        ctx.protectedPaths.push_back(path);
        const IldSourceInput fixture{delayed,{channel},stem.toStdString(),originalSha,1,1};
        manager.setEyeSourceProvider([fixture](int index)->std::optional<IldSourceInput> {
          return index==0?std::optional<IldSourceInput>{fixture}:std::optional<IldSourceInput>{};
        });
        manager.setContext(ctx);
        eyeDirection->setCurrentIndex(0);
        // Expected input is independently specified, not reconstructed from
        // the export. Use the same physical source through the Core adapter.
        EyeSettings expected;
        expected.mode=EyeMode::SingleEnded;
        expected.pattern=EyePattern::Prbs7;
        expected.bitRateHz=c.rateGbps*1e9;
        expected.referenceFrequencyHz=expected.bitRateHz/2;
        expected.analysisStopHz=c.capGhz*1e9;
        expected.fftLength=size_t(c.fft);
        expected.samplesPerUI=size_t(c.samples);
        expected.electrical={-0.2,0.2,50,50,0,-1,1};
        const auto snapshot=SourceSnapshot::capture(delayed,{channel},stem.toStdString(),1,1);
        const auto trace=extract(snapshot,channel.id,si::Metric::IL,false);
        const auto core=calculateEye(trace,expected);
        check(core.usable(),"032_11 independent Core calculation failed");
        const auto &d=*core.value;
        const auto factor=c.fft==65536?16:32;
        check(d.fftLength==size_t(c.fft) && d.originalSamplesPerUI==size_t(c.samples) &&
              d.fourierInterpolationFactor==size_t(factor) &&
              d.phaseAwareInterpolationUsed==c.phaseAware &&
              d.complexLinearFallbackUsed!=c.phaseAware && d.rxLinearRangeValidated &&
              d.phaseSlopeDelaySeconds.has_value(),
              "032_11 Core grid or phase branch differs from fixture oracle");
        check(std::abs(*d.phaseSlopeDelaySeconds*1e12-c.delayPs)<1e-5 &&
              (!c.phaseAware || std::abs(d.interpolationDelaySeconds*1e12-c.delayPs)<1e-5),
              "032_11 Core delay differs from analytic fixture");
        gui03213::Sample calculation("eye_"+std::to_string(c.fft)+"_"+std::to_string(c.samples)+(c.automatic?"_auto":"_manual"));
        if(c.automatic) {
          preview->click();
        } else {
          mode->setCurrentIndex(1);
          baud->setValue(c.rateGbps);
          reference->setValue(c.rateGbps/2);
          analysisStopFrequencyControl->setValue(c.capGhz);
          fftLength->setCurrentText(QString::number(c.fft));
          samplesPerUi->setCurrentText(QString::number(c.samples));
          pattern->setCurrentIndex(0);
          const QStringList fields={"-200","200","50","50","0","-1000","1000"};
          for(int i=0;i<electricalNames.size();++i)
            eyeAnalysisWindow->findChild<QLineEdit *>(electricalNames[i])->setText(fields[i]);
          eyeAnalysisWindow->runButton()->click();
        }
        check(pumpUntil([&]{return manager.scheduler().inFlight()==0;},20000),
              "032_11 GUI worker timed out");
        calculation.finish();
        check(eyeAnalysisWindow->status()==S::Warning,"032_11 GUI calculation failed");
        const auto csv=ildDir.filePath(stem+".csv"),png=ildDir.filePath(stem+".png");
        check(gui03213::measure("eye_csv_"+std::to_string(c.fft)+"_"+std::to_string(c.samples),[&]{return saveEyeCsv(eyeAnalysisWindow,csv);}) && gui03213::measure("eye_png_"+std::to_string(c.fft)+"_"+std::to_string(c.samples),[&]{return saveEyePng(eyeAnalysisWindow,png);}),
              "032_11 actual CSV/PNG export failed");
        const auto bytes=readBytes(csv);
        // 032_13: independently read every numeric row of the maximum grid.
        // The writer may choose a different round-trip decimal representation,
        // but row order, count, units and binary64 values must remain intact.
        if(c.fft==65536 && !c.automatic) {
          const auto rows=bytes.split('\n');
          qsizetype line=0;
          while(line<rows.size() && rows[line].startsWith("# "))++line;
          check(line<rows.size() && rows[line++].trimmed()=="Time_ps,TX_mV,RX_mV,Impulse_Unit,Unit_Pulse",
                "032_13 waveform header changed");
          auto compare=[](const QByteArray &field,double expected) {
            bool ok=false;
            const auto actual=field.trimmed().toDouble(&ok);
            // Independent Core inputs use the same resolved settings; permit
            // a narrow numerical tolerance for any adapter rounding.
            check(ok && std::isfinite(actual) && std::isfinite(expected) &&
                  std::abs(actual-expected)<=1e-12*std::max(1.,std::abs(expected)),
                  "032_13 waveform numerical field changed");
            bool legacyOk=false;
            const auto legacy=QString::number(actual,'g',17).toDouble(&legacyOk);
            check(legacyOk && si::exactValue(legacy, actual),"032_13 numeric round-trip failed");
          };
          for(size_t i=0;i<d.timeSeconds.size();++i) {
            check(line<rows.size(),"032_13 missing waveform row");
            const auto cells=rows[line++].split(',');
            check(cells.size()==5,"032_13 waveform column count changed");
            compare(cells[0],d.timeSeconds[i]*1e12);
            compare(cells[1],d.transmittedV[i]*1000);
            compare(cells[2],d.receivedV[i]*1000);
            compare(cells[3],d.impulse.values[i]);
            compare(cells[4],d.unitPulse.values[i]);
          }
          check(line<rows.size() && rows[line++].trimmed()=="Overlay_Index,Phase_UI,Received_mV",
                "032_13 overlay header changed");
          for(size_t k=0;k<d.overlayV.size();++k) {
            for(size_t i=0;i<d.overlayV[k].size();++i) {
              check(line<rows.size(),"032_13 missing overlay row");
              const auto cells=rows[line++].split(',');
              check(cells.size()==3 && cells[0]==QByteArray::number(qulonglong(k)),
                    "032_13 overlay index/columns changed");
              compare(cells[1],d.overlayPhaseUI[i]);
              compare(cells[2],d.overlayV[k][i]*1000);
            }
          }
          check(line+1==rows.size() && rows[line].isEmpty(),"032_13 unexpected extra/missing rows");
        }
        const QImage image(png);
        check(!image.isNull(),"032_11 exported PNG cannot be decoded");
        QMap<QByteArray,QByteArray> parsed;
        for(const auto &line:bytes.split('\n')) {
          if(!line.startsWith("# "))break;
          const auto comma=line.indexOf(',');
          check(comma>2,"032_11 malformed CSV metadata");
          const auto key=line.mid(2,comma-2);
          auto value=line.mid(comma+1).trimmed();
          if(value.size()>=2 && value.front()=='"' && value.back()=='"')
            value=value.mid(1,value.size()-2).replace("\"\"","\"");
          check(!parsed.contains(key),"032_11 duplicate CSV metadata");
          parsed.insert(key,value);
        }
        auto field=[&](const char *key) {
          check(parsed.contains(key),"032_11 missing CSV metadata");
          return parsed.value(key);
        };
        auto equal=[&](const char *key,const std::string &value) {
          if(field(key)!=QByteArray::fromStdString(value))
            throw std::runtime_error(std::string("032_11 unexpected export field: ")+key);
        };
        auto close=[&](const char *key,double value,double tolerance) {
          bool ok=false;
          const double actual=field(key).toDouble(&ok);
          if(!ok || !std::isfinite(actual) || std::abs(actual-value)>tolerance)
            throw std::runtime_error(std::string("032_11 numeric export mismatch: ")+key);
        };
        for(const char *key:commonKeys) {
          check(image.textKeys().contains(QString::fromLatin1(key)),
                "032_11 missing PNG metadata");
          check(image.text(QString::fromLatin1(key)).toUtf8()==field(key),
                "032_11 CSV/PNG common metadata mismatch");
        }
        equal("application_version",si::version);
        equal("algorithm_name",std::string(kEyeAlgorithmName));
        equal("algorithm_version",std::string(kEyeAlgorithmVersion));
        equal("algorithm_name",d.provenance.algorithm);
        equal("algorithm_version",d.provenance.version);
        equal("fft_length",std::to_string(c.fft));
        equal("original_samples_per_ui",std::to_string(c.samples));
        equal("fourier_interpolation_factor",std::to_string(factor));
        equal("interpolated_samples_per_ui",std::to_string(c.samples*factor));
        close("original_grid_interval_ui",1./c.samples,1e-15);
        close("original_sample_interval_ps",1e12/(expected.bitRateHz*c.samples),1e-10);
        close("interpolation_grid_interval_ui",1./(c.samples*factor),1e-15);
        close("width_resolution_ui",d.interpolationGridIntervalUI,1e-15);
        close("interpolation_grid_interval_ps",1e12/(expected.bitRateHz*c.samples*factor),1e-10);
        close("interpolation_grid_interval_ps",d.interpolationGridIntervalSeconds*1e12,1e-10);
        close("analysis_frequency_cap_ghz",c.capGhz,1e-12);
        equal("eye_width_calculation_method",d.eyeWidthCalculationMethod);
        equal("threshold_crossing_method",d.thresholdCrossingMethod);
        equal("phase_aware_interpolation_applied",c.phaseAware?"true":"false");
        equal("complex_linear_fallback_used",c.phaseAware?"false":"true");
        if(c.phaseAware) {
          close("actual_interpolation_delay_ps",c.delayPs,1e-5);
          close("actual_interpolation_delay_ps",d.interpolationDelaySeconds*1e12,1e-5);
        } else equal("actual_interpolation_delay_ps","NOT_APPLIED");
        close("phase_slope_delay_ps",c.delayPs,1e-5);
        close("phase_slope_delay_ps",*d.phaseSlopeDelaySeconds*1e12,1e-5);
        close("original_rx_min_mv",d.minimumReceivedV*1000,1e-8);
        close("original_rx_max_mv",d.maximumReceivedV*1000,1e-8);
        close("interpolated_rx_min_mv",d.minimumInterpolatedReceivedV*1000,1e-8);
        close("interpolated_rx_max_mv",d.maximumInterpolatedReceivedV*1000,1e-8);
        close("eye_width_ui",d.eyeWidthUI,1e-10);
        close("eye_height_mv",d.eyeHeightV*1000,1e-8);
        equal("rx_linear_range_validation_status","PASS");
        equal("source_sha256",originalSha);
        equal("revision",stem.toStdString());
        equal("mapping_identity",snapshot.identity().mappingIdentity);
        equal("workspace_generation","1");
        equal("mapping_generation","1");
        const auto &e=expected.electrical;
        const auto settingsIdentity="victim_hex="+QByteArray::fromStdString(channel.id).toHex().toStdString()+
          "|reverse=0|mode="+std::to_string(int(expected.mode))+
          "|pattern="+std::to_string(int(expected.pattern))+
          "|rate_hz="+number(expected.bitRateHz)+"|reference_hz="+number(expected.referenceFrequencyHz)+
          "|cap_hz="+number(expected.analysisStopHz)+"|fft="+std::to_string(c.fft)+
          "|samples_per_ui="+std::to_string(c.samples)+"|tx_low_v="+number(e.txLowV)+
          "|tx_high_v="+number(e.txHighV)+"|tx_ohm="+number(e.txSourceOhm)+
          "|rx_ohm="+number(e.rxTerminationOhm)+"|threshold_v="+number(e.rxThresholdV)+
          "|rx_min_v="+number(e.rxInputMinimumV)+"|rx_max_v="+number(e.rxInputMaximumV)+
          "|dc_consent=0|bits="+(c.automatic?"|AUTO_PREVIEW_ASSUMED_MATCHED_400mVpp":"|MANUAL");
        equal("settings_identity",settingsIdentity);
        // A failed export to a protected input and a stale export to an
        // existing result must leave the original files byte-identical.
        const auto sourceName=QString::fromStdString(si::utf8(path));
        check(gui03213::measure("eye_csv_protected_failure",[&]{return !saveEyeCsv(eyeAnalysisWindow,sourceName);}) &&
              gui03213::measure("eye_png_protected_failure",[&]{return !saveEyePng(eyeAnalysisWindow,sourceName);}) &&
              si::sha256File(path)==originalSha,"032_11 protected source changed");
        const auto pngBytes=readBytes(png);
        // Qualify all required grids in multi-view as well as the original single view.
        if((c.fft==8192 && c.samples==32) || (c.fft==32768 && c.samples==64) ||
           (c.fft==65536 && (c.samples==32 || c.samples==128))) {
          eyeView->setCurrentIndex(3);
          const auto multiPath=ildDir.filePath(stem+"-03215-multi.png");
          check(gui03213::measure("eye_png_multi_"+std::to_string(c.fft)+"_"+std::to_string(c.samples)+(c.automatic?"_auto":"_manual"),
                [&]{return saveEyePng(eyeAnalysisWindow,multiPath);}),"032_15 multi-grid completion failed");
          QImage multiGrid(multiPath);
          check(!multiGrid.isNull() && multiGrid.width()==1200 && multiGrid.text("PlotView")=="3" &&
                multiGrid.text("SourceSHA256")==QString::fromStdString(originalSha),"032_15 multi-grid identity");
          eyeView->setCurrentIndex(0);
        }
        // Hold a CSV across a same-input recalculation: the immutable
        // accepted result must remain the file's sole source of provenance.
        if(c.fft==65536 && c.samples==128 && !c.automatic) {
          const auto heldPath=ildDir.filePath("03216a-recalculated.csv");
          auto arrived=std::make_shared<std::atomic_bool>(false);
          auto release=std::make_shared<std::atomic_bool>(false);
          auto done=std::make_shared<std::optional<ExportOutcome>>();
          const auto gate=[arrived,release](ExportStage stage) {
            if(stage!=ExportStage::BeforeCommit)return;
            arrived->store(true);
            QElapsedTimer deadline;deadline.start();
            while(!release->load() && deadline.elapsed()<5000)QThread::msleep(2);
          };
          const auto callback=[done](const ExportOutcome &o){*done=o;};
          check(eyeAnalysisWindow->startEyeCsvExport(heldPath,callback,gate),"032_16A held CSV request");
          check(pumpUntil([&]{return arrived->load();},15000),"032_16A held CSV gate");
          eyeAnalysisWindow->runButton()->click();
          release->store(true);
          check(pumpUntil([&]{return done->has_value() && manager.scheduler().inFlight()==0;},20000) &&
                (*done)->status==ExportStatus::Saved && readBytes(heldPath)==bytes,
                "032_16A recalculation changed accepted CSV snapshot");
          check(eyeAnalysisWindow->status()==S::Warning,"032_16A recalculation recovery");
          done->reset();arrived->store(false);release->store(false);
          check(eyeAnalysisWindow->startEyeCsvExport(heldPath,callback,gate),"032_16A settings invalidation request");
          check(pumpUntil([&]{return arrived->load();},15000),"032_16A settings invalidation gate");
          baud->setValue(c.rateGbps+0.1);
          release->store(true);
          check(pumpUntil([&]{return done->has_value();},15000) &&
                (*done)->status==ExportStatus::Cancelled && readBytes(heldPath)==bytes,
                "032_16A settings invalidation changed original CSV");
        } else baud->setValue(c.rateGbps+0.1);
        check(eyeAnalysisWindow->status()==S::Stale &&
              !saveEyeCsv(eyeAnalysisWindow,csv) && !saveEyePng(eyeAnalysisWindow,png) &&
              readBytes(csv)==bytes && readBytes(png)==pngBytes,
              "032_11 failed stale export changed previous result files");
        if(c.fft==65536 && c.samples==128 && !c.automatic) {
          baud->setValue(c.rateGbps);
          gui03213::Sample cancelLaunch("eye_max_run_and_cancel");
          eyeAnalysisWindow->runButton()->click();
          check(manager.scheduler().inFlight()>0 && eyeAnalysisWindow->cancelButton()->isEnabled(),
                "032_13 maximum Eye cancellation was not exercised");
          gui03213::measure("eye_max_cancel_request_to_drain",[&]{
            eyeAnalysisWindow->cancelButton()->click();
            drain(manager.scheduler());
          });
          cancelLaunch.finish();
          check(eyeAnalysisWindow->status()==S::Cancelled,
                "032_13 cancelled maximum Eye run published a result");
        }
        std::cout<<std::setprecision(17)<<"032_11_EXPORT_PASS fft="<<c.fft
                 <<" samples="<<c.samples<<" factor="<<factor
                 <<" grid_ui="<<field("interpolation_grid_interval_ui").constData()
                 <<" grid_ps="<<field("interpolation_grid_interval_ps").constData()
                 <<" phase_aware="<<c.phaseAware
                 <<" actual_delay_ps="<<field("actual_interpolation_delay_ps").constData()
                 <<" slope_delay_ps="<<field("phase_slope_delay_ps").constData()
                 <<" mode="<<(c.automatic?"AUTO":"MANUAL")<<std::endl;
        // Manager context retirement (File > New uses this path) and window closure.
        if(c.fft==8192 && c.samples==8) {
          baud->setValue(c.rateGbps);
          eyeAnalysisWindow->runButton()->click();
          check(pumpUntil([&]{return manager.scheduler().inFlight()==0;},20000) &&
                eyeAnalysisWindow->status()==S::Warning,"032_15 recovery before lifecycle test");
          eyeView->setCurrentIndex(3);
          const auto contextPath=ildDir.filePath("03215-context-cancel.png");
          std::optional<ExportOutcome> contextDone;
          gui03213::Sample contextSample("eye_png_context_cancel");
          check(eyeAnalysisWindow->startEyePngExport(contextPath,[&](const ExportOutcome &o){contextDone=o;}),
                "032_15 context request failed");
          manager.setContext(ctx);
          check(pumpUntil([&]{return contextDone.has_value();},15000) &&
                contextDone->status==ExportStatus::Cancelled && !QFile::exists(contextPath),
                "032_15 context cancellation failed");
          contextSample.finish();
          eyeAnalysisWindow->runButton()->click();
          check(pumpUntil([&]{return manager.scheduler().inFlight()==0;},20000) &&
                eyeAnalysisWindow->status()==S::Warning,"032_15 context recovery failed");
          const auto closePath=ildDir.filePath("03215-close-cancel.png");
          QPointer<AnalysisWindow> closing=eyeAnalysisWindow;
          auto callback=std::make_shared<bool>(false);
          gui03213::Sample closeSample("eye_png_close_cancel");
          check(eyeAnalysisWindow->startEyePngExport(closePath,[callback](const ExportOutcome &){*callback=true;}),
                "032_15 close request failed");
          manager.closeAllWindows();
          check(pumpUntil([&]{return !manager.scheduler().exportRunning() && !closing;},15000) &&
                !*callback && !QFile::exists(closePath),"032_15 closed window export callback or file");
          closeSample.finish();
          check(si::sha256File(path)==originalSha,"032_15 close changed source");
        }
      }
    }

    manager.setEyeSourceProvider({});

    manager.setIcnSourceProvider({});
    manager.setIldSourceProvider({});
    // Exercise repeated real window destruction/recreation and worker cleanup.
    // This verifies object lifetimes, not process RSS or physical GPU memory.
    manager.setContext(context());
    QElapsedTimer lifecycle; lifecycle.start();
    for(int cycle=0;cycle<3;++cycle) {
      for(int i=0;i<releaseFeatureCount;++i) {
        const auto feature=static_cast<Feature>(i);
        auto *window=manager.openWindow(feature);
        check(window && window->isVisible(),"Repeated feature window open failed");
        // 024_19-R1: controls omitted from a layout still require ownership.
        QPointer<QComboBox> hiddenAggressor(window->findChild<QComboBox *>("analysisAggressor"));
        check(hiddenAggressor && hiddenAggressor->isHidden() &&
              window->isAncestorOf(hiddenAggressor.data()),"Hidden aggressor has no window ownership");
        QPointer<QDoubleSpinBox> hiddenStart;
        if(feature==Feature::Eye) {
          for(auto *spin:hiddenAggressor->parentWidget()->findChildren<QDoubleSpinBox *>(QString(),Qt::FindDirectChildrenOnly)) {
            if(spin->isHidden() && spin->objectName().isEmpty()) {
              check(hiddenStart.isNull(),"Ambiguous hidden Eye start control");
              hiddenStart=spin;
            }
          }
          check(hiddenStart && hiddenStart->value()==0,"Hidden Eye start control has no window ownership");
        }
        QList<QPointer<QWidget>> ownedWidgets;
        for(auto *widget:window->findChildren<QWidget *>())ownedWidgets.append(QPointer<QWidget>(widget));
        check(window->startWork(slowWork(3)),"Repeated feature worker failed to start");
        if(cycle==1) {
          drain(manager.scheduler());
          check(window->status()==S::Valid,"Repeated completed worker did not publish");
        }
        QPointer<AnalysisWindow> dying(window);
        gui03213::Sample closeSample("analysis_window_close_"+std::to_string(i));
        window->close();
        check(pumpUntil([&]{
          QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
          return dying.isNull();
        }),"Repeated feature window retained deleted object");
        check(hiddenAggressor.isNull() && hiddenStart.isNull(),"Hidden analysis controls survived destruction");
        for(const auto &widget:ownedWidgets)
          check(widget.isNull(),"Analysis child widget survived destruction");
        drain(manager.scheduler());
        closeSample.finish();
        check(manager.existingWindow(feature)==nullptr,"Repeated feature registry retained window");
      }
    }
    std::cout << "012_61 feature_lifecycle_cycles=3 windows_closed="
              << 3*releaseFeatureCount << " elapsed_ms=" << lifecycle.elapsed()
              << " workers_remaining=" << manager.scheduler().inFlight() << std::endl;
    std::cout<<"032_15_FUNCTIONAL_ASSERTIONS_COMPLETE"<<std::endl;
    check(gui03213::withinBudget,"032_13 GUI measurement missing or exceeds stage limit");
    std::cout << "012_04/012_05/012_06 QT GUI, ILD and ICN workflow PASS\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr << "012_04 QT GUI/worker lifecycle FAIL: " << error.what() << '\n';
    return 1;
  }
}
