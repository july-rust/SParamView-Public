#include "app.hpp"
#include "gui/theme_manager.hpp"
#include "startup_failure.hpp"
#include <iostream>
#ifdef SPARAMVIEW_QUALIFICATION_BUILD
#ifdef Q_OS_WIN
#include <windows.h>
#endif
#include "../tests/qualification_hooks.hpp"
#endif

void applyCompactAnalysisSettings(MainWindow &window);

int main(int argc, char **argv) {
  const bool automated = sparamview::isAutomatedLaunch(argc, argv);
  // A failure before QApplication exists cannot safely display Qt UI.
  try {
#ifdef SPARAMVIEW_QUALIFICATION_BUILD
    qualification::beforeApp();
#endif
    QApplication app(argc, argv);
    try {
      QApplication::setApplicationName("SParamView");
      QApplication::setOrganizationName("SParamView");
      QApplication::setApplicationVersion(si::version);
      app.setProperty("sparamview.automated", automated);
#ifdef SPARAMVIEW_QUALIFICATION_BUILD
      qualification::afterApp(app);
#endif
      using sparamview::theme::ThemeManager;
      ThemeManager::initialize(app, ThemeManager::saved());
      QApplication::setWindowIcon(QIcon(":/SParamView.ico"));
      QFontDatabase::addApplicationFont(QCoreApplication::applicationDirPath() +
                                        "/fonts/NanumGothic-Regular.ttf");
#ifdef Q_OS_WIN
      QFont::insertSubstitution("Segoe UI", "NanumGothic");
#endif
      QFont::insertSubstitution("Noto Sans CJK KR", "NanumGothic");
      // Normal launches must not recursively delete stale cache data before
      // the user sees the main window. Automated qualification retains its
      // original synchronous cache lifecycle.
      MainWindow window(!automated);
      applyCompactAnalysisSettings(window);
      window.installHeaderProjectButtons();
      if (automated) window.show();
      else {
        window.showWithSavedWindowState();
        QTimer::singleShot(0, &window, [&window] {
          // Verify Qt has made the initial window visible before reaping.
          // Do not disturb a minimized window or steal focus from other apps.
          if (!window.isVisible() && !window.isMinimized()) window.show();
          window.startDeferredCacheCleanup();
        });
      }
#ifdef SPARAMVIEW_QUALIFICATION_BUILD
      qualification::afterWindow(app);
#endif
      auto args = app.arguments();
      if (args.size() >= 4 &&
          (args[1] == "--selftest" || args[1] == "--validate-project")) {
        bool success = false;
        QTimer::singleShot(0, [&] {
          try {
            success = args[1] == "--selftest"
                          ? window.selftest(args[2], args[3])
                          : window.validateProject(args[2], args[3]);
          } catch (const std::exception &e) {
            std::cerr << e.what() << '\n';
          } catch (...) {
            std::cerr << "Unexpected automated validation failure\n";
          }
          app.exit(success ? 0 : 1);
        });
      } else if (args.size() > 1) {
        // File-open callbacks execute after app.exec() starts: the outer
        // startup try/catch cannot intercept exceptions crossing Qt events.
        QTimer::singleShot(0, [&app, &window, args, automated] {
          try {
#ifdef SPARAMVIEW_QUALIFICATION_BUILD
            qualification::fileOpen();
#endif
            window.openPaths(args.mid(1));
          } catch (const std::exception &e) {
            sparamview::reportStartupFailure(QString::fromUtf8(e.what()),
                                              automated);
            app.exit(EXIT_FAILURE);
          } catch (...) {
            sparamview::reportStartupFailure(
                QStringLiteral("Unexpected startup file-open failure"),
                automated);
            app.exit(EXIT_FAILURE);
          }
        });
      }
      return app.exec();
    } catch (const std::exception &e) {
      return sparamview::reportStartupFailure(QString::fromUtf8(e.what()),
                                               automated);
    } catch (...) {
      return sparamview::reportStartupFailure(
          QStringLiteral("Unexpected non-standard startup exception"),
          automated);
    }
  } catch (const std::exception &e) {
    std::cerr << "SParamView initialization failed before GUI was available: "
              << e.what() << '\n';
    return EXIT_FAILURE;
  } catch (...) {
    std::cerr << "SParamView initialization failed before GUI was available: "
                 "unknown exception\n";
    return EXIT_FAILURE;
  }
}
