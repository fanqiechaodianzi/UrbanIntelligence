cmake_minimum_required(VERSION 3.16)
project(WeekendExplorer LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  add_compile_options(/utf-8)
endif()
option(WEEKEND_BUILD_APP "Build JSON CLI and local HTTP server (requires Boost >= 1.75)" ON)
include(CTest)
add_library(weekend_core STATIC
  src/DataLoader.cpp src/POIRepository.cpp src/AVLTree.cpp src/Recommendation.cpp
  src/Travel.cpp src/WeightedGraph.cpp src/RouteOptimizer.cpp src/PlanValidator.cpp
  src/GroupTimeCoordinator.cpp src/ScheduleBuilder.cpp src/App.cpp src/ItineraryEditor.cpp)
target_include_directories(weekend_core PUBLIC include)
function(weekend_test name)
  add_executable(${name} ${ARGN})
  target_include_directories(${name} PRIVATE include)
  if(MSVC)
    target_compile_options(${name} PRIVATE /UNDEBUG)
  else()
    target_compile_options(${name} PRIVATE -UNDEBUG)
  endif()
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endfunction()
if(BUILD_TESTING)
  foreach(t test_data test_avltree test_avl_repository test_recommendation test_route test_core_integration)
    weekend_test(${t} tests/${t}.cpp)
    target_link_libraries(${t} PRIVATE weekend_core)
  endforeach()
  # These tests supply a mock estimateTravel, so do not also link Travel.cpp.
  weekend_test(test_schedule tests/test_schedule.cpp src/ScheduleBuilder.cpp src/PlanValidator.cpp src/GroupTimeCoordinator.cpp)
endif()
if(WEEKEND_BUILD_APP)
  find_package(Boost 1.75 REQUIRED)
  find_package(Threads REQUIRED)
  add_library(weekend_json STATIC src/RequestIO.cpp src/Session.cpp)
  target_include_directories(weekend_json PUBLIC include ${Boost_INCLUDE_DIRS})
  target_compile_definitions(weekend_json PUBLIC BOOST_ALL_NO_LIB BOOST_ERROR_CODE_HEADER_ONLY)
  target_link_libraries(weekend_json PUBLIC weekend_core)
  add_executable(WeekendExplorer src/main.cpp src/LocalServer.cpp)
  target_link_libraries(WeekendExplorer PRIVATE weekend_json Threads::Threads)
  if(WIN32)
    target_link_libraries(WeekendExplorer PRIVATE ws2_32 mswsock)
  endif()
  set_target_properties(WeekendExplorer PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
  if(BUILD_TESTING)
    weekend_test(test_editor tests/test_editor.cpp)
    target_link_libraries(test_editor PRIVATE weekend_json)
    weekend_test(test_io tests/test_io.cpp src/RequestIO.cpp src/ScheduleBuilder.cpp src/PlanValidator.cpp src/GroupTimeCoordinator.cpp)
    target_include_directories(test_io PRIVATE ${Boost_INCLUDE_DIRS})
    target_compile_definitions(test_io PRIVATE BOOST_ALL_NO_LIB BOOST_ERROR_CODE_HEADER_ONLY)
  endif()
endif()
# Boost.CharConv support for newer Boost.JSON
if(WEEKEND_BUILD_APP)
    add_library(weekend_charconv STATIC
        "${BOOST_ROOT}/libs/charconv/src/from_chars.cpp"
        "${BOOST_ROOT}/libs/charconv/src/to_chars.cpp"
    )

    target_include_directories(weekend_charconv PUBLIC
        ${Boost_INCLUDE_DIRS}
    )

    target_compile_definitions(weekend_charconv PUBLIC
        BOOST_ALL_NO_LIB
        BOOST_CHARCONV_STATIC_LINK
    )

    target_link_libraries(weekend_json PUBLIC
        weekend_charconv
    )

    if(TARGET test_io)
        target_link_libraries(test_io PRIVATE
            weekend_charconv
        )
    endif()
endif()
