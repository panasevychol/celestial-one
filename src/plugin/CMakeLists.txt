set(IPLUG2_DIR "${CELESTIAL_REPO_ROOT}/external/iPlug2" CACHE PATH "iPlug2 root directory")
include(${IPLUG2_DIR}/iPlug2.cmake)
find_package(iPlug2 REQUIRED)

if(APPLE)
  set(_formats VST3 AU)
else()
  set(_formats VST3)
endif()

iplug_add_plugin(${CELESTIAL_PLUGIN_NAME}
  SOURCES
    CelestialOne.cpp
    CelestialOne.h
    config.h
    resources/resource.h
  RESOURCES
    resources/fonts/Roboto-Regular.ttf
  FORMATS ${_formats}
  LINK celestial_dsp
)
