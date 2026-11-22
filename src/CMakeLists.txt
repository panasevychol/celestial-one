cmake_minimum_required(VERSION 3.20)

# Two plugins: Celestial One (guitar, one/) and Celestial Bass (bass/), sharing shared/ and dsp/.
# Their identity lives in <plugin>/config.h and <plugin>/resources/*-Info.plist.
project(CelestialOne VERSION 0.1.0 LANGUAGES C CXX)

# This file lives in src/; third-party code (external/) sits at the repository root.
get_filename_component(CELESTIAL_REPO_ROOT "${PROJECT_SOURCE_DIR}/.." ABSOLUTE)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(CELESTIAL_BUILD_PLUGIN "Build the VST3/AU plugin (needs iPlug2 + SDKs)" ON)
option(CELESTIAL_BUILD_TESTS "Build unit tests and tools" ON)

if(MSVC)
  # Match iPlug2's static runtime so the DSP library links cleanly into the plugin.
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_subdirectory(dsp)

if(CELESTIAL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tools/render)
  add_subdirectory(tests)
endif()

if(CELESTIAL_BUILD_PLUGIN)
  set(IPLUG2_DIR "${CELESTIAL_REPO_ROOT}/external/iPlug2" CACHE PATH "iPlug2 root directory")
  include(${IPLUG2_DIR}/iPlug2.cmake)
  find_package(iPlug2 REQUIRED)
  include(shared/CelestialPlugin.cmake)
  add_subdirectory(one)
  add_subdirectory(bass)
endif()
