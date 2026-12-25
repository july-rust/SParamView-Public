#pragma once
#include <QJsonArray>
#include <QProcess>
#include <QSysInfo>
#include <QTemporaryDir>

namespace displayProbe {
inline QJsonArray moveWindow() {
  using namespace sparamview::theme;
  const auto screens=QGuiApplication::screens();
  check(screens.size()==4,"040_15 offscreen topology missing");
  MainWindow window;
  window.installHeaderProjectButtons();
  window.resize(1024,768);
  window.show();
  QJsonArray samples;
  for(auto id:{Id::Light,Id::Graphite,Id::Navy,Id::Forest}) {
    ThemeManager::apply(*qApp,id);
    for(int percent:{100,125,150,200,100}) {
      QScreen *target=nullptr;
      for(auto *screen:screens)
        if(screen->name()==QString::number(percent)) target=screen;
      check(target,"040_15 missing screen");
      window.setScreen(target);
      window.show();
      QApplication::processEvents();
      sparamview::geometry::fitWindow(&window,target,true);
      QApplication::processEvents();
      const auto frame=window.frameGeometry();
      const auto shot=window.grab();
      const double ratio=percent/100.0;
      check(window.isVisible() && window.screen()==target &&
            target->availableGeometry().contains(frame),"040_15 misplaced frame");
      check(!shot.isNull() && qAbs(window.devicePixelRatioF()-ratio)<0.001 &&
            qAbs(shot.devicePixelRatio()-ratio)<0.001 &&
            qAbs(shot.width()-window.width()*ratio)<=1 &&
            qAbs(shot.height()-window.height()*ratio)<=1,"040_15 stale capture scale");
      check(window.palette().color(QPalette::Window)==ThemeManager::colors(id).window,
            "040_15 window palette lost");
      samples.append(QJsonObject{{"theme",int(id)},{"percent",percent},
        {"x",frame.x()},{"y",frame.y()},{"width",window.width()},{"height",window.height()},
        {"dpr",shot.devicePixelRatio()},{"pxWidth",shot.width()},{"pxHeight",shot.height()}});
    }
  }
  return samples;
}

inline QJsonObject qualify() {
  QJsonObject evidence{{"platform",QGuiApplication::platformName()},
    {"arch",QSysInfo::buildCpuArchitecture()},{"screens",int(QGuiApplication::screens().size())}};
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
  // Isolate the offscreen QPA configuration from native workspace tests.
  QTemporaryDir dir;
  check(dir.isValid(),"040_15 temporary directory");
  QJsonArray displays;
  for(int percent:{100,125,150,200}) {
    const int x=percent==125 ? -2400 : (percent==150 ? 2400 : 0);
    displays.append(QJsonObject{{"name",QString::number(percent)},{"x",x},
      {"y",percent==200 ? -2160 : 0},{"width",24*percent},{"height",16*percent},
      {"logicalDpi",96*percent/100},{"logicalBaseDpi",96},{"dpr",1.0}});
  }
  QFile config(dir.filePath("screens.json"));
  const auto data=QJsonDocument(QJsonObject{{"screens",displays}}).toJson();
  check(config.open(QIODevice::WriteOnly) && config.write(data)==data.size(),"040_15 config");
  config.close();
  QProcess child;
  child.setWorkingDirectory(dir.path());
  child.setProcessChannelMode(QProcess::ForwardedChannels);
  auto env=QProcessEnvironment::systemEnvironment();
  env.insert("QT_QPA_PLATFORM","offscreen:configfile=screens.json");
  env.insert("QT_SCALE_FACTOR_ROUNDING_POLICY","PassThrough");
  env.remove("QT_SCALE_FACTOR");
  env.remove("QT_SCREEN_SCALE_FACTORS");
  child.setProcessEnvironment(env);
  child.start(QCoreApplication::applicationFilePath(),{"--display-probe",dir.path()});
  check(child.waitForFinished(45000) && child.exitStatus()==QProcess::NormalExit &&
        child.exitCode()==0,"040_15 display process failed");
  QFile file(dir.filePath("moves.json"));
  check(file.open(QIODevice::ReadOnly),"040_15 missing samples");
  const auto samples=QJsonDocument::fromJson(file.readAll()).array();
  check(samples.size()==20,"040_15 incomplete samples");
  evidence["offscreen"]=samples;
#else
  evidence["offscreen"]="requires Qt 6.12";
#endif
  return evidence;
}
}
