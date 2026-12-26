QT += widgets concurrent
CONFIG += release c++20
win32:CONFIG -= entrypoint
TEMPLATE = app
# Keep the executable name in sync with CMake and the Windows version resource.
TARGET = SParamView
INCLUDEPATH += include src
SOURCES += \
    src/core.cpp \
    src/core_common.cpp \
    src/touchstone.cpp \
    src/cache.cpp \
    src/mapping.cpp \
    src/termination.cpp \
    src/trace.cpp \
    src/tdr.cpp \
    src/analysis.cpp \
    src/jobs.cpp \
    src/export.cpp \
    src/workers.cpp \
    src/main.cpp \
    src/window.cpp \
    src/window_ui.cpp \
    src/window_workspace.cpp \
    src/window_mapping.cpp \
    src/window_analysis.cpp \
    src/window_results.cpp \
    src/window_plot_controller.cpp \
    src/window_project.cpp \
    src/window_export.cpp \
    src/window_validation.cpp \
    src/plot.cpp \
    src/report.cpp \
    src/theme.cpp \
    src/navigation.cpp
RESOURCES += assets/SParamView.qrc assets/themes.qrc
unix:QMAKE_RPATHDIR += $$[QT_INSTALL_LIBS]
win32 {
    RC_FILE = assets/SParamView.rc
}
