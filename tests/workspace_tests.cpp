#include "si/exact_value.hpp"
#include <QScreen>
#include "../src/gui/window_geometry.hpp"
#include "app.hpp"
#include "gui_responsiveness_03213.hpp"
#include "gui/theme_manager.hpp"
#include "../src/ui_language.hpp"
#include <QTextLayout>
#include <QGlyphRun>
#include <QTemporaryDir>
#include <QFileDialog>
#include <QToolButton>
#include <QPointer>
#include <iostream>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <thread>

// settle() cannot check its deadline while processEvents is inside exec().
// Bound this test process independently, even if the GUI thread stops.
// Record only static labels during measurement, with no timed log I/O.
class ModalDeadline final {
  std::promise<void> done;
  std::atomic<const char *> phase{"preparing import"};
  std::thread worker;
public:
  ModalDeadline() : worker([this, ready=done.get_future()] {
    if(ready.wait_for(std::chrono::seconds(60))==std::future_status::timeout) {
      std::fprintf(stderr,"workspace modal timeout, last phase: %s\n",phase.load());
      std::fflush(stderr);
      std::_Exit(EXIT_FAILURE);
    }
  }) {}
  void mark(const char *name) { phase.store(name); }
  void finish() {
    if(!worker.joinable()) return;
    done.set_value();
    worker.join();
  }
  ~ModalDeadline() { finish(); }
};
void applyCompactAnalysisSettings(MainWindow &window);
static void check(bool ok, const char *message) { if (!ok) throw si::Error(message); }
#include "display_probe.hpp"
static void fileDialogNavigationQualification(const QString &out) {
  using namespace sparamview::ui_language;
  QTemporaryDir fixture;
  check(fixture.isValid(),"File dialog fixture directory unavailable");
  QDir root(fixture.path());
  check(root.mkdir("child"),"File dialog child fixture creation failed");
  const QString child=root.filePath("child");
  const QStringList names={"backButton","forwardButton","toParentButton",
                           "newFolderButton","listModeButton","detailModeButton"};
  for(auto language:{Language::English,Language::Korean,Language::Japanese}) {
    setFrameworkLanguage(language);
    for(auto acceptMode:{QFileDialog::AcceptOpen,QFileDialog::AcceptSave}) {
      QFileDialog dialog(nullptr,menuText("Select Touchstone Files",language),child);
      dialog.setOption(QFileDialog::DontUseNativeDialog);
      dialog.setAcceptMode(acceptMode);
      dialog.setFileMode(acceptMode==QFileDialog::AcceptOpen?
                         QFileDialog::ExistingFiles:QFileDialog::AnyFile);
      dialog.setNameFilter(menuText("Touchstone (*.s*p *.ts)",language));
      dialog.resize(680,480);
      dialog.show();
      QApplication::processEvents();
      check(dialog.width()<=984 && dialog.height()<=688,"File dialog exceeds compact work area");
      QHash<QString,QToolButton *> controls;
      for(const auto &name:names) {
        auto *tool=dialog.findChild<QToolButton *>(name);
        check(tool && tool->isVisible(),"File navigation button missing");
        check(tool->size()==QSize(34,34) && tool->iconSize()==QSize(24,24),
              "File navigation icon or button size wrong");
        check(!tool->toolTip().isEmpty(),"File navigation tooltip missing");
        check(dialog.rect().contains(QRect(tool->mapTo(&dialog,QPoint(0,0)),tool->size())),
              "File navigation button clipped");
        for(auto mode:{QIcon::Normal,QIcon::Disabled}) {
          const auto bitmap=tool->icon().pixmap(QSize(24,24),2.0,mode,QIcon::Off);
          check(!bitmap.isNull() && bitmap.deviceIndependentSize()==QSizeF(24,24),
                "File navigation icon lacks high-DPI logical size");
          const auto pixels=bitmap.toImage();
          QRect ink;
          for(int y=0;y<pixels.height();++y)for(int x=0;x<pixels.width();++x)
            if(pixels.pixelColor(x,y).alpha()>128)ink=ink.united(QRect(x,y,1,1));
          check(ink.width()>=bitmap.devicePixelRatio()*12 &&
                ink.height()>=bitmap.devicePixelRatio()*12,
                "File navigation glyph drawn too small");
        }
        controls.insert(name,tool);
      }
      controls["listModeButton"]->click();
      check(dialog.viewMode()==QFileDialog::List,"List navigation action changed");
      controls["detailModeButton"]->click();
      check(dialog.viewMode()==QFileDialog::Detail,"Detail navigation action changed");
      check(dialog.directory().absolutePath()==QDir(child).absolutePath(),
            "File dialog initial directory changed");
      check(controls["toParentButton"]->isEnabled(),"Parent navigation disabled");
      controls["toParentButton"]->click();
      QApplication::processEvents();
      check(dialog.directory().absolutePath()==root.absolutePath(),"Parent navigation action failed");
      check(controls["backButton"]->isEnabled(),"Back navigation disabled");
      controls["backButton"]->click();
      QApplication::processEvents();
      check(dialog.directory().absolutePath()==QDir(child).absolutePath(),"Back navigation action failed");
      check(controls["forwardButton"]->isEnabled(),"Forward navigation disabled");
      controls["forwardButton"]->click();
      QApplication::processEvents();
      check(dialog.directory().absolutePath()==root.absolutePath(),"Forward navigation action failed");
      const auto file=QDir(out).filePath(QString("FileDialog_%1_%2.png")
                      .arg(code(language),acceptMode==QFileDialog::AcceptOpen?"open":"save"));
      check(dialog.grab().save(file),"File dialog screenshot failed");
      dialog.reject();
    }
  }
  setFrameworkLanguage(Language::English);
  // Normal workspace tool buttons must not inherit file dialog geometry.
  QToolButton ordinary;
  ordinary.show();QApplication::processEvents();
  check(ordinary.iconSize()!=QSize(24,24) || ordinary.size()!=QSize(34,34),
        "File dialog override leaked to ordinary toolbar");
}
static void localizationCatalogQualification() {
  using namespace sparamview::ui_language;
  QSet<QString> keys;
  static const QRegularExpression placeholder(QStringLiteral("%[1-9][0-9]?"));
  auto placeholders=[](const QString &source) {
    QStringList values;
    auto matches=placeholder.globalMatch(source);
    while(matches.hasNext()) values.append(matches.next().captured());
    values.sort();
    return values;
  };
  for(const auto &entry:catalogEntries()) {
    const QString en=QString::fromUtf8(entry.en),ko=QString::fromUtf8(entry.ko),ja=QString::fromUtf8(entry.ja);
    check(!en.trimmed().isEmpty() && !ko.trimmed().isEmpty() && !ja.trimmed().isEmpty(),"Empty localization catalog entry");
    check(!keys.contains(en),"Duplicate localization catalog source");
    keys.insert(en);
    check(placeholders(en)==placeholders(ko) && placeholders(en)==placeholders(ja),"Localization placeholder mismatch");
    check(menuText(en,Language::Korean)==ko && menuText(en,Language::Japanese)==ja,"Localization lookup mismatch");
  }
  // 016 deliberately deletes exactly these 14 obsolete Eye PHY profile
  // strings. Preserve the previous coverage floor for every other entry.
  const QStringList removedEyeProfileKeys={
    "PHY profile (example)","Example PHY profile, not compliance",
    "Unknown Eye profile",
    "MIPI D-PHY v2.1 HS needs differential mode and rate at or below 4.5 Gb/s",
    "LVDS/SLVS/SLVS-EC profile requires differential signaling",
    "MIPI D-PHY v2.1 HS (example, not compliance)",
    "DDR2 (user-qualified)","DDR3 (user-qualified)",
    "DDR4 (user-qualified)","DDR5 (user-qualified)",
    "LVDS (user-qualified)","SLVS (user-qualified)",
    "SLVS-EC (user-qualified)","Custom (user-qualified)"};
  for(const auto &removed:removedEyeProfileKeys)
    check(!keys.contains(removed),"Removed Eye profile localization key retained");
  check(keys.size()>=935-removedEyeProfileKeys.size(),
        "Localization catalog unexpectedly reduced beyond intentional Eye profile removal");
  for (auto language : {Language::Korean,Language::Japanese}) {
    for (const auto *source : {"Legacy Confirmed Mapping","PowerSI .DiffChannels / P/N Review","Mixed-Mode / P/N Review"})
      check(menuText(QString::fromUtf8(source),language)!=QString::fromUtf8(source),
            "Mapping provenance was not localized");
  }
  for (auto language : {Language::English,Language::Korean,Language::Japanese}) {
    check(menuText("Touchstone (*.s*p *.ts)",language).endsWith(" (*.s*p *.ts)"),
          "Localized Touchstone filter changed file patterns");
    check(menuText("SI Project (*.siproject)",language).endsWith(" (*.siproject)"),
          "Localized project filter changed file pattern");
    check(menuText("All files (*)",language).endsWith(" (*)"),
          "Localized all-files filter changed file pattern");
  }
  const QString wrapper="Saved mapping invalidated: source changed or stored ports are no longer valid. ";
  const QString evidence="Current source re-evaluated; previous mapping was discarded. ";
  const QString suffix=" User confirmed the signal type before Channel Mapping.";
  const QString type="Differential";
  const QString descriptor="Touchstone [Mixed-Mode Order] S/D/C descriptors declare %1. P/N membership and Near/Far direction are separate.";
  const QString raw=wrapper+evidence+descriptor.arg(type)+suffix;
  const QString opaque="C:/measurements/%1_日本語_한글.s36p";
  const QString portPrefix="Touchstone not found: ";
  for(const auto lang:{Language::English,Language::Korean,Language::Japanese}) {
    const QString expected=menuText(wrapper,lang)+menuText(evidence,lang)+menuText(descriptor,lang).arg(menuText(type,lang))+menuText(suffix,lang);
    check(diagnosticText(raw,lang)==expected,"Composite mapping diagnostic localization failed");
    check(diagnosticText(wrapper+portPrefix+opaque,lang)==menuText(wrapper,lang)+menuText(portPrefix,lang)+opaque,"Composite diagnostic changed opaque filename");
    check(diagnosticText(opaque,lang)==opaque,"Unknown diagnostic unexpectedly changed");
    const QString tdr="Nonuniform low-pass step; original frequency intervals; even-real DC extrapolation; Kaiser beta=%1; quadrature error=%2; interpolation sensitivity=%3. Preview; PowerSI/VNA correlation pending.";
    const QString singular=" Impedance display singular/out of range; rho retained; invalid ohm samples omitted.";
    check(diagnosticText(tdr.arg("6.000000","0.000001","0.000002")+singular,lang)==menuText(tdr,lang).arg("6.000000","0.000001","0.000002")+menuText(singular,lang),"Nonuniform TDR diagnostic mismatch");
    const QString preview="Preview Kaiser beta=%1; reference-tool release validation pending.";
    const QString dc="DC extrapolation and/or complex grid resampling used. ";
    check(diagnosticText(dc+preview.arg("6.000000"),lang)==menuText(dc,lang)+menuText(preview,lang).arg("6.000000"),"Preview TDR diagnostic mismatch");
    const QString load=" Load: %1; opposite end %2; all other physical ports reference matched.";
    const QString termination="P-N 100 ohm (floating)";
    check(diagnosticText(dc+preview.arg("6.000000")+load.arg(termination,"Far"),lang)==
          menuText(dc,lang)+menuText(preview,lang).arg("6.000000")+menuText(load,lang).arg(menuText(termination,lang),menuText("Far",lang)),"Composite TDR load note mismatch");
    check(diagnosticText(portPrefix+opaque+suffix,lang)==menuText(portPrefix,lang)+opaque+suffix,"Opaque path suffix unexpectedly translated");
    const QString fStart="frequency start %1 Hz requested, source starts at %2 Hz";
    const QString fStop="frequency stop %1 Hz requested, source ends at %2 Hz";
    const QString tStart="TDR start %1 s requested, first evaluated sample is %2 s";
    const QString tStop="TDR stop %1 s requested, computed window ends at %2 s";
    const QString range="Requested range incomplete: %1. Evaluated %2 to %3 %4.";
    const QString ng=" An evaluated limit violation was found, so verdict remains NG.";
    const QString na=" The evaluated portion did not fail, but the overall verdict is N/A.";
    const QStringList rawIssues={fStart.arg("1.000000e+03","1.000000e+06"),fStop.arg("2.000000e+10","1.000000e+10")};
    const QStringList expectedIssues={menuText(fStart,lang).arg("1.000000e+03","1.000000e+06"),menuText(fStop,lang).arg("2.000000e+10","1.000000e+10")};
    const auto rawRange=range.arg(rawIssues.join("; "),"1.000000e+06","1.000000e+10","Hz");
    const auto translatedRange=menuText(range,lang).arg(expectedIssues.join("; "),"1.000000e+06","1.000000e+10","Hz");
    check(diagnosticText(rawRange+ng,lang)==translatedRange+menuText(ng,lang),"Frequency coverage NG diagnostic mismatch");
    check(diagnosticText(rawRange+na,lang)==translatedRange+menuText(na,lang),"Frequency coverage N/A diagnostic mismatch");
    const QStringList tRaw={rawIssues.at(1),tStart.arg("1.000000e-12","2.000000e-12"),tStop.arg("3.000000e-09","2.000000e-09")};
    const QStringList tLocalized={expectedIssues.at(1),menuText(tStart,lang).arg("1.000000e-12","2.000000e-12"),menuText(tStop,lang).arg("3.000000e-09","2.000000e-09")};
    const auto tdrHead=dc+preview.arg("6.000000")+load.arg(termination,"Far");
    const auto translatedHead=menuText(dc,lang)+menuText(preview,lang).arg("6.000000")+menuText(load,lang).arg(menuText(termination,lang),menuText("Far",lang));
    check(diagnosticText(tdrHead+" "+range.arg(tRaw.join("; "),"2.000000e-12","2.000000e-09","s")+na,lang)==
          translatedHead+" "+menuText(range,lang).arg(tLocalized.join("; "),"2.000000e-12","2.000000e-09","s")+menuText(na,lang),"TDR composite coverage diagnostic mismatch");
    const QString limit="Frequency-dependent limit boundary/kink checks at %1 non-source point(s) use complex interpolation; redundant collinear limit points do not alter the evaluation grid.";
    const QString marker=" Manual marker values at non-source frequencies use complex interpolation for display only and do not change pass/fail.";
    check(diagnosticText(limit.arg("12")+" "+rawRange+ng+marker,lang)==menuText(limit,lang).arg("12")+" "+translatedRange+menuText(ng,lang)+menuText(marker,lang),"Combined limit, coverage and marker diagnostic mismatch");
    const auto unknown=range.arg("unknown clause","1","2","Hz");
    check(diagnosticText(unknown,lang)==unknown,"Unknown coverage clause should remain opaque");
  }
}
struct WorkspaceProbe {
 static void widgetOwnershipQualification() {
   QList<QPointer<QWidget>> tracked;
   {
     MainWindow w;
     QWidget *widgets[] = {w.search, w.channels, w.tdrLimit,
       w.terminationSummary, w.tdrReflection, w.manualMarkers, w.tabs,
       w.tdrView, w.plot, w.compareTable, w.resultsPanel, w.tableTextSize,
       w.table, w.progress};
     for (auto *widget : widgets) {
       check(widget && w.isAncestorOf(widget), "CodeQL widget missing MainWindow ownership");
       tracked.append(QPointer<QWidget>(widget));
     }
     check(w.tdrReflection->isHidden(), "TDR reflection state widget must remain hidden");
   }
   for (const auto &widget : tracked)
     check(widget.isNull(), "CodeQL widget survived MainWindow destruction");
   check(ss(QString()).empty(), "QString conversion lost empty return");
   const std::string utf8 = "\xED\x95\x9C\xE6\x97\xA5";
   check(ss(qs(utf8)) == utf8, "QString UTF-8 return mismatch");
   const std::string embedded("a\0b", 3);
   check(ss(qs(embedded)) == embedded, "QString conversion lost embedded NUL");
   stage("031_04 widget ownership and string return PASS");
 }
 static void stage(const char *name) { std::cerr << "WORKSPACE STAGE: " << name << std::endl; }
 static void widthDiagnostics(MainWindow &w,const char *phase) {
  // Query the layout tree, not only the outer window. A 49-pixel increase in
  // minimumSizeHint after focus changes is the native Cocoa failure signature.
  auto widget = [](const char *name,QWidget *v) {
    if (!v) return;
    std::cerr << " [" << name
              << ":hint=" << v->minimumSizeHint().width()
              << "x" << v->minimumSizeHint().height()
              << ",min=" << v->minimumWidth() << "x" << v->minimumHeight()
              << ",size=" << v->width() << "x" << v->height() << "]";
  };
  auto layout = [](const char *name,QLayout *v) {
    if (!v) return;
    std::cerr << " [" << name << ":min=" << v->minimumSize().width()
              << "x" << v->minimumSize().height()
              << ",hint=" << v->sizeHint().width() << "x" << v->sizeHint().height() << "]";
  };
  auto *left=w.horizontalSplit->widget(0);
  auto *right=w.horizontalSplit->widget(1);
  QLayout *rightLayout=right ? right->layout() : nullptr;
  auto *plotPage=w.tabs->widget(0);
  (void)plotPage;
  std::cerr << "WORKSPACE MINWIDTH PHASE=" << phase;
  widget("window",&w);
  widget("central",w.centralWidget());
  widget("split",w.horizontalSplit);
  widget("left",left);
  widget("right",right);
  widget("tabs",w.tabs);
  widget("plot",w.plot);
  widget("results",w.resultsPanel);
  widget("table",w.table);
  widget("summary",w.summary);
  widget("settings",w.settingsPanel);
  layout("root",w.centralWidget()?w.centralWidget()->layout():nullptr);
  layout("right-layout",rightLayout);
  for (const auto *name : {"workspaceToolbar", "workspaceGraphControls", "workspaceResultControls"}) {
    auto *strip=w.findChild<QScrollArea *>(name);
    layout(name,strip&&strip->widget()?strip->widget()->layout():nullptr);
  }
  std::cerr << std::endl;
 }
 static void assertCompactToolbar(MainWindow &w) {
   // QAction emits changed() on check state transitions. QToolButton may
   // replace manually assigned compact text with QAction::text() unless
   // iconText() is explicitly kept compact for both menu and toolbar usage.
   int located=0;
   for(auto *tool:w.findChildren<QToolButton*>()) {
     auto *action=tool->defaultAction();
     if(!action) continue;
     QString expected;
     if(action==w.workspaceActions[0]) expected="Split";
     else if(action==w.workspaceActions[1]) expected="Plot";
     else if(action==w.workspaceActions[2]) expected="Results";
     else if(action==w.channelsAction) expected="Channels";
     else if(action==w.settingsAction) expected="Settings";
     else if(action==w.fullscreenAction) expected="⛶";
     else continue;
     ++located;
     if(tool->text()!=expected) {
       std::cerr << "WORKSPACE TOOLBAR LABEL DRIFT: expected="
                 << expected.toStdString()
                 << " actual=" << tool->text().toStdString()
                 << " action=" << action->text().toStdString() << std::endl;
     }
     check(tool->text()==expected,"QAction changed compact toolbar button text");
   }
   check(located==6,"Expected all six compact workspace toolbar actions");
 }
 static void settle(MainWindow &w) {
  mapping03217a::Scope timing03217a("test_settle_inclusive");
  QElapsedTimer t; t.start();
  do { { mapping03217a::Scope pump("test_processEvents_inclusive");
          QApplication::processEvents(QEventLoop::AllEvents, 10); } QThread::msleep(1);
   check(t.elapsed() < 120000, "Workspace operation timed out");
  } while (w.busy || w.viewRunning || t.elapsed() < 200);
 }
 static QByteArray values(MainWindow &w) {
  QJsonArray a;
  for (auto&r:w.results) a.append(QJsonObject{{"channel",qs(r.channel)},{"revision",qs(r.revision)},
   {"metric",int(r.metric)},{"worst",r.worst},{"worst_x",r.worstX},{"status",qs(r.status)},
   {"margin",r.margin},{"parameter",qs(r.parameter)},{"termination",int(r.termination)}});
  return QJsonDocument(a).toJson(QJsonDocument::Compact);
 }

 static void tdrCompareQualification(const QString &out) {
  stage("024_13 TDR Compare guidance");
  using namespace sparamview::ui_language;
  const auto root=QDir(out).filePath("TDR_Compare");
  check(QDir().mkpath(root),"024_13 evidence directory");
  QTemporaryDir fixture;
  check(fixture.isValid(),"024_13 synthetic fixture directory");
  MainWindow w;
  w.resize(1024,700);w.show();settle(w);
  const QString en=QStringLiteral("TDR: The main Plot shows only the active Revision. Switch Revisions to compare traces. Simultaneous multi-Revision overlays are not supported. Use dB deltas for RL/IL/NEXT/FEXT.");
  const QString ko=QStringLiteral("TDR: 메인 Plot에는 현재 선택된 Revision만 표시됩니다. Revision을 전환하여 Trace를 비교하십시오. 여러 Revision의 동시 Overlay는 지원하지 않습니다. RL/IL/NEXT/FEXT는 dB 차이를 사용하십시오.");
  const QString ja=QStringLiteral("TDR: メイン Plot には選択中の Revision のみが表示されます。Revision を切り替えて Trace を比較してください。複数 Revision の同時 Overlay には対応していません。RL/IL/NEXT/FEXT には dB 差を使用してください。");
  QJsonArray captures;
  auto save=[&](QWidget &widget,const QString &name) {
    const auto path=QDir(root).filePath(name);
    const auto image=widget.grab();
    check(!image.isNull()&&image.save(path),"024_13 screenshot save failed");
    captures.append(QJsonObject{{"file",name},{"sha256",qs(si::sha256File(fp(path)))},
      {"width",image.width()},{"height",image.height()}});
  };
  auto setLanguage=[&](const QString &name) {
    auto *action=w.findChild<QAction *>("uiLanguage_"+name);
    check(action!=nullptr,"024_13 language action missing");
    action->trigger();settle(w);
    check(code(current(&w))==name,"024_13 language selection failed");
  };
  auto compareMessage=[&](const QString &expected,const QString &name=QString()) {
    QString actual;int seen=0;bool captured=name.isEmpty();
    QTimer answers;answers.setInterval(20);
    QObject::connect(&answers,&QTimer::timeout,&w,[&]{
      auto *box=qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
      if(!box)return;
      answers.stop();++seen;actual=box->text();
      if(!name.isEmpty()){
        const auto path=QDir(root).filePath(name);
        const auto image=box->grab();
        captured=!image.isNull()&&image.save(path);
        if(captured)captures.append(QJsonObject{{"file",name},{"width",image.width()},{"height",image.height()}});
      }
      box->accept();
    });
    answers.start();w.compareRevisions();answers.stop();settle(w);
    check(seen==1 && actual==expected && captured,"024_13 Compare diagnostic or capture mismatch");
    if(!name.isEmpty()){
      auto entry=captures.last().toObject();
      entry["sha256"]=qs(si::sha256File(fp(QDir(root).filePath(name))));
      entry["text"]=actual;captures.replace(captures.size()-1,entry);
    }
  };
  auto addRevision=[&](const QString &name,const QByteArray &reflection,bool confirmed) {
    const auto source=fixture.filePath(name+".s2p");
    QByteArray data="# Hz S RI R 50\n";
    for(int i=0;i<=200;++i){
      data+=QByteArray::number(qint64(i)*100000000)+" "+reflection+" 0 .6 0 .6 0 "+reflection+" 0\n";
    }
    QFile file(source);
    check(file.open(QIODevice::WriteOnly)&&file.write(data)==data.size(),"024_13 fixture write");
    file.close();
    si::Channel ch;ch.id=ch.name="CMP";ch.nearP=0;ch.farP=1;
    Revision rev;rev.name=name;rev.source=source;rev.confirmed=confirmed;
    rev.channels={ch};rev.cache=si::Cache::open(fp(source),fp(fixture.filePath(name+"-cache")));
    w.revisions.push_back(rev);w.revisionBox->addItem(name);w.rebuildChannels();
  };
  auto currentCurve=[&](const std::string &revision) {
    const auto &curves=w.plot->snapshot.curves;
    check(w.displayed==si::Metric::TDR && w.plot->snapshot.metric==si::Metric::TDR &&
          curves.size()==1,"024_13 expected one active TDR curve");
    const auto &r=curves.front();
    check(r.revision==revision && r.channelId=="CMP" && r.metric==si::Metric::TDR &&
          r.quality!="UNSUITABLE" && std::isfinite(r.worst) && !r.plotX.empty() &&
          r.plotX.size()==r.plotY.size() &&
          std::all_of(r.plotY.begin(),r.plotY.end(),[](double y){return std::isfinite(y);}),
          "024_13 active curve identity or data");
    check(!w.resultRows.empty()&&std::all_of(w.resultRows.begin(),w.resultRows.end(),
      [&](size_t i){return i<w.results.size()&&w.results[i].revision==revision&&w.results[i].channelId=="CMP";}),
      "024_13 result table leaked another Revision");
    return r;
  };
  auto sameCurve=[](const si::Result &a,const si::Result &b) {
    return a.revision==b.revision && a.channelId==b.channelId && a.metric==b.metric &&
      a.reverse==b.reverse && a.termination==b.termination && a.worst==b.worst &&
      a.worstX==b.worstX && a.status==b.status && a.quality==b.quality &&
      a.plotX==b.plotX && a.plotY==b.plotY;
  };
  setLanguage("en");
  w.directionMode=0;
  w.settings.tdrTerminations={si::Termination::Reference};
  w.settings.tdrStartSeconds=0;w.settings.tdrStopSeconds=3e-9;
  w.settings.tdrReflection=true;w.applySettings();
  addRevision("CMP-A",".1",true);
  w.run({si::Metric::TDR});settle(w);
  const auto singleA=currentCurve("CMP-A"); // TC-01
  compareMessage(QStringLiteral("Add at least two revisions.")); // TC-08
  addRevision("CMP-B",".2",false);
  compareMessage(QStringLiteral("Mapping confirmation required: CMP-B")); // TC-08
  w.revisions.back().confirmed=true;
  w.revisionBox->setCurrentIndex(1);settle(w);
  check(w.plot->snapshot.curves.empty(),"024_13 unanalysed Revision retained stale curve");
  const auto beforeMissing=values(w);
  compareMessage(en); // existing two-confirmed-Revision TDR guard, even before B is analysed
  check(w.plot->snapshot.curves.empty()&&values(w)==beforeMissing,"024_13 missing result mutated");
  w.revisionBox->setCurrentIndex(0);settle(w);
  w.run({si::Metric::TDR});settle(w);
  const auto a=currentCurve("CMP-A");
  check(sameCurve(singleA,a),"024_13 A single versus paired numeric regression"); // TC-01/12
  check(w.revisions[0].cache->meta().sha256!=w.revisions[1].cache->meta().sha256,
        "024_13 fixtures must differ");
  save(w,"Revision_A.png");
  w.revisionBox->setCurrentIndex(1);settle(w);
  const auto b=currentCurve("CMP-B"); // TC-02/03/05/06
  check(a.plotX==b.plotX&&a.plotY!=b.plotY&&a.worst!=b.worst,
        "024_13 synthetic Revision curves not distinguishable");
  save(w,"Revision_B.png");
  w.revisionBox->setCurrentIndex(0);settle(w);
  check(sameCurve(a,currentCurve("CMP-A")),"024_13 A/B/A restoration"); // TC-04
  const auto numeric=values(w);const auto settingsBefore=settingsJson(w.lastSettings);
  const auto jobs=w.lastJobs.size();const auto tab=w.tabs->currentIndex();
  const auto rows=w.compareTable->rowCount();
  for(const auto &pair:{std::pair<QString,QString>{"en",en},{"ko",ko},{"ja",ja}}){
    setLanguage(pair.first);
    compareMessage(pair.second,"Compare_"+pair.first+".png"); // TC-07/09/10/11
    check(sameCurve(a,currentCurve("CMP-A")) && values(w)==numeric &&
          settingsJson(w.lastSettings)==settingsBefore && w.lastJobs.size()==jobs &&
          w.tabs->currentIndex()==tab && w.compareTable->rowCount()==rows,
          "024_13 Compare changed analysis or view state"); // TC-12
  }
  setLanguage("en");
  QJsonObject receipt{{"qt",QString::fromLatin1(qVersion())},{"platform",QGuiApplication::platformName()},
    {"fixture_A_sha256",qs(w.revisions[0].cache->meta().sha256)},
    {"fixture_B_sha256",qs(w.revisions[1].cache->meta().sha256)},
    {"a_worst",a.worst},{"b_worst",b.worst},{"captures",captures},
    {"single_paired_a_equal",true},{"a_b_a_equal",true},{"compare_nonmutation",true}};
  QFile manifest(QDir(root).filePath("024_13.json"));
  check(manifest.open(QIODevice::WriteOnly),"024_13 receipt open");
  const auto bytes=QJsonDocument(receipt).toJson();
  check(manifest.write(bytes)==bytes.size(),"024_13 receipt write");
  manifest.close();
  std::cout<<"024_13 TC-01--TC-12 candidate regression PASS\n"<<bytes.constData()<<std::flush;
  w.dirty=false;
 }
 static void compactMainWindowQualification(MainWindow &w,const QString &out) {
  stage("012_58 compact main workspace qualification");
  const auto originalSize=w.size();
  const auto originalValues=values(w);
  const auto originalSettings=settingsJson(w.lastSettings);
  const auto originalJobs=w.lastJobs.size();
  // 984x688 is a conservative logical client-area target for 1024x768
  // desktops with window decorations and taskbar. This is not a physical
  // monitor or high-DPI certification.
  const QSize target(984,688);
  for (const auto *code : {"ko","ja","en"}) {
   auto *action=w.findChild<QAction *>(QString("uiLanguage_%1").arg(code));
   check(action!=nullptr,"Missing compact-workspace language action");
   action->trigger(); w.resize(target); settle(w);
   widthDiagnostics(w,code);
   check(w.width()<=target.width() && w.height()<=target.height(),
         "Localized main window exceeds compact work area");
   const auto graph=graphArea(w.plot->rect(),w.plot->snapshot);
   check(graph.width()>0 && graph.height()>0,"Compact main workspace lost plot area");
   for (const auto *name : {"workspaceHeader","workspaceToolbar","workspaceGraphControls","workspaceResultControls"}) {
    auto *strip=w.findChild<QScrollArea *>(name);
    check(strip && strip->widget() && strip->isVisible(),"Compact control strip missing");
    check(strip->verticalScrollBar()->maximum()==0,"Compact strip clipped vertically");
    for (auto *control : strip->widget()->findChildren<QWidget *>()) {
     if (!control->isVisibleTo(strip->widget())) continue;
     if (!qobject_cast<QAbstractButton *>(control) &&
         !qobject_cast<QComboBox *>(control) &&
         !qobject_cast<QAbstractSpinBox *>(control)) continue;
     strip->ensureWidgetVisible(control,0,0);
     QApplication::processEvents();
     const QRect bounds(control->mapTo(strip->viewport(),QPoint(0,0)),control->size());
     if (!strip->viewport()->rect().adjusted(-1,-1,1,1).contains(bounds))
       std::cerr << "COMPACT CONTROL: " << name << " "
                 << control->metaObject()->className() << " "
                 << control->objectName().toStdString()
                 << " bounds=" << bounds.x() << "," << bounds.y()
                 << " " << bounds.width() << "x" << bounds.height()
                 << " viewport=" << strip->viewport()->width() << "x"
                 << strip->viewport()->height() << std::endl;
     check(strip->viewport()->rect().adjusted(-1,-1,1,1).contains(bounds),
           "Compact workspace control cannot be reached by scrolling");
    }
    strip->horizontalScrollBar()->setValue(0);
   }
   check(values(w)==originalValues && settingsJson(w.lastSettings)==originalSettings &&
         w.lastJobs.size()==originalJobs,"Compact language switch changed numerical results");
   check(w.grab().save(out+QString("/MainCompact_%1.png").arg(code)),"Cannot save compact workspace screenshot");
  }
  w.resize(originalSize);settle(w);
  assertCompactToolbar(w);
 }
 static QJsonObject run(MainWindow &w, const QString &project, const QString &out, QSize size) {
  stage("show and settle window");
  w.resetWorkspaceLayout(); w.resize(size); w.show(); settle(w);
  stage("load project");
  w.loadProject(project); settle(w); check(!w.revisions.empty(),"Project missing");
  w.resize(size); settle(w);
  // Regression: RL -> IL -> NEXT -> FEXT -> TDR must calculate each missing
  // metric and immediately form a graph, even when the previous result exists.
  w.results.clear(); w.lastJobs.clear();
  stage("individual metrics");
  for(int i=0;i<5;++i){
   w.metricButtons[i]->click(); settle(w);
   check(!w.results.empty(),"Individual metric analysis returned no results");
   check(std::all_of(w.results.begin(),w.results.end(),[i](const si::Result&r){return int(r.metric)==i;}),"Individual metric button did not calculate requested metric");
   check(!w.plot->snapshot.curves.empty(),"Individual metric analysis did not form graph");
  }
  // And make sure returning to RL is a fresh valid calculation/display path.
  w.metricButtons[0]->click(); settle(w);
  check(w.displayed==si::Metric::RL&&!w.plot->snapshot.curves.empty(),"RL return after sequential metric run failed");
  stage("quick analysis");
  widthDiagnostics(w,"before-quick");
  w.run(w.settings.quick); settle(w); check(!w.results.empty(),"Analysis missing");
  widthDiagnostics(w,"after-quick");
  assertCompactToolbar(w);
  compactMainWindowQualification(w,out);
  if (w.revisions.size() > 1) {
   const int originalRevision=w.revisionBox->currentIndex();
   const int otherRevision=originalRevision==0?1:0;
   const auto resultCount=w.results.size();
   w.revisionBox->setCurrentIndex(otherRevision);settle(w);
   const auto active=ss(w.revisions[size_t(otherRevision)].name);
   check(!w.resultRows.empty(),"Revision switch produced no visible completed results");
   check(std::all_of(w.resultRows.begin(),w.resultRows.end(),[&](size_t row){return w.results[row].revision==active;}),
         "Result table leaked a previous revision after Quick Analysis");
   w.metricButtons[0]->click();settle(w);
   check(w.displayed==si::Metric::RL&&!w.plot->snapshot.curves.empty(),
         "Individual RL did not display after revision switch");
   check(std::all_of(w.plot->snapshot.curves.begin(),w.plot->snapshot.curves.end(),[&](const si::Result&r){return r.revision==active;}),
         "Plot leaked a previous revision after individual metric selection");
   check(w.results.size()==resultCount,
         "Current-revision completed RL was incorrectly replaced by a foreign/global availability decision");
   w.revisionBox->setCurrentIndex(originalRevision);settle(w);
   const auto restored=ss(w.revisions[size_t(originalRevision)].name);
   check(std::all_of(w.resultRows.begin(),w.resultRows.end(),[&](size_t row){return w.results[row].revision==restored;}),
         "Returning to the original revision did not restore its result view");
  }
  w.table->selectRow(0); settle(w);
  auto original=values(w); auto jobs=w.lastJobs.size(); auto settings=settingsJson(w.lastSettings);
  auto selection=w.table->selectionModel()->selectedRows(); check(selection.size()==1,"Selection missing");
  w.plot->setView(1e9,4e9,-30,1); settle(w);
  auto split=w.analysisSplit->sizes(); auto horizontal=w.horizontalSplit->sizes();
  QSize normalPlot=w.plot->size(), normalTable=w.table->size();
  auto area=graphArea(w.plot->rect(),w.plot->snapshot);
  QJsonObject result{{"requested_width",size.width()},{"requested_height",size.height()},
   {"actual_width",w.width()},{"actual_height",w.height()},
   {"normal_plot_width",normalPlot.width()},{"normal_plot_height",normalPlot.height()},
   {"normal_graph_area",area.width()*area.height()},{"normal_table_height",normalTable.height()},
   {"analysis_rows",w.table->rowCount()}};
  result["platform"]=QGuiApplication::platformName();
  result["font_family"]=w.font().family();
  result["minimum_width"]=w.minimumSizeHint().width();result["minimum_height"]=w.minimumSizeHint().height();
  std::cout<<QJsonDocument(result).toJson().constData()<<std::flush;
  check(w.width()<=size.width() && w.height()<=size.height(),"Layout exceeds requested screen size");
  w.grab().save(out+"/Split.png");
  QStringList expectedQuick{"RL","IL","NEXT","FEXT","TDR"};
  for(int i=0;i<expectedQuick.size();++i){
   auto quick=w.findChild<QCheckBox*>(QString("quickMetric%1").arg(i));
   check(quick&&quick->text()==expectedQuick[i],"Compact Quick Analysis control labels");
  }
  auto compactSettings=w.findChild<QScrollArea*>("analysisSettingsPanel");
  check(compactSettings&&compactSettings->maximumHeight()<=74,"Compact analysis settings preserve more plot height");
  result["compact_quick_analysis_ui"]=true;
  result["compact_main_three_languages_984x688"]=true;

  auto advancedButton=w.findChild<QToolButton*>("advancedToggle");
  auto advancedPanel=w.findChild<QWidget*>("advancedSettings");
  QToolButton *resultsButton=nullptr;
  for(auto tool:w.findChildren<QToolButton*>())if(tool->defaultAction()==w.workspaceActions[2])resultsButton=tool;
  check(advancedButton&&advancedPanel&&resultsButton,"Advanced controls missing");
  auto resultsPos=resultsButton->mapTo(&w,QPoint(0,0)), advancedPos=advancedButton->mapTo(&w,QPoint(0,0));
  check(std::abs((advancedPos.y()+advancedButton->height()/2)-(resultsPos.y()+resultsButton->height()/2))<=2 && advancedPos.x()>resultsPos.x()+resultsButton->width() && advancedPos.x()-resultsPos.x()-resultsButton->width()<=12,"Advanced is not adjacent to Maximize Results");
  advancedButton->click();settle(w);
  check(advancedPanel->isVisible()&&w.settingsPanel->isVisible(),"Advanced did not reveal settings");
  check(w.width()<=size.width()&&w.height()<=size.height(),"Advanced exceeds viewport");
  w.grab().save(out+"/Advanced.png");
  w.settingsAction->setChecked(false);settle(w);
  check(!advancedButton->isChecked()&&!advancedPanel->isVisible(),"Advanced state did not reset");
  check(values(w)==original&&settingsJson(w.lastSettings)==settings,"Advanced altered analysis");
  result["advanced_adjacent_and_functional"]=true;
  // v1.1.1 keeps the compact settings strip visible in normal Split view.
  // Restore that baseline before entering temporary Plot/Results focus modes.
  w.settingsAction->setChecked(true); settle(w);
  split=w.analysisSplit->sizes();

  w.workspaceActions[1]->trigger(); settle(w);
  check(w.plot->isVisible()&&!w.resultsPanel->isVisible()&&!w.channelPanel->isVisible(),"Graph focus visibility");
  check(w.plot->height()>normalPlot.height()&&w.plot->width()>normalPlot.width(),"Graph did not grow");
  result["focused_plot_width"]=w.plot->width();result["focused_plot_height"]=w.plot->height();
  auto large=graphArea(w.plot->rect(),w.plot->snapshot);result["focused_graph_area"]=large.width()*large.height();
  check(w.plot->snapshot.viewStart==1e9&&w.plot->snapshot.viewStop==4e9&&w.plot->snapshot.viewBottom==-30,"Focus reset axes");
  w.grab().save(out+"/Graph.png");
  w.workspaceActions[2]->trigger(); settle(w);
  check(!w.tabs->isVisible()&&w.table->isVisible(),"Table focus visibility");
  advancedButton->click();settle(w);
  check(advancedPanel->isVisible()&&w.settingsPanel->isVisible(),"Advanced inaccessible from results focus");
  w.settingsAction->setChecked(false);settle(w);

  check(w.table->height()>normalTable.height()&&w.table->width()>normalTable.width(),"Table did not grow");
  result["focused_table_width"]=w.table->width();result["focused_table_height"]=w.table->height();
  w.tableTextSize->setCurrentIndex(w.tableTextSize->findData(18));settle(w);
  widthDiagnostics(w,"table-font-18");
  assertCompactToolbar(w);
  check(w.table->verticalHeader()->defaultSectionSize()==34,"Table font row size");
  check(w.table->selectionModel()->selectedRows()==selection,"Font/focus changed selection");
  w.grab().save(out+"/Results.png");
  w.workspaceActions[0]->trigger();settle(w);
  widthDiagnostics(w,"returned-to-split");
  assertCompactToolbar(w);
  auto restored=w.analysisSplit->sizes();
  check(restored.size()==2&&std::abs(restored[0]-split[0])<=2,"Split proportions not restored");
  check(w.channelPanel->isVisible()&&w.settingsPanel->isVisible(),"Panels not restored");
  check(w.plot->snapshot.viewStart==1e9&&w.plot->snapshot.viewStop==4e9,"Table focus reset axes");
  for(int i=0;i<15;++i){w.setWorkspaceMode(1);w.setWorkspaceMode(2);w.setWorkspaceMode(0);}
  settle(w);
  check(values(w)==original&&w.lastJobs.size()==jobs&&settingsJson(w.lastSettings)==settings,"Layout altered analysis or limits");
  check(w.table->selectionModel()->selectedRows()==selection,"Repeated switching lost selection");
  auto before=w.analysisSplit->sizes();
  w.analysisSplit->setSizes({before[0]+60,std::max(1,before[1]-60)});settle(w);
  bool splitterMoved = w.analysisSplit->sizes()!=before;
  if(!splitterMoved) {
    // A splitter already at its top/bottom limit can only move the other way.
    w.analysisSplit->setSizes({std::max(1,before[0]-60),before[1]+60});
    settle(w);
    splitterMoved = w.analysisSplit->sizes()!=before;
  }
  if(!splitterMoved) {
    // Cocoa may clamp a requested 900 px test window to the much smaller
    // runner's available screen height. When both panes are at their legal
    // minimum heights the divider cannot move; that is not a splitter defect.
    const auto minHeight=[](QWidget *widget) {
      return std::max(widget->minimumHeight(),
                      widget->minimumSizeHint().height());
    };
    const int minTop=minHeight(w.analysisSplit->widget(0));
    const int minBottom=minHeight(w.analysisSplit->widget(1));
    std::cerr<<"SPLITTER CLAMP DIAGNOSTIC: window="<<w.height()
             <<", requested="<<size.height()<<", panes="<<before[0]
             <<","<<before[1]<<", minima="<<minTop<<","<<minBottom
             <<"\n";
    check(w.height()<size.height() &&
          before[0]+before[1]<=minTop+minBottom+3,
          "Vertical splitter not adjustable despite available space");
    result["splitter_screen_constrained"]=true;
  } else result["splitter_screen_constrained"]=false;
  w.settingsAction->setChecked(true);settle(w);
  check(w.quickButton->mapTo(w.channelPanel,QPoint(0,0)).y()>=0 && w.quickButton->mapTo(w.channelPanel,QPoint(0,w.quickButton->height())).y()<=w.channelPanel->height(),"Quick Analysis button exceeds channel viewport");
  check(w.settingsPanel->isVisible()&&w.height()<=size.height(),"Expanded settings exceed viewport");
  auto scroll=qobject_cast<QScrollArea*>(w.settingsPanel);check(scroll&&scroll->widget(),"Settings scroll container missing");
  w.grab().save(out+"/Settings.png");w.settingsAction->setChecked(false);settle(w);
  check(!w.analysisSplit->opaqueResize(),"Splitter triggers continuous redraw");
  stage("fullscreen transitions");
  widthDiagnostics(w,"before-fullscreen");
  assertCompactToolbar(w);
  auto normalGeometry=w.geometry();
  const bool offscreen=QGuiApplication::platformName().compare("offscreen",Qt::CaseInsensitive)==0;
  if(!offscreen){
   auto waitForWindow=[&](const std::function<bool()> &ready,const char *message){
     QElapsedTimer transition;transition.start();
     while(!ready()&&transition.elapsed()<5000){
       QApplication::processEvents(QEventLoop::AllEvents,20);QThread::msleep(5);
     }
     if(!ready()) widthDiagnostics(w,"transition-failed");
     if(!ready()) std::cerr << "WORKSPACE FULLSCREEN RESTORE DIAGNOSTIC: "
       << "requested=" << normalGeometry.width() << "x" << normalGeometry.height()
       << " actual=" << w.width() << "x" << w.height()
       << " fullscreen=" << w.isFullScreen()
       << " maximized=" << w.isMaximized()
       << " saved=" << w.fullscreenNormalGeometry.width()
       << "x" << w.fullscreenNormalGeometry.height()
       << " minimumHint=" << w.minimumSizeHint().width()
       << "x" << w.minimumSizeHint().height()
       << " minimumSize=" << w.minimumWidth()
       << "x" << w.minimumHeight()
       << " centralHint=" << (w.centralWidget() ? w.centralWidget()->minimumSizeHint().width() : -1)
       << "x" << (w.centralWidget() ? w.centralWidget()->minimumSizeHint().height() : -1)
       << std::endl;
     check(ready(),message);settle(w);
   };
   w.toggleFullscreen();waitForWindow([&]{return w.isFullScreen();},"Fullscreen enter");
   // The Cocoa full-screen Space transition is asynchronous. Qt can report
   // WindowFullScreen before macOS finishes its animation; immediately calling
   // showNormal() can be ignored by AppKit while that transition is in flight.
   // Preserve real native Cocoa coverage rather than treating it as skipped.
   if(QGuiApplication::platformName().compare("cocoa",Qt::CaseInsensitive)==0){
     stage("wait for native Cocoa fullscreen entry to settle");
     QElapsedTimer nativeTransition;nativeTransition.start();
     while(nativeTransition.elapsed()<1800){
       QApplication::processEvents(QEventLoop::AllEvents,20);
       QThread::msleep(10);
     }
     check(w.isFullScreen(),"Native fullscreen lost before exit request");
   }
   stage("request fullscreen exit");
   assertCompactToolbar(w);
   w.toggleFullscreen();waitForWindow([&]{return !w.isFullScreen()&&w.size()==normalGeometry.size();},"Fullscreen normal-size restoration");
   assertCompactToolbar(w);
  }else{
   result["fullscreen_headless_skipped"]=true;
  }
  stage("metric viewing and persistence");
  // Separate metric selection reads completed data without starting new jobs.
  auto selectedMetric=si::Metric::TDR;w.metricView->setCurrentIndex(int(selectedMetric));settle(w);
  check(w.displayed==selectedMetric&&values(w)==original&&w.lastJobs.size()==jobs,"Metric selector changed analysis");
  w.table->clearSelection(); w.table->selectRow(0); settle(w);
  check(w.metricView->currentIndex()==int(w.displayed),"Table selection left stale metric label");
  if (w.revisions.size() > 1) {
   w.showMetric(si::Metric::RL);settle(w);w.setWorkspaceMode(2);
   w.compareRevisions();settle(w);
   check(w.tabs->isVisible()&&w.tabs->currentIndex()==1,"Comparison hidden by table focus");
  }
  w.setWorkspaceMode(2);w.saveWorkspaceLayout();
  check(w.workspaceMode==0,"Saving focus did not normalize layout");
  result["axes_selection_results_preserved"]=true;result["divider_adjustable"]=true;result["fullscreen_restored"]=!offscreen;
  result["metric_switch_without_analysis"]=true;result["passed"]=true;w.dirty=false;return result;
 }
 static void fileWorkflowQualification(const QString &project, const QString &out) {
   stage("012_48 file/workspace lifecycle");
   const auto root=QDir(out).absoluteFilePath("file-workflow");
   check(QDir().mkpath(root),"Cannot create workflow fixture directory");
   const auto fixture=[&](const QString &name, const QByteArray &data) {
     const auto path=QDir(root).filePath(name);
     QFile f(path); check(f.open(QIODevice::WriteOnly|QIODevice::Truncate),"Cannot write workflow fixture");
     check(f.write(data)==data.size(),"Short workflow fixture write"); f.close(); return path;
   };
   QByteArray touchstone="! Port 1 = U1-A X_N\n! Port 2 = U1-B X_P\n! Port 3 = J1-1 X_N\n! Port 4 = J2-1 X_P\n# GHz S RI R 50\n";
   for(int point=1;point<=2;++point){
     touchstone+=QByteArray::number(point)+" ";
     for(int i=0;i<16;++i) touchstone+=".1 0 ";
     touchstone+="\n";
   }
   const auto a=fixture("first_very_long_touchstone_filename_for_import_dialog_geometry_regression_012.s4p",touchstone), b=fixture("skip.s4p",touchstone),
              c=fixture("last.s4p",touchstone), invalid=fixture("bad.s4p","invalid\n");
   const auto se=fixture("mixed-size.s2p","# GHz S RI R 50\n1 .1 0 .8 0 .7 0 .2 0\n2 .1 0 .8 0 .7 0 .2 0\n");
   MainWindow w, other;
   w.show(); settle(w);
   const auto otherCache=other.workspaceCache->path();
   const auto initialCache=w.workspaceCache->path();
   check(initialCache!=otherCache,"Workspace caches not isolated");
   auto *newAction=w.findChild<QAction*>("newWorkspaceAction");
   check(newAction!=nullptr,"File/New action missing");
   auto *exitAction=w.findChild<QAction*>("exitApplicationAction");
   check(exitAction && exitAction->menuRole()==QAction::NoRole,"File/Exit action missing");
   w.loadProject(project,false); settle(w);
   check(!w.revisions.empty(),"Cannot load project for New test");
   w.run({si::Metric::RL}); settle(w);
   check(!w.results.empty(),"Missing prior result for New test");
   const auto oldCache=w.workspaceCache->path();
   const auto oldCount=w.revisions.size();
   const auto oldResults=values(w);
   using si::gui::Feature;
   auto &windowManager=*w.analysisWindows;
   auto *openIld=windowManager.openWindow(Feature::Ild);
   auto *openIcn=windowManager.openWindow(Feature::Icn);
   auto *openEye=windowManager.openWindow(Feature::Eye);
   auto windowsPreserved=[&]{return windowManager.existingWindow(Feature::Ild)==openIld &&
     windowManager.existingWindow(Feature::Icn)==openIcn && windowManager.existingWindow(Feature::Eye)==openEye &&
     openIld->isVisible() && openIcn->isVisible() && openEye->isVisible();};
   check(windowsPreserved(),"Cannot open all analysis windows for New test");
   w.dirty=true;
   QMessageBox::StandardButton choice=QMessageBox::Cancel;
   int prompts=0, warnings=0;
   ModalDeadline newDeadline;
   QTimer answers; answers.setInterval(10);
   QObject::connect(&answers,&QTimer::timeout,&w,[&]{
     auto *box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
     if(!box || !box->isVisible())return;
     if(box->standardButtons().testFlag(QMessageBox::Discard)){
       // Keep prompt delivery outside the polling callback. A delivered
       // prompt stays reserved even if the click runs a nested event loop.
       if(box->property("answerQueued").toBool()) return;
       if(auto *button=box->button(choice)) {
         box->setProperty("answerQueued",true);
         QTimer::singleShot(0,button,[&,box,button]{
           // Modal focus may change between polling and dispatch. Release
           // only an undelivered reservation so the next poll can try again.
           if(!box->isVisible() || QApplication::activeModalWidget()!=box) {
             box->setProperty("answerQueued",false);
             return;
           }
           ++prompts;
           mapping03217a::Scope click("new_prompt_click");
           button->click();
         });
       }
     }
   });
   // Save may synchronously open a nested warning during the prompt click.
   // Give that warning its own timer, independent of prompt delivery.
   QTimer warningAnswer;
   warningAnswer.setInterval(10);
   QObject::connect(&warningAnswer,&QTimer::timeout,&w,[&]{
     auto *box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
     if(!box || !box->isVisible() || box->standardButtons().testFlag(QMessageBox::Discard)) return;
     if(auto *ok=box->button(QMessageBox::Ok)) {
       newDeadline.mark("New failed Save warning click");
       ++warnings;
       ok->click();
       newDeadline.mark("New failed Save warning returned");
     }
   });
   newDeadline.mark("Exit Cancel");
   auto triggerNew = [&] {
     newAction->trigger();
#ifdef Q_OS_MACOS
     if (w.dirty && !w.revisions.empty()) {
       QPointer<QMessageBox> pending = w.newPrompt;
       check(pending && pending->isVisible() && pending->windowModality()==Qt::ApplicationModal &&
             QApplication::activeModalWidget()==pending.data(),"New must return with a live modal prompt");
       newAction->trigger();
       check(w.newPrompt.data()==pending.data(),"Duplicate New replaced the active prompt");
       while (w.newPrompt) QApplication::processEvents(QEventLoop::WaitForMoreEvents);
       if (pending) QCoreApplication::sendPostedEvents(pending.data(),QEvent::DeferredDelete);
     }
#endif
   };
   answers.start(); exitAction->trigger(); answers.stop();
   check(prompts==1 && w.isVisible() && w.dirty && windowsPreserved(),"Cancel Exit lost workspace or analysis windows");
   prompts=0;
   newDeadline.mark("New Cancel");
   answers.start(); triggerNew(); answers.stop();
   check(prompts==1 && w.dirty && w.workspaceCache->path()==oldCache &&
         w.revisions.size()==oldCount && values(w)==oldResults && QDir(oldCache).exists() && windowsPreserved(),
         "Cancel New mutated workspace");
   // Explicit existing destination avoids native Save As automation.
   w.projectPath=root; choice=QMessageBox::Save; answers.start();
   newDeadline.mark("New failed Save");
   warningAnswer.start();
   triggerNew(); answers.stop();
   warningAnswer.stop();
   check(prompts==2 && warnings==1 && w.dirty && w.workspaceCache->path()==oldCache &&
         w.revisions.size()==oldCount && values(w)==oldResults && windowsPreserved(),"Failed save lost workspace");
   const auto saved=QDir(root).filePath("saved.siproject");
   newDeadline.mark("New Save");
   w.projectPath=saved; answers.start();
   gui03213::measure("file_new_save_scripted_dialog",[&]{triggerNew(); settle(w);},true);
   answers.stop();
   newDeadline.finish();
#ifdef Q_OS_MACOS
   if(qEnvironmentVariableIsSet("SPARAMVIEW_MAPPING_TRACE"))
     check(mapping03217a::lastCount("new_prompt_click")==1 &&
           mapping03217a::lastCount("new_prompt_show")==1 &&
           mapping03217a::lastCount("new_response_inclusive")==1,"033_12 incomplete prompt trace");
#endif
   if(qEnvironmentVariableIsSet("SPARAMVIEW_MAPPING_TRACE")) {
     check(mapping03217a::lastDropped==0 &&
           mapping03217a::lastCount("project_save_prompt")==1 &&
           mapping03217a::lastCount("project_save")==1 &&
           mapping03217a::lastCount("workspace_reset_inclusive")==1 &&
           mapping03217a::lastCount("close_analysis_windows")==1 &&
           mapping03217a::lastCount("view_pool_wait")==1,"033_10 incomplete New trace");
   }
   check(prompts==3 && QFileInfo(saved).isFile() && !w.dirty && w.revisions.empty() &&
         w.results.empty() && w.lastJobs.empty() && w.lastRevisions.empty() &&
         w.plot->snapshot.curves.empty() && w.table->rowCount()==0 &&
         w.compareTable->rowCount()==0 && w.revisionBox->count()==0 &&
         w.analysisWindows->context().sources.isEmpty() && w.projectPath.isEmpty() &&
         w.projectName=="Untitled" && !QDir(oldCache).exists() &&
         QDir(otherCache).exists(),"New/save/cache reset failed");
   check(!windowManager.existingWindow(Feature::Ild) && !windowManager.existingWindow(Feature::Icn) &&
         !windowManager.existingWindow(Feature::Eye),"Successful New retained analysis windows");
   check(w.limitValues[0]->value()==-10 && w.limitValues[1]->value()==-3 &&
         w.limitValues[2]->value()==-20 && w.limitValues[3]->value()==-20 &&
         !w.tdrLimit->isChecked(),"New changed default limit contract");
   check(sparamview::preferences::workingDirectory()==root,"New lost saved working directory");
   const auto secondCache=w.workspaceCache->path();
   gui03213::measure("file_new_clean",[&]{newAction->trigger(); settle(w);});
   check(!QDir(secondCache).exists() && QDir(otherCache).exists(),"Repeated New cleanup failed");
   {
     MainWindow exitWindow; exitWindow.show();
     auto &exitManager=*exitWindow.analysisWindows;
     for (auto feature : {Feature::Ild,Feature::Icn,Feature::Eye})
       check(exitManager.openWindow(feature)!=nullptr,"Cannot open analysis window for Exit test");
     gui03213::measure("file_exit_clean",[&]{exitWindow.findChild<QAction *>("exitApplicationAction")->trigger();});
     check(!exitWindow.isVisible() && !exitManager.existingWindow(Feature::Ild) &&
           !exitManager.existingWindow(Feature::Icn) && !exitManager.existingWindow(Feature::Eye),
           "Exit retained main or analysis windows");
   }

   // Switch outside the measured intervals, including the all-cancelled batch.
   const auto batchTheme=sparamview::theme::Id::Forest;
   const auto batchColors=sparamview::theme::ThemeManager::colors(batchTheme);
   sparamview::theme::ThemeManager::apply(*qApp,batchTheme);
   ModalDeadline deadline03310;
   // Each batch should disable the workspace once and restore it once.
   // The native review dialogs and the progress Cancel button stay interactive.
   struct BodyChanges final : QObject {
     int changes=0;
     bool eventFilter(QObject *,QEvent *event) override {
       if(event->type()==QEvent::EnabledChange) ++changes;
       return false;
     }
   } bodyChanges;
   w.body->installEventFilter(&bodyChanges);
#ifdef Q_OS_MACOS
   BodyChanges menuChanges;
   w.menuBar()->installEventFilter(&menuChanges);
#endif
   const auto checkBatchUi=[&] {
#ifdef Q_OS_MACOS
     check(w.menuBar()->isEnabled() && menuChanges.changes==2,
           "033_10 Cocoa menu toggled inside batch or not restored");
     menuChanges.changes=0;
#endif
     check(w.body->isEnabled() && !w.busy && bodyChanges.changes==2,
           "032_17A batch did not restore the workspace exactly once");
     bodyChanges.changes=0;
   };
   bool modalStateOk=true;
   QStringList reviewed;
   int failures=0;
   bool cancelEveryMapping=false;
   bool importGeometryOk=true;
   bool sameNativeDialog=true;
   bool cancelSignalReview=false;
   QPointer<QDialog> signalPageDialog;
   WId signalNativeId=0;
   int transitions=0, signalRejects=0;
   int boundedDialogs=0;
   QTimer mapping; mapping.setInterval(10);
   QObject::connect(&mapping,&QTimer::timeout,&w,[&]{
     auto *d=qobject_cast<QDialog*>(QApplication::activeModalWidget());
     // Cocoa can expose a modal to the application before its controls
     // are visible. A premature Continue disables the button and its queued
     // transition is ignored when the dialog is hidden.
     if(!d || !d->isVisible() || !d->isEnabled())return;
     mapping03217a::Scope scripted("test_scripted_modal_callback");
#ifdef Q_OS_MACOS
     modalStateOk &= !w.menuBar()->isEnabled();
#endif
     modalStateOk &= !w.body->isEnabled() && d->isEnabled();
     modalStateOk &= d->palette().color(QPalette::Window)==batchColors.window;
     if(auto *box=qobject_cast<QMessageBox*>(d)){
       deadline03310.mark("invalid input warning");
       if(auto *ok=box->button(QMessageBox::Ok)){++failures;ok->click();}
       else { modalStateOk=false; box->reject(); }
       return;
     }
     if(d->objectName()=="signalTypeDetectionDialog" || d->objectName()=="channelMappingDialog") {
       auto *screen=w.screen();
       auto *scroll=d->findChild<QScrollArea*>("importDialogScroll");
       auto *footer=d->findChild<QDialogButtonBox*>();
       importGeometryOk &= screen && screen->availableGeometry().contains(d->frameGeometry()) &&
         scroll && scroll->isVisible() && footer && footer->isVisible() &&
         d->rect().contains(QRect(footer->mapTo(d,QPoint(0,0)),footer->size()));
       ++boundedDialogs;
     }
     if(d->objectName()=="signalTypeDetectionDialog"){
       deadline03310.mark("signal review");
       mapping03217a::Scope timing("test_signal_dialog_response");
       if(cancelSignalReview) {
         ++signalRejects;
         d->reject();
         return;
       }
       signalPageDialog=d;
       signalNativeId=d->winId();
       auto *selector=d->findChild<QComboBox*>("signalTypeSelector");
       if(selector)selector->setCurrentIndex(selector->findData(d->windowTitle().contains("mixed-size")?"Single-ended":"Differential"));
       auto *buttons=d->findChild<QDialogButtonBox*>();
       auto *next=buttons?buttons->button(QDialogButtonBox::Ok):nullptr;
       if(next && next->isVisible() && next->isEnabled()) {
         deadline03310.mark("Continue to mapping");
         next->click();
       }
     }else if(d->objectName()=="channelMappingDialog"){
       deadline03310.mark("mapping review");
       auto *buttons=d->findChild<QDialogButtonBox*>();
       auto *save=buttons?buttons->button(QDialogButtonBox::Save):nullptr;
       if(!save || !save->isVisible() || !save->isEnabled()) return;
       const auto title=d->windowTitle();
       sameNativeDialog &= signalPageDialog && signalPageDialog.data()==d && signalNativeId==d->winId();
       signalPageDialog.clear();
       ++transitions;
       reviewed<<title;
       if(cancelEveryMapping || title.contains("skip")){mapping03217a::Scope timing("test_mapping_reject");d->reject();return;}
       mapping03217a::Scope timing("test_mapping_edit_and_accept");
       auto *grid=d->findChild<QTableWidget*>();
       if(!grid||grid->rowCount()!=1){d->reject();return;}
       grid->item(0,0)->setText(title.contains("mixed-size")?"MAP_SE":title.contains("first")?"MAP_A":"MAP_C");
       if(title.contains("last")){
         // Swap complete Near/Far differential pairs.
         for(int k=1;k<=2;++k){
           const auto value=grid->item(0,k)->text();
           grid->item(0,k)->setText(grid->item(0,k+2)->text());
           grid->item(0,k+2)->setText(value);
         }
       }
       deadline03310.mark("mapping Save");
       save->click();
       deadline03310.mark("after mapping Save");
     }
   });
   int revisionSelectionSignals=0;
   const auto revisionSignal=QObject::connect(w.revisionBox,&QComboBox::currentIndexChanged,&w,[&]{++revisionSelectionSignals;});
   deadline03310.mark("batch open");
   mapping.start();gui03213::measure("batch_open_scripted_mapping",[&]{w.openPaths({a,b,invalid,c,se});settle(w);},true);mapping.stop();
   QObject::disconnect(revisionSignal);
   checkBatchUi();
   check(revisionSelectionSignals==0,"032_17A registration emitted intermediate revision selection signals");
   check(w.revisionBox->count()==3 && w.revisionBox->currentIndex()==2 &&
         w.revisionBox->toolTip()==se && w.windowTitle().contains(QFileInfo(se).fileName()) &&
         w.channels->count()==1 && w.channels->item(0)->text()=="MAP_SE" &&
         w.analysisWindows->context().sources.size()==3 &&
         w.analysisWindows->context().activeSource==2,
         "032_17A atomic revision registration left inconsistent GUI context");
   if(qEnvironmentVariableIsSet("SPARAMVIEW_MAPPING_TRACE")) {
     check(mapping03217a::lastDropped==0 &&
           mapping03217a::lastCount("revision_registration_inclusive")==3 &&
           mapping03217a::lastCount("revision_refresh")==3 &&
           mapping03217a::lastCount("updateActiveTouchstoneTitle")==3 &&
           mapping03217a::lastCount("rebuildChannels")==3 &&
           mapping03217a::lastCount("refreshAnalysisContext")==3 &&
           mapping03217a::lastCount("revision_currentIndexChanged_inclusive")==0 &&
           mapping03217a::lastCount("mapping_page_transition")==4 &&
           mapping03217a::lastCount("dialog_exec_inclusive")==4,
           "032_17A revision refresh count or trace integrity failed");
   }
   check(sameNativeDialog && transitions==4,"032_17A two-step import recreated its native dialog");
   check(importGeometryOk && boundedDialogs>=4,"Import dialog frame or footer escaped screen work area");
   check(reviewed.size()==4 && reviewed[0].contains("first") && reviewed[1].contains("skip") &&
         reviewed[2].contains("last") && reviewed[3].contains("mixed-size") && failures==1,
         "Per-file mapping order/cancel/failure not respected");
   check(w.revisions.size()==3 && w.revisions[0].source==a && w.revisions[1].source==c &&
         w.revisions[2].source==se && w.revisions[2].cache->meta().ports==2 &&
         w.revisions[2].confirmed && w.revisions[2].channels.size()==1 && w.revisions[2].channels[0].name=="MAP_SE" &&
         w.revisions[0].confirmed && w.revisions[1].confirmed &&
         w.revisions[0].channels.size()==1 && w.revisions[1].channels.size()==1 &&
         w.revisions[0].channels[0].name=="MAP_A" && w.revisions[1].channels[0].name=="MAP_C" &&
         w.revisions[0].channels[0].nearP==w.revisions[1].channels[0].farP,
         "Independent mapping not preserved");
   // All individually cancelled batch entries must leave the current workspace untouched.
   const auto beforeCancelledBatch=w.revisions.size();
   const auto beforeDirectory=sparamview::preferences::workingDirectory();
   cancelEveryMapping=true;reviewed.clear();
   deadline03310.mark("batch cancel");
   mapping.start();gui03213::measure("batch_mapping_cancel",[&]{w.openPaths({a,c});settle(w);},true);mapping.stop();
   checkBatchUi();
   if(qEnvironmentVariableIsSet("SPARAMVIEW_MAPPING_TRACE"))
     check(mapping03217a::lastDropped==0 &&
           mapping03217a::lastCount("revision_registration_inclusive")==0 &&
           mapping03217a::lastCount("revision_refresh")==0 &&
           mapping03217a::lastCount("mapping_page_transition")==2 &&
           mapping03217a::lastCount("dialog_exec_inclusive")==2,
           "032_17A cancelled mapping unexpectedly registered/refreshed a revision");
   check(sameNativeDialog && transitions==6,"032_17A cancel path recreated its native dialog");
   check(importGeometryOk,"Repeated import dialog escaped screen work area");
   check(reviewed.size()==2 && w.revisions.size()==beforeCancelledBatch &&
         sparamview::preferences::workingDirectory()==beforeDirectory,
         "All-cancelled batch registered a revision or changed preferences");
   cancelEveryMapping=false;
   // Reject the first page itself; no mapping page or workspace mutation
   // may occur, including when the deferred Continue machinery is present.
   cancelSignalReview=true;reviewed.clear();
   mapping.start();w.openPaths({a,c});settle(w);mapping.stop();
   cancelSignalReview=false;
   checkBatchUi();
   check(modalStateOk,"032_17A modal disabled or workspace enabled during batch review");
   check(signalRejects==2 && reviewed.isEmpty() && transitions==6 &&
         w.revisions.size()==beforeCancelledBatch &&
         sparamview::preferences::workingDirectory()==beforeDirectory &&
         w.revisionBox->currentIndex()==2 && w.analysisWindows->context().activeSource==2,
         "032_17A signal-page rejection changed the workspace or entered mapping");
   deadline03310.finish();
   sparamview::theme::ThemeManager::apply(*qApp,sparamview::theme::Id::Light);
   // Real import task, not mapping-dialog rejection. Use a unique synthetic
   // multiport source and verify cancellation cannot register either batch item.
   {
     QTemporaryDir cancelFixture;
     check(cancelFixture.isValid(),"032_13 cannot create private cancel fixture");
     const auto large=cancelFixture.filePath("cancel-import.s36p");
     QFile source(large);
     check(source.open(QIODevice::WriteOnly|QIODevice::NewOnly),"032_13 fixture open failed");
     QByteArray matrix;
     for(int k=0;k<36*36;++k)matrix+=" .001 0";
     for(int k=1;k<=2049;++k) {
       const auto row=QByteArray::number(k*1000000LL)+matrix+"\n";
       if(k==1) {
         const QByteArray header="# Hz S RI R 50\n";
         check(source.write(header)==header.size(),"032_13 fixture header write failed");
       }
       check(source.write(row)==row.size(),"032_13 fixture write failed");
     }
     source.close();
     const auto sha=si::sha256File(fp(large));
     const auto prior=w.revisions.size();
     const auto priorDirectory=sparamview::preferences::workingDirectory();
     gui03213::Sample import("s36p_real_import_and_cancel");
     w.openPaths({large,a});
     check(w.busy && w.cancelButton->isEnabled(),"032_13 real import cancellation was not exercised");
     gui03213::measure("s36p_cancel_request_to_idle",[&]{
       w.cancelButton->click();
       QElapsedTimer deadline;deadline.start();
       while(w.busy) {
         QApplication::processEvents(QEventLoop::AllEvents,10);
         QThread::msleep(1);
         check(deadline.elapsed()<30000,"032_13 import cancellation timeout");
       }
     });
     import.finish();
     checkBatchUi();
     w.body->removeEventFilter(&bodyChanges);
     check(w.revisions.size()==prior && sparamview::preferences::workingDirectory()==priorDirectory &&
           si::sha256File(fp(large))==sha,"032_13 cancelled import registered a file or changed source/preferences");
   }
   w.revisionBox->setCurrentIndex(0);w.run({si::Metric::RL});settle(w);
   check(!w.results.empty() && !w.lastRevisions.empty(),"Expected old analysis snapshot");
   const auto oldName=w.revisions[0].name;
   w.invalidateRevisionResults(oldName);
   check(std::none_of(w.results.begin(),w.results.end(),[&](const si::Result &r){return r.revision==ss(oldName);}) &&
         std::none_of(w.lastJobs.begin(),w.lastJobs.end(),[&](const si::Job &j){return j.revision==ss(oldName);}) &&
         std::none_of(w.lastRevisions.begin(),w.lastRevisions.end(),[&](const Revision &r){return r.name==oldName;}),
         "Invalidated mapping retained stale report data");
   ModalDeadline discardDeadline;
   discardDeadline.mark("New Discard");
   choice=QMessageBox::Discard; answers.start();triggerNew();answers.stop();settle(w);
   discardDeadline.finish();
   check(w.revisions.empty() && QFileInfo(a).isFile() && QFileInfo(b).isFile() &&
         QFileInfo(c).isFile() && QFileInfo(se).isFile() && QFileInfo(saved).isFile() && QDir(otherCache).exists(),
         "Discard New removed source or other workspace");
   // Isolate the work-directory preference from the existing layout suite.
   {auto p=sparamview::preferences::store();p.remove("workspace/v1/lastDirectory");p.sync();}
 }

 static void integratedAnalysisQualification(const QString &out,QJsonObject &themeTimings) {
   using si::gui::Feature;
   using si::channel::Status;
   stage("012_49 integrated application workflow");
   QTemporaryDir fixture(QDir(out).absoluteFilePath("integration-XXXXXX"));
   check(fixture.isValid(),"Cannot create integration fixture");
   auto write=[&](const QString &name,const QByteArray &data) {
     const QString path=QDir(fixture.path()).filePath(name);
     QFile file(path);
     check(file.open(QIODevice::WriteOnly|QIODevice::Truncate),"Cannot write integration fixture");
     check(file.write(data)==data.size(),"Short integration fixture write");
     file.close();return path;
   };
   QJsonArray sources;
   // Two different single-ended, two-lane S4P revisions. Matrix order follows
   // the existing channel GUI fixture. Only forward through loss differs.
   const QJsonArray lanes{
     QJsonObject{{"id","victim"},{"name","Victim"},{"group","Fixture"},{"nearP",0},{"farP",1}},
     QJsonObject{{"id","aggressor"},{"name","Aggressor"},{"group","Fixture"},{"nearP",2},{"farP",3}}};
   for(int rev=0;rev<2;++rev) {
     QByteArray data="# GHz S RI R 50\n";
     for(int freq=0;freq<=12;++freq) {
       data+=QByteArray::number(freq);
       for(int response=0;response<4;++response)
         for(int stimulus=0;stimulus<4;++stimulus) {
           double amplitude=0;
           if(response==stimulus)amplitude=.05;
           if(response/2==stimulus/2 && response!=stimulus)
             amplitude=rev==0?.8:.5;
           if(response==0 && stimulus==2)amplitude=.04;
           if(response==1 && stimulus==2)amplitude=.08;
           data+=" "+QByteArray::number(amplitude,'g',17)+" 0";
         }
       data+="\n";
     }
     const QString name=QString("Integration_%1").arg(rev);
     const QString path=write(name+".s4p",data);
     sources.append(QJsonObject{{"name",name},{"source",path},{"channels",lanes},
       {"confirmed",true},{"signalType","Single-ended"},{"signalTypeReviewed",true}});
   }
   si::Settings cfg;
   cfg.startHz=1e9;cfg.stopHz=10e9;cfg.tdrStopSeconds=3e-9;
   const auto project=write("input.siproject",QJsonDocument(QJsonObject{
     {"format","SIAnalyzerProject"},{"schema",1},{"name","Integration"},
     {"settings",settingsJson(cfg)},{"revisions",sources},
     {"ui",QJsonObject{{"revision",0},{"group","Fixture"},
       {"selected",QJsonArray{"victim","aggressor"}},{"metric",0}}}}).toJson());
   MainWindow w;
   w.show();settle(w);
   // Fail visibly instead of hanging on an unexpected native modal dialog.
   QString unexpectedModal;
   QTimer modalGuard;modalGuard.setInterval(20);
   QObject::connect(&modalGuard,&QTimer::timeout,&w,[&]{
     if(auto *dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget())) {
       unexpectedModal=dialog->windowTitle();
       if(auto *box=qobject_cast<QMessageBox*>(dialog))unexpectedModal+=": "+box->text();
       std::cerr<<"012_49 unexpected modal: "<<unexpectedModal.toStdString()<<std::endl;
       dialog->reject();
     }
   });
   modalGuard.start();
   stage("012_49 load absolute fixture");
   w.loadProject(project,false);settle(w);
   check(unexpectedModal.isEmpty(),"Unexpected modal during integration project load");
   check(w.revisions.size()==2 && w.revisions[0].confirmed && w.revisions[1].confirmed,
         "Integration project did not restore two confirmed mappings");
   auto &manager=*w.analysisWindows;
   const auto protectedInputs=w.protectedOutputPaths();
   check(std::find(protectedInputs.begin(),protectedInputs.end(),fp(project))!=protectedInputs.end(),
         "020 project not protected");
   for(const auto &rev:w.revisions)
     check(std::find(manager.context().protectedPaths.begin(),manager.context().protectedPaths.end(),fp(rev.source))
           !=manager.context().protectedPaths.end(),"020 revision missing from analysis context");
   {
     const auto src=fp(w.revisions.front().source);
     const auto hash=si::sha256File(src);
     const QString alias=QDir(fixture.path()).filePath("source-alias.xlsx");
     si::fs::create_hard_link(src,fp(alias));
     ProtectedSaveFile blocked(alias,protectedInputs);
     check(!blocked.open(QIODevice::WriteOnly),"020 Qt hardlink output accepted");
     check(si::fs::equivalent(src,fp(alias)) && si::sha256File(src)==hash,
           "020 Qt hardlink source changed");
     QImage image(8,8,QImage::Format_ARGB32);image.fill(Qt::red);
     bool pngDenied=false;
     try {savePngFile(alias,image,nullptr,protectedInputs);} catch(const std::exception &){pngDenied=true;}
     check(pngDenied && si::sha256File(src)==hash,"020 PNG source alias accepted");
     bool reportDenied=false;
     try {writeReport(alias,{},w.revisions,si::Settings{},"020",ReportOptions{}, {},PlotSnapshot{},nullptr);}
     catch(const std::exception &){reportDenied=true;}
     check(reportDenied && si::sha256File(src)==hash,"020 Excel source alias accepted");
     const auto dest=QDir(fixture.path()).filePath("020-output.json");
     {ProtectedSaveFile good(dest,protectedInputs);
      check(good.open(QIODevice::WriteOnly) && good.write("old")==3 && good.commit(),"020 Qt normal save");}
     const auto before=si::sha256File(fp(dest));
     {ProtectedSaveFile cancelled(dest,protectedInputs);
      check(cancelled.open(QIODevice::WriteOnly) && cancelled.write("new")==3,"020 Qt stage");
      cancelled.cancelWriting();check(!cancelled.commit(),"020 cancelled Qt commit accepted");}
     check(si::sha256File(fp(dest))==before,"020 Qt cancellation changed old file");
     std::cout<<"020 Qt original and cancellation hashes "<<hash<<" "<<before<<std::endl;
   }
   check(manager.context().sources.size()==2 && !manager.action(static_cast<Feature>(3)) &&
         !manager.openWindow(static_cast<Feature>(3)),"MainWindow release menu/context contract");
   auto open=[&](Feature feature) {
     auto *action=manager.action(feature);
     check(action && action->isEnabled(),"MainWindow analysis action unavailable");
     action->trigger();
     auto *window=manager.existingWindow(feature);
     check(window && window->isWindow() && window->isVisible(),"Analysis window missing");
     return window;
   };
   auto drain=[&] {
     QElapsedTimer clock;clock.start();
     while(manager.scheduler().inFlight()!=0) {
       QApplication::processEvents(QEventLoop::AllEvents,10);
       QThread::msleep(1);
       check(clock.elapsed()<20000,"Integrated channel worker timed out");
     }
     QApplication::processEvents();
   };
   auto read=[&](const QString &path) {
     QFile file(path);check(file.open(QIODevice::ReadOnly),"Integrated export missing");
     return file.readAll();
   };
   // Exercise the production asynchronous API. No nested wait in the product.
   auto waitForExport=[&](const std::function<bool()> &predicate) {
     QElapsedTimer clock;clock.start();
     while(!predicate() && clock.elapsed()<15000) {
       QApplication::processEvents(QEventLoop::AllEvents,10);
       QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
       QThread::msleep(1);
     }
     check(predicate(),"032_15 integrated export wait timed out");
   };
   auto saveEyePng=[&](si::gui::AnalysisWindow *window,const QString &path) {
     auto result=std::make_shared<std::optional<si::gui::ExportOutcome>>();
     if(!window->startEyePngExport(path,[result](const si::gui::ExportOutcome &outcome){*result=outcome;}))
       return false;
     waitForExport([&]{return result->has_value();});
     check(!window->eyeExportRunning(),"032_15 integrated terminal state");
     return (*result)->status==si::gui::ExportStatus::Saved;
   };
   auto saveEyeCsv=[&](si::gui::AnalysisWindow *window,const QString &path) {
     auto result=std::make_shared<std::optional<si::gui::ExportOutcome>>();
     if(!window->startEyeCsvExport(path,[result](const si::gui::ExportOutcome &outcome){*result=outcome;}))
       return false;
     waitForExport([&]{return result->has_value();});
     check(!window->eyeExportRunning(),"032_16A integrated CSV terminal state");
     return (*result)->status==si::gui::ExportStatus::Saved;
   };
   auto *ild=open(Feature::Ild);
   auto *icn=open(Feature::Icn);
   auto *eye=open(Feature::Eye);
   check(ild!=icn && ild!=eye && icn!=eye,"Analysis windows share identity");
   QListWidget *items=nullptr;
   auto configure=[&] {
   auto *fit=ild->findChild<QComboBox*>("ildFitModel");
   auto *ildStop=ild->findChild<QDoubleSpinBox*>("ildStopGhz");
   items=icn->findChild<QListWidget*>("icnAggressorList");
   auto *mode=eye->findChild<QComboBox*>("eyeMode");
   auto *baud=eye->findChild<QDoubleSpinBox*>("eyeBitRateGbps");
   auto *cap=eye->findChild<QDoubleSpinBox*>("eyeAnalysisCapGhz");
   check(fit && ildStop && items && mode && baud && cap &&
         !eye->findChild<QComboBox*>("eyeProfile"),
         "Integrated feature controls missing");
   fit->setCurrentIndex(0);ildStop->setValue(10);
   mode->setCurrentIndex(1);baud->setValue(4.5);cap->setValue(10);
   auto *reference=eye->findChild<QDoubleSpinBox*>("eyeReferenceGhz");
   check(reference && std::abs(reference->value()-2.25)<1e-9,
         "Integrated Eye Nyquist reference mismatch");
   const char *fields[]={"eyeTxLowMv","eyeTxHighMv","eyeTxSourceOhm",
     "eyeRxTerminationOhm","eyeRxThresholdMv","eyeRxMinimumMv","eyeRxMaximumMv"};
   const char *electrical[]={"0","400","50","50","180","-500","1000"};
   for(int i=0;i<7;++i) {
     auto *field=eye->findChild<QLineEdit*>(fields[i]);
     check(field!=nullptr,"Integrated Eye electrical control missing");
     field->setText(QString::fromLatin1(electrical[i]));
   }
   };
   configure();
   const std::vector<si::Metric> metrics{si::Metric::RL,si::Metric::IL,
     si::Metric::NEXT,si::Metric::FEXT,si::Metric::TDR};
   w.run(metrics);settle(w);
   for(auto metric:metrics)
     check(std::any_of(w.results.begin(),w.results.end(),[&](const si::Result &r){
       return r.metric==metric && !r.plotX.empty();}),"Legacy integrated metric missing");
   const auto legacy=values(w);
   auto exercise=[&](int rev) {
     check(items->count()==2,"Integrated ICN aggressor list missing");
     items->item(0)->setCheckState(Qt::Checked);
     check(ild->runButton()->isEnabled() && icn->runButton()->isEnabled() &&
           eye->runButton()->isEnabled(),"Integrated analysis Run disabled");
     ild->runButton()->click();icn->runButton()->click();eye->runButton()->click();
     drain();
     auto usable=[](Status s){return s==Status::Valid || s==Status::Warning;};
     check(usable(ild->status()) && usable(icn->status()) && usable(eye->status()),
           "Integrated numerical worker failed");
     const QString prefix=QDir(fixture.path()).filePath(QString("rev%1-").arg(rev));
     for(const auto &protectedRev:w.revisions) {
       const auto source=protectedRev.source;
       const auto before=si::sha256File(fp(source));
       auto ildOutcome=std::make_shared<std::optional<si::gui::ExportOutcome>>();
       check(ild->startIldPngExport(source,[ildOutcome](const si::gui::ExportOutcome &outcome){
         *ildOutcome=outcome;
       }),"033_11 protected revision request did not reach worker");
       waitForExport([&]{return ildOutcome->has_value();});
       check((*ildOutcome)->status==si::gui::ExportStatus::Failed && !ild->saveIldCsv(source) &&
             !icn->saveIcnCsv(source) && !icn->saveIcnPng(source) &&
             !saveEyeCsv(eye,source) && !saveEyePng(eye,source),
             "020 extended export overwrote protected revision");
       check(si::sha256File(fp(source))==before,"020 source bytes changed");
     }
     check(ild->saveIldCsv(prefix+"ild.csv") && icn->saveIcnCsv(prefix+"icn.csv") &&
           saveEyeCsv(eye,prefix+"eye.csv"),"Integrated CSV export failed");
     check(gui03213::measure("integrated_eye_png",[&]{return saveEyePng(eye,prefix+"eye.png");}),
           "032_15 integrated PNG export failed");
     const QImage exported(prefix+"eye.png");
     check(!exported.isNull() && exported.text("SourceSHA256")==qs(w.revisions[size_t(rev)].cache->meta().sha256),
           "032_15 integrated PNG source identity");
     const auto expectedSha=qs(w.revisions[size_t(rev)].cache->meta().sha256).toUtf8();
     for(const auto &suffix:{"ild.csv","icn.csv","eye.csv"}) {
       const auto csv=read(prefix+QString::fromLatin1(suffix));
       check(csv.contains(expectedSha) && csv.contains(w.revisions[size_t(rev)].name.toUtf8()),
             "Export provenance did not match active revision");
     }
     const auto ildCsv=read(prefix+"ild.csv");
     const auto rows=ildCsv.split('\n');
     bool found=false;
     for(const auto &row:rows) {
       if(row.isEmpty() || row.startsWith('#') || row.startsWith("Frequency"))continue;
       const auto columns=row.split(',');
       bool ok=false;
       check(columns.size()==4,"Integrated ILD CSV schema");
       const double loss=columns[1].toDouble(&ok);
       check(ok && std::abs(loss+20*std::log10(rev==0?.8:.5))<1e-8,
             "Integrated ILD analytical through-loss mismatch");
       found=true;
     }
     check(found,"Integrated ILD CSV missing data");
   };
   stage("012_49 first revision analysis");
   exercise(0);
   check(values(w)==legacy,"New analysis altered legacy results");
   w.revisionBox->setCurrentIndex(1);settle(w);
   const auto forbidden=QDir(fixture.path()).filePath("stale.csv");
   check(!ild->saveIldCsv(forbidden) && !icn->saveIcnCsv(forbidden) &&
         !saveEyeCsv(eye,forbidden) && !QFileInfo::exists(forbidden),
         "Revision change left stale feature export enabled");
   stage("012_49 second revision analysis");
   exercise(1);
   check(values(w)==legacy,"Revision analysis altered legacy result set");
   // Start from English, then cover every ordered pair with loaded results and
   // all three feature windows still open. CSV bytes must remain canonical.
   auto *englishParityAction=w.findChild<QAction *>("uiLanguage_en");
   check(englishParityAction!=nullptr,"Missing English parity action");
   englishParityAction->trigger();
   check(englishParityAction->isChecked(),"English parity setup failed");
   const QString parityPrefix=QDir(fixture.path()).filePath("rev1-");
   const auto ildBefore=read(parityPrefix+"ild.csv"),icnBefore=read(parityPrefix+"icn.csv"),eyeBefore=read(parityPrefix+"eye.csv");
   const auto statusBefore=eye->status();
   const auto contextBefore=manager.context().generation;
   const auto rowOrderBefore=w.resultRows;
   check(w.table->rowCount()>0 && w.table->item(0,0),"Result tooltip fixture missing");
   w.table->selectRow(0);
   const auto selectionBefore=w.table->selectionModel()->selectedRows();
   // en->ko->ja->en->ja->ko->en covers all six ordered transitions.
   for(const auto *lang:{"ko","ja","en","ja","ko","en"}) {
     auto *action=w.findChild<QAction *>(QString("uiLanguage_")+lang);
     check(action!=nullptr,"Missing parity language action");
     action->trigger();
     check(action->isChecked(),"Parity language action not selected");
     const auto language=sparamview::ui_language::fromCode(QString::fromLatin1(lang));
     check(w.resultRows==rowOrderBefore && w.table->selectionModel()->selectedRows()==selectionBefore,"Language switch changed result row order or selection");
     for(int row=0;row<w.table->rowCount();++row) {
       const auto &result=w.results.at(w.resultRows.at(size_t(row)));
       check(w.table->item(row,0)->toolTip().contains(sparamview::ui_language::menuText("Worst margin at ",language)),"Existing result tooltip not localized");
       check(w.table->item(row,2)->text()==sparamview::ui_language::menuText(qs(si::name(result.metric)),language),"Existing result metric not localized");
     }
     const auto *eyeStatus=eye->findChild<QLabel *>("analysisStatus");
     check(eyeStatus && eyeStatus->text().contains(sparamview::ui_language::menuText("Simulated only — Not measured, no BER or PHY compliance; ",language)),"Eye simulation disclaimer not localized");
     const auto *eyeMetrics=eye->findChild<QLabel *>("eyeMetrics");
     check(eyeMetrics && eyeMetrics->text().contains("\n"+sparamview::ui_language::menuText("Original",language)+"\n"),"Original DC method presentation not localized");
     const auto *eyeMode=eye->findChild<QComboBox *>("eyeMode");
     check(!eye->findChild<QComboBox *>("eyeProfile") && eyeMode &&
           eyeMode->currentIndex()==1 &&
           eyeMode->currentText()==sparamview::ui_language::menuText("Single-ended",language),
           "Eye transfer mode localization or profile removal regressed");
     check(values(w)==legacy && eye->status()==statusBefore && manager.context().generation==contextBefore &&
           manager.scheduler().inFlight()==0,"Language switch changed computed result/context");
     check(ild->saveIldCsv(parityPrefix+"ild.csv") && icn->saveIcnCsv(parityPrefix+"icn.csv") &&
           saveEyeCsv(eye,parityPrefix+"eye.csv"),"Localized CSV export failed");
     check(read(parityPrefix+"ild.csv")==ildBefore && read(parityPrefix+"icn.csv")==icnBefore &&
           read(parityPrefix+"eye.csv")==eyeBefore,"Language switch changed canonical CSV bytes");
     // Exercise each language once on the same loaded analysis fixture.
     if(themeTimings.size()<3) {
       using sparamview::theme::Id;
       using sparamview::theme::ThemeManager;
       QJsonObject timings;
       check(ThemeManager::current()==Id::Light,"Unexpected initial theme");
       const auto metricText=w.table->item(0,2)->text();
       const auto localizedEye=eyeMetrics->text();
       struct Step { Id id; const char *label; };
       constexpr Step steps[]={{Id::Graphite,"Graphite"},{Id::Navy,"Navy"},
                               {Id::Forest,"Forest"},{Id::Light,"Light"}};
       for(const auto &[target,label]:steps) {
         const auto name=QString::fromLatin1(label);
         auto *choice=w.findChild<QAction *>(QStringLiteral("uiTheme_")+name);
         check(choice && choice->isEnabled() && !choice->isChecked(),"Theme action unavailable");
         QElapsedTimer elapsed;
         elapsed.start();
         choice->trigger();
         QApplication::processEvents();
         const auto ms=elapsed.elapsed();
         timings.insert(name,static_cast<double>(ms));
         std::cout<<"040_14 "<<lang<<" "<<label<<" "<<ms<<" ms"<<std::endl;
         check(ms<2000,"Theme transition stalled for at least two seconds");
         const auto colors=ThemeManager::colors(target);
         const auto palette=qApp->palette();
         check(choice->isChecked() && ThemeManager::current()==target &&
               palette.color(QPalette::Window)==colors.window &&
               palette.color(QPalette::Text)==colors.ink &&
               palette.color(QPalette::Highlight)==colors.accent &&
               palette.color(QPalette::HighlightedText)==colors.onAccent,
               "Theme selection and application palette disagree");
         check(action->isChecked() && w.resultRows==rowOrderBefore &&
               w.table->selectionModel()->selectedRows()==selectionBefore &&
               w.table->item(0,2) && w.table->item(0,2)->text()==metricText &&
               eyeMetrics->text()==localizedEye && eye->status()==statusBefore &&
               values(w)==legacy && manager.context().generation==contextBefore &&
               manager.scheduler().inFlight()==0,"Theme changed localization, selection or analysis");
         for(auto *panel:{ild,icn,eye}) {
           auto *runButton=panel->findChild<QPushButton *>("analysisRun");
           check(panel->isVisible() && runButton && runButton->isVisible() &&
                 panel->rect().contains(QRect(runButton->mapTo(panel,QPoint(0,0)),runButton->size())),
                 "Theme hid an analysis window or clipped Run");
         }
       }
       themeTimings.insert(QString::fromLatin1(lang),timings);
     }
     int featureIndex=0;
     for(auto *window:{ild,icn,eye}) {
       window->resize(984,688);
       QApplication::processEvents();
       check(window->width()<=984 && window->height()<=688,"Localized analysis window exceeds 1024x768 work area");
       for(const auto *name:{"analysisRun","analysisCancel","analysisCsv","analysisPng"}) {
         auto *button=window->findChild<QPushButton *>(name);
         check(button && button->isVisible() && window->rect().contains(QRect(button->mapTo(window,QPoint(0,0)),button->size())),
               "Localized analysis action clipped");
       }
       for(const auto *name:{window==eye?"eyeSettingsScroll":"analysisSettingsScroll","analysisPlotScroll"}) {
         auto *scroll=window->findChild<QScrollArea *>(name);
         check(scroll && scroll->isVisible() && scroll->viewport()->width()>0 && scroll->viewport()->height()>0,
               "Localized analysis scroll viewport inaccessible");
       }
       const auto png=QDir(out).filePath(QString("language_%1_%2.png").arg(QString::fromLatin1(lang)).arg(featureIndex++));
       check(window->grab().save(png),"Localized screen evidence save failed");
     }
   }
   // A bad output target must fail without modifying the workspace or source.
   check(!ild->saveIldCsv(fixture.path()) && values(w)==legacy,
         "Export failure damaged main analysis");
   const auto saved=QDir(fixture.path()).filePath("roundtrip.siproject");
   w.groupBox->setCurrentIndex(0);w.aggressorBox->setCurrentIndex(0);
   w.findChild<QAction *>("uiLanguage_ko")->trigger();
   w.projectPath=saved;w.saveProject();
   check(QFileInfo(saved).isFile() && !w.dirty,"Integrated project save failed");
   check(std::find(manager.context().protectedPaths.begin(),manager.context().protectedPaths.end(),fp(saved))
         !=manager.context().protectedPaths.end(),"020 Save As did not refresh protected project");
   const auto savedUi=QJsonDocument::fromJson(read(saved)).object()["ui"].toObject();
   check(savedUi["group"].toString()=="All groups" && savedUi["aggressor"].toString()=="AUTO (same group)",
         "Localized project persisted translated sentinel");
   w.findChild<QAction *>("uiLanguage_en")->trigger();
   // The default remains the original PNG qualification. The same real
   // File New/Exit paths are also exercised by the CSV-specific QA invocation.
   const bool csvLifecycle=qEnvironmentVariableIsSet("SPARAMVIEW_EYE_EXPORT_LIFECYCLE_CSV");
   // Hold an export immediately before authorization while the independent
   // verified numerical snapshot is retired safely.
   struct ExportGate {
     std::atomic_bool arrived{false},release{false},callback{false};
   };
   struct ReleaseExport {
     std::shared_ptr<ExportGate> gate;
     ~ReleaseExport(){gate->release.store(true);}
   };
   auto holdExport=[&](const QString &path,const std::shared_ptr<ExportGate> &gate) {
     const auto callback=[gate](const si::gui::ExportOutcome &){gate->callback.store(true);};
     const auto probe=[gate](si::gui::ExportStage stage) {
         if(stage!=si::gui::ExportStage::BeforeCommit)return;
         gate->arrived.store(true);
         QElapsedTimer deadline;deadline.start();
         while(!gate->release.load() && deadline.elapsed()<12000)QThread::msleep(2);
       };
     check(csvLifecycle?eye->startEyeCsvExport(path,callback,probe):
                        eye->startEyePngExport(path,callback,probe),"Integrated held Eye export request failed");
     waitForExport([&]{return gate->arrived.load();});
   };
   const auto newPng=write(csvLifecycle?"03216a-new-existing.csv":"03215-new-existing.png","ORIGINAL NEW TARGET");
   const auto newBytes=read(newPng);
   auto newGate=std::make_shared<ExportGate>();
   ReleaseExport releaseNew{newGate};
   holdExport(newPng,newGate);
   // Hold a real verified source snapshot inside the same scheduler used by
   // Eye. This lifetime probe is separate from the actual Eye runs above.
   // A bounded release guard prevents hangs even if an assertion throws.
   stage("012_49 held source snapshot retirement");
   struct Gate { std::atomic_bool acquired{false}, release{false}, readOk{false}; };
   auto gate=std::make_shared<Gate>();
   struct ReleaseGate {
     std::shared_ptr<Gate> gate;
     ~ReleaseGate(){gate->release.store(true);}
   } releaseGate{gate};
   {
     const auto &rev=w.revisions[1];
     const auto generation=manager.context().generation;
     check(eye->startWork([cache=rev.cache,mapping=rev.channels,
           name=ss(rev.name),generation,gate](const std::atomic_bool &,
           std::atomic_int &)->si::gui::WorkOutcome {
       auto snapshot=si::channel::SourceSnapshot::capture(cache,mapping,name,generation,generation);
       gate->acquired.store(true);
       QElapsedTimer hold;hold.start();
       while(!gate->release.load() && hold.elapsed()<15000) QThread::msleep(1);
       if(!gate->release.load())throw si::Error("Snapshot hold timed out");
       const auto trace=si::channel::extract(snapshot,"victim",si::Metric::IL);
       if(trace.frequencyHz.empty())throw si::Error("Retired source unreadable");
       gate->readOk.store(true);
       return {Status::Valid,QStringLiteral("Held snapshot lifetime probe")};
     }),"Could not start held snapshot worker");
   }
   QElapsedTimer acquire;acquire.start();
   while(!gate->acquired.load() && acquire.elapsed()<5000) {
     QApplication::processEvents();QThread::msleep(1);
   }
   check(gate->acquired.load(),"Worker did not acquire source snapshot");
   const auto retired=w.workspaceCache->path();
   auto *newAction=w.findChild<QAction *>("newWorkspaceAction");
   check(newAction,"032_15 actual File New action missing");
   gui03213::measure("integrated_new_workspace",[&]{newAction->trigger();settle(w);});
   check(unexpectedModal.isEmpty() && w.revisions.empty() &&
         manager.scheduler().inFlight()>0 && QDir(retired).exists() &&
         !manager.existingWindow(Feature::Ild) && !manager.existingWindow(Feature::Icn) &&
         !manager.existingWindow(Feature::Eye),
         "New removed cache before held source worker released");
   newGate->release.store(true);
   gui03213::measure(csvLifecycle?"integrated_eye_csv_new_drain":"integrated_eye_png_new_drain",[&]{
     waitForExport([&]{return !manager.scheduler().exportRunning();});
   });
   check(!newGate->callback.load() && read(newPng)==newBytes,
         "032_15 actual File New changed pending PNG destination or published obsolete callback");
   gate->release.store(true);drain();
   check(gate->readOk.load(),"Held worker could not read retired source");
   QElapsedTimer cleanup;cleanup.start();
   while(QDir(retired).exists() && cleanup.elapsed()<5000) {
     QApplication::processEvents();QThread::msleep(10);
   }
   check(w.revisions.empty() && w.results.empty() && manager.context().sources.isEmpty() &&
         !QFileInfo::exists(forbidden) && !QDir(retired).exists(),"New retained stale results or retired cache");
   stage("012_49 project reload");
   w.loadProject(saved,false);settle(w);
   check(unexpectedModal.isEmpty(),"Unexpected modal during integration project reload");
   check(w.revisions.size()==2 && w.revisionBox->currentIndex()==1 &&
         manager.context().sources.size()==2 &&
         manager.context().sources[1].mappingConfirmed,"Integrated project restore failed");
   w.run(metrics);settle(w);
   check(values(w)==legacy,"Legacy results changed after project roundtrip");
   ild=open(Feature::Ild);icn=open(Feature::Icn);eye=open(Feature::Eye);
   check(!ild->saveIldCsv(forbidden) && !icn->saveIcnCsv(forbidden) &&
         !saveEyeCsv(eye,forbidden) && !QFileInfo::exists(forbidden),
         "Reopened analysis window published stale results");
   configure();
   exercise(1);
   check(unexpectedModal.isEmpty(),"Unexpected modal during integrated workflow");
   w.dirty=false;
   const auto exitPng=write(csvLifecycle?"03216a-exit-existing.csv":"03215-exit-existing.png","ORIGINAL EXIT TARGET");
   const auto exitBytes=read(exitPng);
   auto exitGate=std::make_shared<ExportGate>();
   ReleaseExport releaseExit{exitGate};
   holdExport(exitPng,exitGate);
   auto *exitAction=w.findChild<QAction *>("exitApplicationAction");
   check(exitAction,"032_15 actual File Exit action missing");
   gui03213::measure(csvLifecycle?"integrated_eye_csv_exit":"integrated_eye_png_exit",[&]{exitAction->trigger();});
   check(!w.isVisible() && !manager.existingWindow(Feature::Eye) && unexpectedModal.isEmpty(),
         "032_15 actual File Exit did not retire Eye");
   exitGate->release.store(true);
   gui03213::measure(csvLifecycle?"integrated_eye_csv_exit_drain":"integrated_eye_png_exit_drain",[&]{
     waitForExport([&]{return !manager.scheduler().exportRunning();});
   });
   check(!exitGate->callback.load() && read(exitPng)==exitBytes,
         "032_15 actual File Exit changed pending PNG or published obsolete callback");
   modalGuard.stop();
   check(QFileInfo(saved).isFile(),"Workspace lifecycle removed saved project");
   {auto p=sparamview::preferences::store();p.remove("workspace/v1/lastDirectory");p.sync();}
   if(csvLifecycle)std::cout<<"032_16A_CSV_FILE_NEW_EXIT_PASS"<<std::endl;
   stage("012_49 integrated application workflow passed");
 }
 static void languageMenuQualification() {
  using namespace sparamview::preferences;
  // Start with no saved language. The selector itself must stay readable
  // in English while the rest of the window follows the selected language.
  {auto p=store();p.remove("ui/v1/language");p.sync();}
  auto verify=[](MainWindow &w, const QString &file, const QString &selected) {
   auto *menu=w.findChild<QMenu *>("uiLanguageMenu");
   check(menu && menu->title()=="Language","Language menu must remain English");
   const QStringList labels={"English","Korean","Japanese"};
   check(menu->actions().size()==3,"Language action count");
   int checked=0;
   for(int i=0;i<3;++i) {
    auto *a=menu->actions()[i];
    check(a->text()==labels[i],"Language action must remain English");
    if(a->isChecked()) {++checked;check(a->text()==selected,"Wrong language selected");}
   }
   check(checked==1,"Language choice must be exclusive");
   check(w.menuBar()->actions().front()->text()==file,"File menu localization");
  };
  {
   MainWindow w;
   verify(w,"File","English");
   auto *ko=w.findChild<QAction *>("uiLanguage_ko");
   auto *ja=w.findChild<QAction *>("uiLanguage_ja");
   auto *en=w.findChild<QAction *>("uiLanguage_en");
   check(ko && ja && en,"Missing stable language action");
   // 024_16: explicit reviewed menu oracle, independent of menuText().
   // The menu tree includes top-level actions and excludes separators.
   struct ExpectedMenu {const char *parent,*en,*ko,*ja;};
   const ExpectedMenu expectedMenus[]={
    {"", "File", "파일", "ファイル"},
    {"File", "New", "새로 만들기", "新規作成"},
    {"File", "Open Touchstone...", "Touchstone 열기...", "Touchstoneを開く..."},
    {"File", "Open Project...", "프로젝트 열기...", "プロジェクトを開く..."},
    {"File", "Save Project", "프로젝트 저장", "プロジェクトを保存"},
    {"File", "Save Project As...", "다른 이름으로 프로젝트 저장...", "名前を付けてプロジェクトを保存..."},
    {"File", "Export Excel Workbook...", "Excel 통합 문서 내보내기...", "Excelブックをエクスポート..."},
    {"File", "Export Plot as PNG...", "그래프를 PNG로 내보내기...", "グラフをPNGでエクスポート..."},
    {"File", "Export Selected Trace as CSV...", "선택한 Trace를 CSV로 내보내기...", "選択したトレースをCSVでエクスポート..."},
    {"File", "Exit", "종료", "終了"},
    {"", "Channel Mapping", "Channel Mapping", "チャネルマッピング"},
    {"Channel Mapping", "Edit / Confirm Mapping...", "Mapping 편집 / 확인...", "マッピングの編集 / 確認..."},
    {"Channel Mapping", "Import Mapping CSV...", "Mapping CSV 가져오기...", "マッピングCSVをインポート..."},
    {"Channel Mapping", "Export Mapping CSV...", "Mapping CSV 내보내기...", "マッピングCSVをエクスポート..."},
    {"", "View", "보기", "表示"},
    {"View", "Split View", "분할 보기", "分割表示"},
    {"View", "Maximize Plot", "그래프 최대화", "グラフを最大化"},
    {"View", "Maximize Results", "결과 최대화", "結果を最大化"},
    {"View", "Channel List", "Channel 목록", "チャネル一覧"},
    {"View", "Analysis Settings", "분석 설정", "解析設定"},
    {"View", "Full Screen", "전체 화면", "全画面"},
    {"View", "Reset Layout", "레이아웃 초기화", "レイアウトをリセット"},
    {"View", "Theme", "테마", "テーマ"},
    {"Theme", "Light", "Light", "Light"},
    {"Theme", "Graphite", "Graphite", "Graphite"},
    {"Theme", "Navy", "Navy", "Navy"},
    {"Theme", "Forest", "Forest", "Forest"},
    {"Theme", "User themes", "사용자 테마", "ユーザーテーマ"},
    {"Theme", "Import and apply INI…", "INI 가져와 적용…", "INI を読み込んで適用…"},
    {"Theme", "Export current theme…", "현재 테마 내보내기…", "現在のテーマを書き出す…"},
    {"Theme", "Reload current theme", "현재 테마 다시 읽기", "現在のテーマを再読み込み"},
    {"Theme", "Open theme folder", "테마 폴더 열기", "テーマフォルダーを開く"},
    {"Theme", "Remove current theme…", "현재 테마 삭제…", "現在のテーマを削除…"},
    {"View", "Use current theme for PNG", "PNG에 현재 테마 사용", "PNGに現在のテーマを使用"},
    {"", "Analysis", "분석", "解析"},
    {"Analysis", "ILD", "ILD", "ILD"},
    {"Analysis", "ICN", "ICN", "ICN"},
    {"Analysis", "Eye Diagram", "Eye Diagram", "アイダイアグラム"},
    {"", "Limit", "판정 기준", "判定基準"},
    {"Limit", "Save Preset...", "프리셋 저장...", "プリセットを保存..."},
    {"Limit", "Load Preset...", "프리셋 불러오기...", "プリセットを読み込む..."},
    {"Limit", "Edit Frequency Limits...", "주파수별 판정 기준 편집...", "周波数別判定基準を編集..."},
    {"", "Tools", "도구", "ツール"},
    {"Tools", "Open Sample Project", "예제 프로젝트 열기", "サンプルプロジェクトを開く"},
    {"Tools", "Verify Source SHA-256", "원본 SHA-256 검증", "元ファイルのSHA-256を検証"},
    {"", "About", "프로그램 정보", "このアプリについて"},
    {"", "Language", "Language", "Language"},
    {"Language", "English", "English", "English"},
    {"Language", "Korean", "Korean", "Korean"},
    {"Language", "Japanese", "Japanese", "Japanese"},
   };
   struct MenuState {
     QAction *action; QMenu *menu; QActionGroup *group;
     QString parent; QString name; QList<QKeySequence> shortcuts;
     QAction::MenuRole role; bool checkable,checked,enabled,visible;
   };
   auto snapshotMenus=[&] {
     std::vector<MenuState> result;
     auto capture=[&](auto &&self,QAction *a,const QString &parent)->void {
       if(a->isSeparator()) return;
       result.push_back({a,a->menu(),a->actionGroup(),parent,a->objectName(),
         a->shortcuts(),a->menuRole(),a->isCheckable(),a->isChecked(),a->isEnabled(),a->isVisible()});
       if(auto *m=a->menu()) for(auto *child:m->actions()) self(self,child,a->text());
     };
     for(auto *a:w.menuBar()->actions()) capture(capture,a,QString());
     return result;
   };
   auto baselineMenus=snapshotMenus();
   auto verifyMenus=[&](int language) {
     const auto actual=snapshotMenus();
     const auto count=sizeof(expectedMenus)/sizeof(expectedMenus[0]);
     check(actual.size()==count && baselineMenus.size()==count,"024_16 menu inventory count");
     for(size_t i=0;i<count;++i) {
       const auto &e=expectedMenus[i]; const auto &a=actual[i]; const auto &b=baselineMenus[i];
       const auto label=QString::fromUtf8(language==1?e.ko:language==2?e.ja:e.en);
       QString parent=QString::fromUtf8(e.parent);
       for(const auto &p:expectedMenus) if(parent==QString::fromUtf8(p.en) && !parent.isEmpty()) {
         parent=QString::fromUtf8(language==1?p.ko:language==2?p.ja:p.en);break;
       }
       if(a.action->text()!=label || a.parent!=parent)
         throw si::Error(("024_16 menu label or hierarchy: "+std::string(e.en)));
       check(a.action==b.action && a.menu==b.menu && a.group==b.group && a.name==b.name &&
             a.shortcuts==b.shortcuts && a.role==b.role && a.checkable==b.checkable &&
             a.enabled==b.enabled && a.visible==b.visible,"024_16 menu identity or state changed");
       const bool languageChoice=QString::fromUtf8(e.parent)==QStringLiteral("Language");
       check(languageChoice || a.checked==b.checked,"024_16 non-language checked state changed");
     }
   };
   verifyMenus(0);
   const auto before=QLocale().name();
   const double limit=w.limitValues[0]->value();
   auto *newAction=w.findChild<QAction *>("newWorkspaceAction");
   check(newAction!=nullptr,"Missing New action");
   auto *exitAction=w.findChild<QAction *>("exitApplicationAction");
   check(exitAction!=nullptr,"Missing Exit action");
   const auto shortcut=newAction->shortcut();
   const int marker=w.markerBox->currentIndex(), performance=w.performanceBox->currentIndex();
   using si::gui::Feature;
   auto *ild=w.analysisWindows->openWindow(Feature::Ild);
   auto *icn=w.analysisWindows->openWindow(Feature::Icn);
   auto *eye=w.analysisWindows->openWindow(Feature::Eye);
   check(ild && icn && eye,"Analysis windows missing");
   const auto generation=w.analysisWindows->context().generation;
   auto *direction=eye->findChild<QComboBox *>("analysisDirection");
   auto *manual=eye->findChild<QPushButton *>("analysisRun");
   check(direction && manual,"Eye language controls missing");
   direction->setCurrentIndex(1);
   const auto originalStatus=eye->status();
   auto fixedLabels=[&](const QString &source,const QString &victim,const QString &cancel,const QString &csv,const QString &settings){
     for(auto *window:{ild,icn,eye}) {
       bool sourceFound=false,victimFound=false;
       for(auto *label:window->findChildren<QLabel *>()) {
         sourceFound|=label->text()==source;
         victimFound|=label->text()==victim;
       }
       check(sourceFound && victimFound,"Localized form label binding failed");
       check(window->findChild<QPushButton *>("analysisCancel")->text()==cancel &&
             window->findChild<QPushButton *>("analysisCsv")->text()==csv &&
             window->findChild<QToolButton *>("analysisSettingsToggle")->text()==settings,
             "Localized fixed button binding failed");
     }
   };
   auto glyphs=[&]{
     check(!qApp->property("sparamview.japaneseFontFamily").toString().isEmpty(),"Bundled Japanese font not loaded");
     QTextLayout layout(QString::fromUtf8("日本語 ソース 設定 カタカナ ひらがな"),eye->font());
     layout.beginLayout();auto line=layout.createLine();line.setLineWidth(10000);layout.endLayout();
     int count=0;
     for(const auto &run:layout.glyphRuns())for(auto index:run.glyphIndexes()){
       check(index!=0,"Japanese glyph fallback produced missing glyph");++count;
     }
     check(count>0,"Japanese glyph layout was empty");
   };
   glyphs();
   auto checkGuides=[&] {
    for(auto *window:{ild,icn,eye}) {
     auto *guide=window->findChild<QLabel *>("analysisInterpretation");
     check(guide && guide->wordWrap() && guide->text().count("\n\n")>=3,
           "Analysis interpretation must have separated readable paragraphs");
    }
   };
   baselineMenus=snapshotMenus();
   verifyMenus(0);
   // Retain the 100 cycles / 300 switches, alternating the order so both
   // directions are exercised without increasing the stress-test budget.
   auto verifyKorean=[&]{
    ko->trigger();verify(w,QString::fromUtf8("파일"),"Korean");verifyMenus(1);
    check(newAction->text()==QString::fromUtf8("새로 만들기"),"Korean New action");
    check(exitAction->text()==QString::fromUtf8("종료"),"Korean Exit action");
    check(w.tabs->tabText(0)==QString::fromUtf8("그래프"),"Korean plot tab");
    check(w.quickButton->text()==QString::fromUtf8("빠른 분석"),"Korean quick analysis button");
    check(manual->text()==QString::fromUtf8("수동 실행"),"Korean open Eye Run Manual");
    check(direction->itemText(1)==QString::fromUtf8("역방향"),"Korean open Eye direction");
    check(eye->windowTitle().contains("Eye Diagram"),"Korean Eye Diagram terminology changed");
    checkGuides();
    fixedLabels(QString::fromUtf8("원본 / Revision"),QString::fromUtf8("피간섭 Channel"),QString::fromUtf8("취소"),QString::fromUtf8("CSV 내보내기"),QString::fromUtf8("설정"));
    check(QCoreApplication::translate("QPlatformTheme","Cancel")==QString::fromUtf8("취소"),"Korean framework dialog translation");
   };
   auto verifyJapanese=[&]{
    ja->trigger();verify(w,QString::fromUtf8("ファイル"),"Japanese");verifyMenus(2);
    check(newAction->text()==QString::fromUtf8("新規作成"),"Japanese New action");
    check(exitAction->text()==QString::fromUtf8("終了"),"Japanese Exit action");
    check(w.tabs->tabText(0)==QString::fromUtf8("グラフ"),"Japanese plot tab");
    check(w.quickButton->text()==QString::fromUtf8("クイック解析"),"Japanese quick analysis button");
    check(manual->text()==QString::fromUtf8("手動実行"),"Japanese open Eye Run Manual");
    check(direction->itemText(1)==QString::fromUtf8("逆方向"),"Japanese open Eye direction");
    checkGuides();
    fixedLabels(QString::fromUtf8("ソース / リビジョン"),QString::fromUtf8("ビクティムチャネル"),QString::fromUtf8("キャンセル"),QString::fromUtf8("CSVエクスポート"),QString::fromUtf8("設定"));
    check(QCoreApplication::translate("QPlatformTheme","Cancel")==QString::fromUtf8("キャンセル"),"Japanese framework dialog translation");
   };
   auto verifyEnglish=[&]{
    en->trigger();verify(w,"File","English");verifyMenus(0);
    check(newAction->text()=="New","English New action");
    check(exitAction->text()=="Exit","English Exit action");
    checkGuides();
    fixedLabels("Source / Revision","Victim Channel","Cancel","Export CSV","Settings");
    check(QCoreApplication::translate("QPlatformTheme","Cancel")=="Cancel","English framework dialog translation");
    check(manual->text()=="Run Manual" && direction->currentIndex()==1 && eye->status()==originalStatus && w.analysisWindows->context().generation==generation,"Language changed analysis state");
   };
   // Reuse the open windows across switches. Returning to English must
   // restore labels without changing the active analysis or project state.
   for(int cycleIndex=0;cycleIndex<100;++cycleIndex) {
    if (cycleIndex%2==0) { verifyKorean();verifyJapanese(); }
    else { verifyJapanese();verifyKorean(); }
    verifyEnglish();
   }
   check(QLocale().name()==before && si::exactValue(w.limitValues[0]->value(), limit) &&
         newAction->shortcut()==shortcut && !w.dirty &&
         w.markerBox->currentIndex()==marker && w.performanceBox->currentIndex()==performance,
         "Menu language mutated application state");
   ja->trigger();
   ild->close();icn->close();eye->close();QApplication::processEvents();
  }
  // Reopen to test persistence, then seed an unsupported preference and
  // verify the English fallback independently of the current window.
  {MainWindow w;verify(w,QString::fromUtf8("ファイル"),"Japanese");}
  {auto p=store();p.setValue("ui/v1/language","unsupported");p.sync();}
  {MainWindow w;verify(w,"File","English");}
  {auto p=store();p.remove("ui/v1/language");p.sync();}
 }
 static void preferencesQualification(const QString &out) {
  using namespace sparamview::preferences;
  const double expected[] = {-10, -3, -20, -20};
  {
   // Check the fresh widgets before synchronization so loading the model
   // cannot conceal an incorrect default in a control.
   MainWindow w;
   for (int i=0;i<4;++i) {
    check(si::exactValue(w.limitValues[i]->value(), expected[i]),"Fresh GUI limit mismatch");
    check(!w.limits[i]->isChecked(),"Fresh GUI limit unexpectedly enabled");
   }
   check(w.tolerance->value()==10 && !w.tdrLimit->isChecked(),"TDR symmetric tolerance default");
   w.syncSettings();
   const auto saved = settingsJson(w.settings);
   const auto roundtrip = settingsFromJson(saved);
   // Change one field at a time in an otherwise valid project. The nearest
   // double above one catches rounding as well as integer truncation.
   const double fractional=std::nextafter(1.,2.);
   for (auto key : {"markers", "performance", "quick", "tdrTerminations"}) {
     auto invalid=saved;
     if (QString(key)=="quick" || QString(key)=="tdrTerminations")
       invalid[key]=QJsonArray{fractional};
     else
       invalid[key]=fractional;
     bool rejected=false;
     try { (void)settingsFromJson(invalid); } catch (const si::Error &) { rejected=true; }
     check(rejected,"Fractional project integer accepted");
   }
   // Mapping permits -1 for an unassigned port. A conversion failure
   // must never be silently interpreted as that valid sentinel.
   bool invalidPort=false;
   try { (void)channelFromJson(QJsonObject{{"nearP",fractional}}); }
   catch (const si::Error &) { invalidPort=true; }
   check(invalidPort && channelFromJson(QJsonObject{{"nearP",-1}}).nearP==-1,
         "Port must be integral and allow the unassigned sentinel");
   check(roundtrip.rl.constant==-10 && roundtrip.il.constant==-3 &&
         roundtrip.next.constant==-20 && roundtrip.fext.constant==-20,
         "Default GUI/model roundtrip");
   auto legacy = saved;
   auto limits = legacy["limits"].toArray();
   auto old = limits[0].toObject();
   old["constant"]=0; old["enabled"]=true;
   limits[0]=old; legacy["limits"]=limits;
   const auto loaded = settingsFromJson(legacy);
   check(loaded.rl.constant==0 && loaded.rl.enabled,"Explicit legacy settings not preserved");
  }
  const auto dir=QDir(out).absoluteFilePath(QStringLiteral("Preference 한글 space"));
  check(QDir().mkpath(dir),"Cannot create preference directory fixture");
  const auto path=QDir(dir).filePath("sample.s2p");
  QFile fixture(path);
  check(fixture.open(QIODevice::WriteOnly),"Cannot create preference file");
  fixture.close();
  rememberFile(path);
  check(workingDirectory()==dir && workingDirectory(true)==dir,"Working directory roundtrip");
  check(saveSuggestion("report.csv")==QDir(dir).filePath("report.csv"),"Save suggestion");
  rememberFile({});
  check(workingDirectory()==dir,"Cancelled path changed working directory");
  {auto p=store(); p.setValue("workspace/v1/lastDirectory",QDir(dir).filePath("missing"));p.sync();}
  check(usableDirectory(workingDirectory()) && workingDirectory()!=QDir(dir).filePath("missing"),
        "Missing directory fallback");
  {auto p=store(); p.setValue("workspace/v1/lastDirectory",42);p.sync();}
  check(usableDirectory(workingDirectory()),"Corrupt directory fallback");
  const QRect monitor(-1280, 20, 1280, 700);
  const QMargins nativeFrame(8,32,8,8);
  for(const auto &area:{QRect(0,0,1024,728),QRect(-1024,-200,820,570),QRect(1920,40,680,420)}) {
   const auto client=boundedDialogClientSize(QSize(980,620),area,nativeFrame);
   const QSize frame(client.width()+16,client.height()+40);
   const QRect bounds(centeredDialogFrame(frame,area),frame);
   check(area.adjusted(8,8,-8,-8).contains(bounds),"Import dialog logical work area/frame contract");
  }
  {
   QDialog dialog;dialog.setObjectName("genericGeometryProbe");
   auto *outer=new QVBoxLayout(&dialog);
   auto *body=sparamview::geometry::scrollColumn(outer);
   auto *label=new QLabel(QString(4000,QLatin1Char('x')));label->setWordWrap(true);body->addWidget(label);
   auto *footer=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);outer->addWidget(footer);
   sparamview::geometry::prepareDialog(dialog,QSize(8000,6000));
   dialog.show();QApplication::processEvents();
   check(dialog.screen() && dialog.screen()->availableGeometry().contains(dialog.frameGeometry()) &&
         dialog.rect().contains(QRect(footer->mapTo(&dialog,QPoint(0,0)),footer->size())),
         "Shared dialog geometry or fixed footer escaped screen");
   dialog.close();
  }
  const auto centered=centeredNormalGeometry(QSize(900,500),monitor);
  check(centered==QRect(-1090,120,900,500),"Negative screen center");
  const auto clipped=centeredNormalGeometry(QSize(8000,4000),monitor);
  check(clipped==QRect(-1264,52,1248,636) && monitor.contains(clipped),"Monitor bounds");
  const auto odd=centeredNormalGeometry(QSize(901,501),monitor);
  check(odd==QRect(-1091,119,901,501),"Odd-sized window center");
  {auto p=store();p.remove("workspace/v1/windowNormalSize");p.remove("workspace/v1/windowMaximized");p.sync();}
  check(readWindowState().maximized,"Missing window state must maximize");
  {
   MainWindow w(true); w.showWithSavedWindowState();
    check(w.isMaximized(),"Fresh window not maximized");
    w.startDeferredCacheCleanup();
    const auto platform=QGuiApplication::platformName();
    if(platform=="windows" || platform=="cocoa") {
      QElapsedTimer timer; timer.start();
      while((!w.windowHandle() || !w.windowHandle()->isExposed()) && timer.elapsed()<10000) {
        QApplication::processEvents(QEventLoop::AllEvents,20); QThread::msleep(10);
      }
      check(w.windowHandle() && w.windowHandle()->isExposed(),"Native initial window was not exposed");
    }
    QApplication::processEvents();
    w.close();
  }
  writeWindowState({QSize(900,600),false});
  {const auto state=readWindowState();check(!state.maximized && state.normalSize==QSize(900,600),"Normal state roundtrip");}
  {
   MainWindow w;w.showWithSavedWindowState();
   check(!w.isMaximized() && !w.isMinimized(),"Normal state not restored");
   w.close();
  }
  writeWindowState({QSize(1000,700),true});
  {const auto state=readWindowState();check(state.maximized && state.normalSize==QSize(1000,700),"Maximized state roundtrip");}
  {auto p=store();p.setValue("workspace/v1/windowNormalSize","bad");p.sync();}
  check(readWindowState().maximized && !readWindowState().normalSize.isValid(),"Corrupt state fallback");
  {auto p=store();p.remove("workspace/v1/lastDirectory");p.remove("workspace/v1/windowNormalSize");p.remove("workspace/v1/windowMaximized");p.sync();}
 }
 static void persistence(MainWindow&w) {
  check(w.tableTextSize->currentData().toInt()==18,"Table font preference not restored");
  check(w.workspaceMode==0,"Unexpected startup focus");
  w.dirty=false;
 }
};
int main(int argc,char**argv){
 QApplication app(argc,argv);app.setApplicationName("SParamView-WorkspaceTests");
 if(argc<3)return 2;QString out=QString::fromLocal8Bit(argv[2]);QDir().mkpath(out);
 QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,out+"/preferences");
 {QSettings p(QSettings::IniFormat,QSettings::UserScope,"SParamView",app.applicationName());p.clear();}
 QLocale::setDefault(QLocale(QLocale::German,QLocale::Germany));
 applyLightTheme(app);check(QLocale().decimalPoint()==".","Technical UI must use decimal points");QFontDatabase::addApplicationFont(QCoreApplication::applicationDirPath()+"/fonts/NanumGothic-Regular.ttf");
#ifdef Q_OS_WIN
 QFont::insertSubstitution("Segoe UI","NanumGothic");
#else
 check(!app.styleSheet().contains("Segoe UI"),"Non-Windows stylesheet requires a native font");
#endif
 try{
  if(QString::fromLocal8Bit(argv[1])=="--display-probe") {
    const auto data=QJsonDocument(displayProbe::moveWindow()).toJson();
    QFile file(out+"/moves.json");
    check(file.open(QIODevice::WriteOnly) && file.write(data)==data.size(),"040_15 save samples");
    return 0;
  }
  QSize size(argc>3?QString::fromLocal8Bit(argv[3]).toInt():1440,argc>4?QString::fromLocal8Bit(argv[4]).toInt():980);
  WorkspaceProbe::widgetOwnershipQualification();
  localizationCatalogQualification();
  fileDialogNavigationQualification(out);
  WorkspaceProbe::languageMenuQualification();
  WorkspaceProbe::preferencesQualification(out);
  WorkspaceProbe::fileWorkflowQualification(QString::fromLocal8Bit(argv[1]),out);
  if(argc>5 && QString::fromLocal8Bit(argv[5])=="--mapping-focus") {
    check(gui03213::withinBudget,"032_13 focused GUI measurement missing or exceeds stage limit");
    return 0;
  }
  QJsonObject themeTimings;
  WorkspaceProbe::integratedAnalysisQualification(out,themeTimings);
  check(themeTimings.size()==3,"Missing theme language coverage");
  WorkspaceProbe::tdrCompareQualification(out);
  QJsonObject result;
  WorkspaceProbe::stage("construct MainWindow");
  {MainWindow w;WorkspaceProbe::stage("MainWindow constructed");applyCompactAnalysisSettings(w);w.installHeaderProjectButtons();result=WorkspaceProbe::run(w,QString::fromLocal8Bit(argv[1]),out,size);}
  {MainWindow w;WorkspaceProbe::persistence(w);}
  result["040_14_theme_ms"]=themeTimings;
  result["040_15_displays"]=displayProbe::qualify();
  result["031_04_widget_ownership_qualified"]=true;result["file_dialog_navigation_qualified"]=true;result["preferences_restored"]=true;result["012_47_preferences_qualified"]=true;result["012_48_file_workflow_qualified"]=true;result["012_49_integration_qualified"]=true;QFile f(out+"/Workspace.json");check(f.open(QIODevice::WriteOnly),"Cannot save QA");f.write(QJsonDocument(result).toJson());std::cout<<QJsonDocument(result).toJson().constData();check(gui03213::withinBudget,"032_13 GUI measurement missing or exceeds stage limit");return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
