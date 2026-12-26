cmake_minimum_required(VERSION 3.24)
# Use the same language-independent product name in CMake, qmake and Windows resources.
project(SParamView VERSION 1.5.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(SI_BUILD_GUI "Build Qt 6 desktop application" ON)
option(SI_SANITIZE "Enable address/undefined behavior sanitizers" OFF)
option(SI_FUZZ "Build the libFuzzer Touchstone parser harness" OFF)
set(SPARAMVIEW_CORE_PARTITIONS
    src/core_common.cpp src/touchstone.cpp src/cache.cpp src/mapping.cpp
    src/termination.cpp src/trace.cpp src/tdr.cpp src/analysis.cpp
    src/jobs.cpp src/export.cpp)
add_library(si_core src/core.cpp ${SPARAMVIEW_CORE_PARTITIONS})
# Keep direct compiler replays and the analyzer on the same source list.
get_target_property(core_sources si_core SOURCES)
list(JOIN core_sources "\n" core_source_lines)
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/core-sources.txt"
     CONTENT "@core_source_lines@\n" @ONLY)
target_include_directories(si_core PUBLIC include)
if(MSVC)
  target_compile_options(si_core PUBLIC /utf-8 /W4)
else()
  target_compile_options(si_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(SI_SANITIZE AND NOT MSVC)
  target_compile_options(si_core PUBLIC -fsanitize=address,undefined,float-cast-overflow -fno-omit-frame-pointer)
  target_link_options(si_core PUBLIC -fsanitize=address,undefined,float-cast-overflow)
endif()
find_package(Threads REQUIRED)
target_link_libraries(si_core PUBLIC Threads::Threads)
add_executable(si_cli src/cli.cpp)
target_link_libraries(si_cli PRIVATE si_core)
enable_testing()
add_test(NAME independent_translation_units
         COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckIncludes.cmake")
# 012_03: independent, Qt-free v1.4.0 shared channel-analysis Core.
add_library(si_channel_analysis src/channel_analysis/common.cpp
                                src/channel_analysis/ild.cpp
                                src/channel_analysis/icn.cpp
                                src/channel_analysis/eye.cpp)
target_include_directories(si_channel_analysis PUBLIC include)
target_link_libraries(si_channel_analysis PUBLIC si_core)
# Opt-in private physical audit driver. Never included in normal builds,
# installations, package manifests or public CI input data.
add_executable(si_audit022_physical EXCLUDE_FROM_ALL tests/audit022/physical/probe.cpp)
target_link_libraries(si_audit022_physical PRIVATE si_channel_analysis)
if(MSVC)
  target_compile_options(si_channel_analysis PRIVATE /utf-8 /W4)
else()
  target_compile_options(si_channel_analysis PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(si_channel_core_tests tests/channel_analysis/channel_common_tests.cpp)
target_link_libraries(si_channel_core_tests PRIVATE si_channel_analysis)
add_test(NAME channel_common_core COMMAND si_channel_core_tests
         "${CMAKE_BINARY_DIR}/channel-common")
set_tests_properties(channel_common_core PROPERTIES TIMEOUT 90)
install(TARGETS si_channel_core_tests RUNTIME DESTINATION tests)
# 012_05: deterministic ILD oracle/edge qualification independent of Qt.
add_executable(si_ild_tests tests/channel_analysis/ild_tests.cpp)
target_link_libraries(si_ild_tests PRIVATE si_channel_analysis)
add_test(NAME channel_ild_numerics COMMAND si_ild_tests)
set_tests_properties(channel_ild_numerics PROPERTIES TIMEOUT 90)
install(TARGETS si_ild_tests RUNTIME DESTINATION tests)
# 012_06: Qt-free multi-aggressor generic ICN numerical golden qualification.
add_executable(si_icn_tests tests/channel_analysis/icn_tests.cpp)
target_link_libraries(si_icn_tests PRIVATE si_channel_analysis)
add_test(NAME channel_icn_numerics COMMAND si_icn_tests)
set_tests_properties(channel_icn_numerics PROPERTIES TIMEOUT 90)
install(TARGETS si_icn_tests RUNTIME DESTINATION tests)
# 012_07: phase-aware, fail-closed simulated NRZ eye numerical golden tests.
add_executable(si_eye_tests tests/channel_analysis/eye_tests.cpp)
target_link_libraries(si_eye_tests PRIVATE si_channel_analysis)
add_test(NAME channel_eye_numerics COMMAND si_eye_tests)
# The full 1024..65536 FFT/Samples-per-UI matrix also runs under ASan/UBSan.
set_tests_properties(channel_eye_numerics PROPERTIES TIMEOUT 300)
install(TARGETS si_eye_tests RUNTIME DESTINATION tests)
# 031_02: focused probe for sub-sample Eye Width and guarded phase interpolation.
add_executable(si_eye_031_02_probe tests/audit031_02/probe.cpp)
target_link_libraries(si_eye_031_02_probe PRIVATE si_channel_analysis)
# 032_01: exact RX range regression fixture for an independent NumPy oracle.
add_executable(si_eye_032_01_probe tests/audit032_01/probe.cpp)
target_link_libraries(si_eye_032_01_probe PRIVATE si_channel_analysis)
add_executable(si_hardening_tests tests/hardening_tests.cpp)
target_link_libraries(si_hardening_tests PRIVATE si_core)
install(TARGETS si_hardening_tests RUNTIME DESTINATION tests)
foreach(case snapshot cr_only false_noise valid_noise empty_tdr truncated_live_cache invalid_cached_frequency zero_transfer cancel_reopen parallel_import)
  add_test(NAME hardening_${case} COMMAND si_hardening_tests ${case} "${CMAKE_BINARY_DIR}/hardening/${case}")
  set_tests_properties(hardening_${case} PROPERTIES TIMEOUT 20)
endforeach()
add_executable(si_tests tests/core_tests.cpp)
target_link_libraries(si_tests PRIVATE si_core)
add_test(NAME core COMMAND si_tests)
add_executable(si_v116_regression_tests tests/v116_regression_tests.cpp)
target_link_libraries(si_v116_regression_tests PRIVATE si_core)
add_test(NAME v116_core_hardening COMMAND si_v116_regression_tests)
install(TARGETS si_v116_regression_tests RUNTIME DESTINATION tests)
add_executable(si_v121_regression_tests tests/v121_regression_tests.cpp)
target_link_libraries(si_v121_regression_tests PRIVATE si_core)
add_test(NAME v121_ranking_tdr_range COMMAND si_v121_regression_tests)
install(TARGETS si_v121_regression_tests RUNTIME DESTINATION tests)
add_executable(si_algorithm_regression_tests tests/algorithm_regression_tests.cpp)
target_link_libraries(si_algorithm_regression_tests PRIVATE si_core)
add_test(NAME algorithm_boundary_regressions COMMAND si_algorithm_regression_tests)
install(TARGETS si_algorithm_regression_tests RUNTIME DESTINATION tests)
add_executable(si_direction_tests tests/direction_tests.cpp)
target_link_libraries(si_direction_tests PRIVATE si_core)
add_test(NAME bidirectional_direction_delta COMMAND si_direction_tests "${CMAKE_BINARY_DIR}/direction-test")
install(TARGETS si_direction_tests RUNTIME DESTINATION tests)
add_executable(si_golden_tests tests/golden_tests.cpp)
target_link_libraries(si_golden_tests PRIVATE si_core)
add_test(NAME golden_touchstone_numerics COMMAND si_golden_tests "${CMAKE_BINARY_DIR}/golden-test")
install(TARGETS si_golden_tests RUNTIME DESTINATION tests)
if(SI_FUZZ)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "SI_FUZZ requires Clang/libFuzzer")
  endif()
  add_executable(si_touchstone_fuzz tests/touchstone_fuzz.cpp)
  target_link_libraries(si_touchstone_fuzz PRIVATE si_core)
  target_compile_options(si_touchstone_fuzz PRIVATE -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer)
  target_link_options(si_touchstone_fuzz PRIVATE -fsanitize=fuzzer,address,undefined)
endif()
add_executable(si_mapping_tests tests/mapping_tests.cpp)
target_link_libraries(si_mapping_tests PRIVATE si_core)
add_test(NAME mapping_and_sign COMMAND si_mapping_tests)
add_executable(si_polarity_tests tests/polarity_tests.cpp)
target_link_libraries(si_polarity_tests PRIVATE si_core)
add_test(NAME polarity_token_mapping COMMAND si_polarity_tests)
install(TARGETS si_polarity_tests RUNTIME DESTINATION tests)
if(SI_BUILD_GUI)
  set(CMAKE_AUTORCC ON)
  find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Concurrent)
  include(cmake/JapaneseFont.cmake)
  add_executable(si_session_cache_tests tests/session_cache_tests.cpp)
  target_include_directories(si_session_cache_tests PRIVATE src)
  target_compile_definitions(si_session_cache_tests PRIVATE SPARAMVIEW_CACHE_TEST_FAULTS=1)
  target_link_libraries(si_session_cache_tests PRIVATE si_core Qt6::Widgets)
  install(TARGETS si_session_cache_tests RUNTIME DESTINATION tests)
  add_test(NAME session_cache_lifecycle COMMAND si_session_cache_tests)
  set_tests_properties(session_cache_lifecycle PROPERTIES TIMEOUT 45)
  # Headless-safe error reporting is tested separately from GUI construction.
  add_executable(si_v133_startup_tests tests/v133_startup_tests.cpp)
  target_include_directories(si_v133_startup_tests PRIVATE src)
  target_link_libraries(si_v133_startup_tests PRIVATE Qt6::Widgets)
  add_test(NAME v133_startup_failure COMMAND si_v133_startup_tests)
  set_tests_properties(v133_startup_failure PROPERTIES
                       ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
  install(TARGETS si_v133_startup_tests RUNTIME DESTINATION tests)
  add_executable(si_multi_process_cache_tests tests/multi_process_cache_tests.cpp)
  target_include_directories(si_multi_process_cache_tests PRIVATE src)
  target_link_libraries(si_multi_process_cache_tests PRIVATE si_core Qt6::Core)
  install(TARGETS si_multi_process_cache_tests RUNTIME DESTINATION tests)
  add_test(NAME multi_process_cache_isolation COMMAND si_multi_process_cache_tests)
  set_tests_properties(multi_process_cache_isolation PROPERTIES TIMEOUT 90)
  add_library(si_qt_workers src/workers.cpp)
  target_include_directories(si_qt_workers PUBLIC src)
  target_link_libraries(si_qt_workers PUBLIC Qt6::Concurrent)
  # 012_04: non-blocking, feature-isolated Analysis windows and Qt worker scheduler.
  add_library(si_analysis_gui src/gui/analysis/analysis_windows.cpp)
  target_include_directories(si_analysis_gui PUBLIC src)
  target_link_libraries(si_analysis_gui PUBLIC si_channel_analysis Qt6::Widgets Qt6::Concurrent)
  add_executable(si_channel_gui_tests tests/channel_analysis/channel_gui_tests.cpp src/theme.cpp assets/checkbox.qrc assets/themes.qrc)
  target_link_libraries(si_channel_gui_tests PRIVATE si_analysis_gui Qt6::Widgets)
  target_compile_definitions(si_channel_gui_tests PRIVATE
    SI_GUI_TEST_CMAKE_VERSION="${PROJECT_VERSION}")
  add_test(NAME channel_analysis_window_lifecycle COMMAND si_channel_gui_tests)
  set_tests_properties(channel_analysis_window_lifecycle PROPERTIES
                       ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)
  install(TARGETS si_channel_gui_tests RUNTIME DESTINATION tests)
  add_executable(si_qt_tests tests/qt_tests.cpp src/plot.cpp src/theme.cpp assets/checkbox.qrc assets/themes.qrc src/navigation.cpp)
  target_link_libraries(si_qt_tests PRIVATE si_core si_qt_workers Qt6::Widgets)
  add_test(NAME qt_workers_and_labels COMMAND si_qt_tests)
  set_tests_properties(qt_workers_and_labels PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 45)
  set(SPARAMVIEW_WINDOW_PARTITIONS
      src/window_ui.cpp src/window_workspace.cpp src/window_mapping.cpp
      src/window_analysis.cpp src/window_results.cpp src/window_plot_controller.cpp
      src/window_project.cpp src/window_export.cpp src/window_validation.cpp)
  # Compile MainWindow once for the application, probe and five GUI tests.
  # Qualification-only hooks stay in main.cpp on the probe target.
  add_library(si_window OBJECT src/window.cpp ${SPARAMVIEW_WINDOW_PARTITIONS})
  target_link_libraries(si_window PRIVATE si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  if(MINGW)
    target_compile_options(si_window PRIVATE -fstack-protector-strong)
  endif()
  set(SPARAMVIEW_SOURCES
      src/main.cpp
      src/plot.cpp src/report.cpp src/theme.cpp assets/checkbox.qrc assets/themes.qrc src/navigation.cpp assets/SParamView.qrc)
  if(WIN32)
    list(APPEND SPARAMVIEW_SOURCES assets/SParamView.rc)
  endif()
  qt_add_executable(SParamView ${SPARAMVIEW_SOURCES})
  target_link_libraries(SParamView PRIVATE si_window si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  add_custom_command(TARGET SParamView POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SParamView>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SPARAMVIEW_JP_FONT}" "$<TARGET_FILE_DIR:SParamView>/fonts/")
  # Fault hooks cannot be enabled by environment or arguments in SParamView.
  qt_add_executable(si_failure_probe ${SPARAMVIEW_SOURCES})
  set_target_properties(si_failure_probe PROPERTIES WIN32_EXECUTABLE FALSE)
  target_compile_definitions(si_failure_probe PRIVATE SPARAMVIEW_QUALIFICATION_BUILD=1)
  target_link_libraries(si_failure_probe PRIVATE si_window si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  install(TARGETS si_failure_probe RUNTIME DESTINATION tests)

  # Compile standalone historical qualification probes for CodeQL. Keep them
  # out of normal builds and avoid linking their independent main() functions.
  add_library(si_codeql_qualification_sources OBJECT EXCLUDE_FROM_ALL
    tests/audit022/advanced/driver.cpp
    tests/audit022/eye/mapping_probe.cpp
    tests/audit022/eye/probe.cpp
    tests/audit022/perf_eye.cpp
    tests/audit022/perf_icn.cpp
    tests/audit031/measured_probe.cpp
    tests/audit031_02/measured_probe.cpp
    tests/audit_019_original/core_probe.cpp
    tests/open_all.cpp
    tests/ui_capture.cpp
    tests/touchstone_fuzz.cpp)
  target_include_directories(si_codeql_qualification_sources PRIVATE src include tests)
  target_link_libraries(si_codeql_qualification_sources PRIVATE
    si_core si_channel_analysis si_qt_workers si_analysis_gui Qt6::Widgets Qt6::Concurrent)

  # Compile the Windows-only short-write fallback path on Linux for CodeQL.
  # This static-only target exercises the test macro without running the probe.
  add_library(si_codeql_windows_short_write_sources OBJECT EXCLUDE_FROM_ALL
    src/mapping.cpp
    tests/file_preservation_020_short_write.cpp)
  target_include_directories(si_codeql_windows_short_write_sources PRIVATE src include tests)
  target_compile_definitions(si_codeql_windows_short_write_sources PRIVATE SI_020_MAPPING_SHORT_WRITE_TEST=1)
  target_link_libraries(si_codeql_windows_short_write_sources PRIVATE Threads::Threads)

  if(MINGW)
    target_compile_options(SParamView PRIVATE -fstack-protector-strong)
    target_link_options(SParamView PRIVATE -fstack-protector-strong)
  endif()
  set_target_properties(SParamView PROPERTIES WIN32_EXECUTABLE TRUE OUTPUT_NAME "SParamView")
  install(TARGETS SParamView RUNTIME DESTINATION .)
  install(TARGETS si_qt_tests RUNTIME DESTINATION tests)
endif()
install(TARGETS si_cli RUNTIME DESTINATION tools)
install(TARGETS si_tests si_mapping_tests RUNTIME DESTINATION tests)
install(DIRECTORY examples docs DESTINATION .)
install(FILES assets/themes/Light.ini assets/themes/Graphite.ini
              assets/themes/Navy.ini assets/themes/Forest.ini DESTINATION Themes)

install(DIRECTORY assets/fonts DESTINATION .)
if(WIN32)
  install(DIRECTORY assets/fonts DESTINATION tests)
endif()

add_executable(si_real_probe tests/real_file_probe.cpp)
target_link_libraries(si_real_probe PRIVATE si_core)
add_executable(si_termination_tests tests/termination_tests.cpp)
target_link_libraries(si_termination_tests PRIVATE si_core)
add_test(NAME termination_circuits COMMAND si_termination_tests)
add_executable(si_termination_probe tests/termination_probe.cpp)
target_link_libraries(si_termination_probe PRIVATE si_core)
install(TARGETS si_termination_tests RUNTIME DESTINATION tests)

add_executable(si_performance_tests tests/performance_tests.cpp)
target_link_libraries(si_performance_tests PRIVATE si_core)
add_test(NAME tdr_cache_invariants COMMAND si_performance_tests)
install(TARGETS si_performance_tests RUNTIME DESTINATION tests)

add_executable(si_peak_marker_022_tests tests/peak_marker_022_tests.cpp)
target_link_libraries(si_peak_marker_022_tests PRIVATE si_core)
add_test(NAME peak_marker_022_equivalence COMMAND si_peak_marker_022_tests)
set_tests_properties(peak_marker_022_equivalence PROPERTIES TIMEOUT 120)
install(TARGETS si_peak_marker_022_tests RUNTIME DESTINATION tests)

add_executable(si_mapping_policy_tests tests/mapping_policy_tests.cpp)
target_link_libraries(si_mapping_policy_tests PRIVATE si_core)
add_test(NAME mapping_confirmation_policy COMMAND si_mapping_policy_tests)
install(TARGETS si_mapping_policy_tests RUNTIME DESTINATION tests)
if(SI_BUILD_GUI)
  add_executable(si_header_ui_tests tests/header_ui_tests.cpp src/report.cpp src/plot.cpp src/navigation.cpp src/theme.cpp assets/checkbox.qrc assets/themes.qrc)
  target_link_libraries(si_header_ui_tests PRIVATE si_window si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  add_test(NAME header_project_buttons COMMAND si_header_ui_tests)
  set_tests_properties(header_project_buttons PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 45)
  install(TARGETS si_header_ui_tests RUNTIME DESTINATION tests)
  add_executable(si_workspace_tests tests/workspace_tests.cpp src/report.cpp src/plot.cpp src/navigation.cpp src/theme.cpp assets/checkbox.qrc assets/themes.qrc)
  target_link_libraries(si_workspace_tests PRIVATE si_window si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  add_custom_command(TARGET si_workspace_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets/fonts"
            "$<TARGET_FILE_DIR:si_workspace_tests>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SPARAMVIEW_JP_FONT}" "$<TARGET_FILE_DIR:si_workspace_tests>/fonts/"
    COMMENT "Mirror deployed fonts for deterministic workspace layout testing")
  add_test(NAME workspace_layout COMMAND si_workspace_tests "${CMAKE_SOURCE_DIR}/examples/demo.siproject" "${CMAKE_BINARY_DIR}/workspace-test")
  set_tests_properties(workspace_layout PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 180)
  install(TARGETS si_workspace_tests RUNTIME DESTINATION tests)
  add_executable(si_navigation_tests tests/navigation_tests.cpp src/report.cpp src/plot.cpp src/navigation.cpp src/theme.cpp assets/checkbox.qrc assets/themes.qrc)
  target_link_libraries(si_navigation_tests PRIVATE si_window si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  target_compile_definitions(si_navigation_tests PRIVATE SI_NEW_NAVIGATION)
  add_test(NAME navigation_responsiveness COMMAND si_navigation_tests "${CMAKE_BINARY_DIR}/navigation-test")
  set_tests_properties(navigation_responsiveness PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
  install(TARGETS si_navigation_tests RUNTIME DESTINATION tests)
  add_executable(si_open_tests tests/open_tests.cpp src/report.cpp src/plot.cpp src/navigation.cpp src/theme.cpp assets/checkbox.qrc assets/themes.qrc)
  target_link_libraries(si_open_tests PRIVATE si_window si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  add_test(NAME mapping_fallback_gui COMMAND si_open_tests "${CMAKE_BINARY_DIR}/open-test" fallback)
  set_tests_properties(mapping_fallback_gui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 45)
  add_test(NAME signal_type_detection_gui COMMAND si_open_tests "${CMAKE_BINARY_DIR}/signal-type-test" signaltype)
  set_tests_properties(signal_type_detection_gui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 45)
  install(TARGETS si_open_tests RUNTIME DESTINATION tests)
endif()

add_executable(si_v124_regression_tests tests/v124_regression_tests.cpp)
target_link_libraries(si_v124_regression_tests PRIVATE si_core)
foreach(case named options triangle hash numbers)
  add_test(NAME v124_${case} COMMAND si_v124_regression_tests ${case})
endforeach()
install(TARGETS si_v124_regression_tests RUNTIME DESTINATION tests)

if(SI_BUILD_GUI)
  add_executable(si_v124_gui_tests tests/v124_gui_tests.cpp src/report.cpp src/plot.cpp src/navigation.cpp src/theme.cpp assets/checkbox.qrc assets/themes.qrc)
  target_link_libraries(si_v124_gui_tests PRIVATE si_window si_core si_qt_workers si_analysis_gui Qt6::Widgets)
  foreach(case reuse dirty project_changed single_review mixed transition roundtrip workspace_switch cleanup bounded_json)
    add_test(NAME v124_gui_${case} COMMAND si_v124_gui_tests ${case} "${CMAKE_BINARY_DIR}/v124-${case}")
    set_tests_properties(v124_gui_${case} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
  endforeach()
  install(TARGETS si_v124_gui_tests RUNTIME DESTINATION tests)
endif()

add_executable(si_source_cache_integrity_021 tests/source_cache_integrity_021.cpp)
target_link_libraries(si_source_cache_integrity_021 PRIVATE si_core)
add_test(NAME source_cache_integrity_021 COMMAND si_source_cache_integrity_021)
set_tests_properties(source_cache_integrity_021 PROPERTIES TIMEOUT 90)
install(TARGETS si_source_cache_integrity_021 RUNTIME DESTINATION tests)

add_executable(si_file_preservation_020 tests/file_preservation_020.cpp)
target_link_libraries(si_file_preservation_020 PRIVATE si_core)
add_test(NAME file_preservation_020_core COMMAND si_file_preservation_020)
set_tests_properties(file_preservation_020_core PROPERTIES TIMEOUT 45)
install(TARGETS si_file_preservation_020 RUNTIME DESTINATION tests)
# Separate fault-only object code; the production library has no fault switch.
# Windows cannot portably reproduce disk-full via POSIX RLIMIT_FSIZE.
if(WIN32)
  add_library(si_core_020_short_write STATIC src/core.cpp ${SPARAMVIEW_CORE_PARTITIONS})
  target_include_directories(si_core_020_short_write PUBLIC include)
  target_compile_definitions(si_core_020_short_write PRIVATE SI_020_MAPPING_SHORT_WRITE_TEST=1)
  target_link_libraries(si_core_020_short_write PUBLIC Threads::Threads)
  if(MSVC)
    target_compile_options(si_core_020_short_write PUBLIC /utf-8 /W4)
  endif()
  add_executable(si_file_preservation_020_short_write tests/file_preservation_020_short_write.cpp)
  target_link_libraries(si_file_preservation_020_short_write PRIVATE si_core_020_short_write)
  add_test(NAME file_preservation_020_windows_stream_fault COMMAND si_file_preservation_020_short_write)
  install(TARGETS si_file_preservation_020_short_write RUNTIME DESTINATION tests)
endif()
add_executable(si_file_loss_019_probe tests/file_loss_019_probe.cpp)
target_link_libraries(si_file_loss_019_probe PRIVATE si_core)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # Original 019 disposable application and network audit probes, linked
  # against this candidate rather than the released binary.
  add_executable(si_021_audit_application tests/audit021/application_probe.cpp)
  target_link_libraries(si_021_audit_application PRIVATE si_core)
  add_executable(si_021_audit_network tests/audit021/network_probe.cpp)
  target_link_libraries(si_021_audit_network PRIVATE si_core)
  add_library(si_file_loss_019_rename_fault SHARED tests/file_loss_019_rename_fault.cpp)
  target_link_libraries(si_file_loss_019_rename_fault PRIVATE ${CMAKE_DL_LIBS})
endif()
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  set(FILE_LOSS_019_FAULT_ARG)
  if(TARGET si_file_loss_019_rename_fault)
    set(FILE_LOSS_019_FAULT_ARG --fault "$<TARGET_FILE:si_file_loss_019_rename_fault>")
  endif()
  add_test(NAME audit_019_file_preservation
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/check_file_loss_019.py"
            "$<TARGET_FILE:si_cli>" "$<TARGET_FILE:si_file_loss_019_probe>" ${FILE_LOSS_019_FAULT_ARG})
  set_tests_properties(audit_019_file_preservation PROPERTIES TIMEOUT 120)
  add_test(NAME audit_021_source_cache_independent
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/check_source_cache_021.py"
            "$<TARGET_FILE:si_cli>")
  set_tests_properties(audit_021_source_cache_independent PROPERTIES TIMEOUT 120)
  if(TARGET si_021_audit_application)
    add_test(NAME audit_021_original_019_replay
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/audit021/replay.py"
              "$<TARGET_FILE:si_021_audit_application>" "$<TARGET_FILE:si_021_audit_network>"
              "${CMAKE_BINARY_DIR}/021_Original_Audit_Replay.csv")
    set_tests_properties(audit_021_original_019_replay PROPERTIES TIMEOUT 120)
  endif()
  add_test(NAME localization_catalog_source_guard
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/check_localization_catalog.py")
  set_tests_properties(localization_catalog_source_guard PROPERTIES TIMEOUT 30)
  add_test(NAME cli_session_cache_cleanup
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/check_cli_temp_cleanup.py" "$<TARGET_FILE:si_cli>")
  set_tests_properties(cli_session_cache_cleanup PROPERTIES TIMEOUT 45)
  add_test(NAME cli_strict_port_arguments
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/check_cli_port_arguments.py" "$<TARGET_FILE:si_cli>")
  set_tests_properties(cli_strict_port_arguments PROPERTIES TIMEOUT 120)
  add_test(NAME audit022_private_input_negative_controls
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/audit022/physical/test_local.py")
  set_tests_properties(audit022_private_input_negative_controls PROPERTIES TIMEOUT 30)
  add_test(NAME release_publication_safety COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/publish_release_tests.py")
endif()

# v1.3.0 specification and vendor-port regression coverage
add_executable(si_v130_touchstone_tests tests/v130_touchstone_tests.cpp)
target_link_libraries(si_v130_touchstone_tests PRIVATE si_core)
add_test(NAME v130_touchstone_compatibility COMMAND si_v130_touchstone_tests)
install(TARGETS si_v130_touchstone_tests RUNTIME DESTINATION tests)

# v1.3.3 deterministic parser boundary and compatibility regressions
add_executable(si_v133_parser_tests tests/v133_parser_tests.cpp)
target_link_libraries(si_v133_parser_tests PRIVATE si_core)
add_test(NAME v133_parser_hardening COMMAND si_v133_parser_tests)
set_tests_properties(v133_parser_hardening PROPERTIES TIMEOUT 30)
install(TARGETS si_v133_parser_tests RUNTIME DESTINATION tests)

# v1.3.3 Stage 2 CSV formula-safety and lossless Mapping CSV regressions
add_executable(si_v133_csv_tests tests/v133_csv_tests.cpp)
target_link_libraries(si_v133_csv_tests PRIVATE si_core)
add_test(NAME v133_csv_roundtrip_security COMMAND si_v133_csv_tests "${CMAKE_BINARY_DIR}/v133-csv")
set_tests_properties(v133_csv_roundtrip_security PROPERTIES TIMEOUT 30)
if(Python3_Interpreter_FOUND)
  add_test(NAME audit_032_test_scratch_preservation
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/check_032_test_scratch.py"
            "$<TARGET_FILE:si_v133_csv_tests>" "$<TARGET_FILE:si_direction_tests>"
            "$<TARGET_FILE:si_hardening_tests>" "$<TARGET_FILE:si_real_probe>" "$<TARGET_FILE:si_termination_probe>")
  set_tests_properties(audit_032_test_scratch_preservation PROPERTIES TIMEOUT 120)
endif()
install(TARGETS si_v133_csv_tests RUNTIME DESTINATION tests)

add_executable(si_spreadsheet_probe tests/spreadsheet_probe.cpp)
target_link_libraries(si_spreadsheet_probe PRIVATE si_core)
install(TARGETS si_spreadsheet_probe RUNTIME DESTINATION tests)
