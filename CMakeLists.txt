cmake_minimum_required(VERSION 3.16)
project(studycards VERSION 1.0.0 LANGUAGES CXX
        DESCRIPTION "Command-line spaced repetition flashcards with SM-2 scheduling")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(GNUInstallDirs)

add_library(studycards_core STATIC
  src/date.cpp
  src/sm2.cpp
  src/store.cpp
  src/stats.cpp
  src/import.cpp
  src/cli.cpp
)
target_include_directories(studycards_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(studycards_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(studycards src/main.cpp)
target_link_libraries(studycards PRIVATE studycards_core)

include(CTest)
if(BUILD_TESTING)
  add_executable(studycards_tests
    tests/test_main.cpp
    tests/test_date.cpp
    tests/test_sm2.cpp
    tests/test_store.cpp
    tests/test_import.cpp
    tests/test_stats.cpp
  )
  target_link_libraries(studycards_tests PRIVATE studycards_core)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(studycards_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  add_test(NAME studycards_tests COMMAND studycards_tests)
endif()

install(TARGETS studycards RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
