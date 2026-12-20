# Catch implementation includes even in inactive platform branches.
file(GLOB_RECURSE sources "${CMAKE_CURRENT_LIST_DIR}/../src/*.cpp"
                          "${CMAKE_CURRENT_LIST_DIR}/../src/*.hpp"
                          "${CMAKE_CURRENT_LIST_DIR}/../include/*.hpp")
foreach(source IN LISTS sources)
  file(STRINGS "${source}" matches
       REGEX [=[^[	 ]*#[	 ]*include[	 ]*[<"][^>"]+\.(c|cc|cpp|cxx)[>"]]=])
  if(matches)
    message(FATAL_ERROR "Compile implementation files separately in ${source} — ${matches}")
  endif()
endforeach()
