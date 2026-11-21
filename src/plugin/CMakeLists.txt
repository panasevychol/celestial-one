set(IPLUG2_DIR "${CELESTIAL_REPO_ROOT}/external/iPlug2" CACHE PATH "iPlug2 root directory")
include(${IPLUG2_DIR}/iPlug2.cmake)
find_package(iPlug2 REQUIRED)

if(APPLE)
  set(_formats VST3 AU)
  set(_platform_sources ui/TextEntryStyle.mm)
else()
  set(_formats VST3)
  set(_platform_sources)
endif()

iplug_add_plugin(${CELESTIAL_PLUGIN_NAME}
  SOURCES
    CelestialOne.cpp
    CelestialOne.h
    config.h
    FactoryPresets.h
    UserPresets.h
    UserPresets.cpp
    resources/resource.h
    ui/Theme.h
    ui/StackBackground.h
    ui/StackBackground.cpp
    ui/Controls.h
    ui/Controls.cpp
    ui/TextEntryStyle.h
    ${_platform_sources}
  RESOURCES
    resources/fonts/Roboto-Regular.ttf
    resources/fonts/UncialAntiqua-Regular.ttf
  FORMATS ${_formats}
  LINK celestial_dsp
  # Right-click on a knob resets it, so iPlug2's host context menu (VST3) on right-click is off.
  DEFINES IGRAPHICS_NO_CONTEXT_MENU
)

# Windows: fonts/images must be embedded as Win32 resources, or the UI renders without text.
# iPlug2's CMake only does this for the standalone app, so we wire it up for the VST3 here.
if(WIN32)
  set(_rc "${CMAKE_CURRENT_SOURCE_DIR}/resources/main.rc")
  target_sources(${CELESTIAL_PLUGIN_NAME}-vst3 PRIVATE "${_rc}")
  set_source_files_properties("${_rc}" PROPERTIES
    COMPILE_FLAGS "/I\"${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts\" /I\"${CMAKE_CURRENT_SOURCE_DIR}/resources\""
  )
endif()
