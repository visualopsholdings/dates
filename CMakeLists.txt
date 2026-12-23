#   CMakeLists.txt
#
#   Author: Paul Hamilton (paul@visualops.com)
#   Date: 24-Sep-2026
#
#   Input file for Dates libray.
#
#   Licensed under [version 3 of the GNU General Public License] contained in LICENSE.
#   
#   https://github.com/visualopsholdings/dates

cmake_minimum_required(VERSION 3.5)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND DEFINED ENV{VCPKG_ROOT})
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
      CACHE STRING "vcpkg toolchain file")
endif()
if(NOT DEFINED VCPKG_INSTALLED_DIR AND DEFINED ENV{VCPKG_ROOT})
  set(VCPKG_INSTALLED_DIR "/vcpkg-shared-installed"
      CACHE STRING "vcpkg install dir")
endif()

cmake_policy(SET CMP0167 NEW) # Boost
cmake_policy(SET CMP0169 OLD) # FetchContent

set(USE_MONGO ON)

project (dates)
  find_package(Boost 1.90.0 COMPONENTS unit_test_framework chrono thread log_setup log REQUIRED)
if(IOS)
  find_package(Boost 1.90.0 COMPONENTS chrono thread log_setup log REQUIRED)
else()
  find_package(Boost 1.90.0 COMPONENTS unit_test_framework chrono thread log_setup log REQUIRED)
  add_definitions(-DBOOST_ALL_DYN_LINK)
  enable_testing()
endif()
  
if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (UNIX AND NOT APPLE)
  add_definitions(-funwind-tables) 
endif ()

include_directories(include)

set(BOOSTLIBS 
  ${Boost_LOG_LIBRARY}
  ${Boost_THREAD_LIBRARY})

add_library(DatesLib STATIC
  src/date.cpp 
  src/stringutils.cpp 
  src/log.cpp
  src/testutils.cpp
  src/sysutils.cpp)
target_link_libraries(DatesLib ${BOOSTLIBS})

# Tests

if(NOT IOS)

add_executable(TestDate test/testdate.cpp)
 target_link_libraries(TestDate DatesLib ${Boost_UNIT_TEST_FRAMEWORK_LIBRARY} ${BOOSTLIBS})
  
add_test(TestDate TestDate)

add_executable(TestStringUtils test/teststringutils.cpp src/stringutils.cpp)
  target_link_libraries(TestStringUtils ${Boost_UNIT_TEST_FRAMEWORK_LIBRARY} ${BOOSTLIBS})

add_test(TestStringUtils TestStringUtils)

add_executable(TestSysUtils test/testsysutils.cpp src/sysutils.cpp src/stringutils.cpp)
  target_link_libraries(TestSysUtils ${Boost_UNIT_TEST_FRAMEWORK_LIBRARY} ${BOOSTLIBS})

add_test(TestSysUtils TestSysUtils)

endif()
