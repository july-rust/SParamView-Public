# Check the application's own find_package result before generating build files.
function(check_application_qt)
  file(TO_CMAKE_PATH "${Qt6_DIR}" actual_qt_dir)
  if(NOT Qt6_VERSION VERSION_EQUAL "6.12.1" OR
     NOT actual_qt_dir STREQUAL "${_expected_qt_dir}")
    message(FATAL_ERROR "Unexpected Qt ${Qt6_VERSION} from ${Qt6_DIR}")
  endif()
  message(STATUS "Application Qt ${Qt6_VERSION} from ${Qt6_DIR}")
endfunction()
file(TO_CMAKE_PATH "${CMAKE_PREFIX_PATH}/lib/cmake/Qt6" _expected_qt_dir)
cmake_language(DEFER CALL check_application_qt)
