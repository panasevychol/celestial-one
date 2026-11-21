# celestial_add_plugin(<Name>): one amp plugin (VST3, plus AU on macOS) from the code in src/shared/
# and the calling folder, which must hold config.h, Brand.h, FactoryPresets.h and resources/
# (<Name>-AU-Info.plist, <Name>-VST3-Info.plist, main.rc, resource.h): iPlug2 expects them there.

set(CELESTIAL_SHARED_DIR "${CMAKE_CURRENT_LIST_DIR}")

function(celestial_add_plugin name)
  set(_shared "${CELESTIAL_SHARED_DIR}")
  if(APPLE)
    set(_formats VST3 AU)
    set(_platform_sources "${_shared}/ui/TextEntryStyle.mm")
  else()
    set(_formats VST3)
    set(_platform_sources)
  endif()

  iplug_add_plugin(${name}
    SOURCES
      config.h
      Brand.h
      FactoryPresets.h
      resources/resource.h
      "${_shared}/AmpPlugin.cpp"
      "${_shared}/AmpPlugin.h"
      "${_shared}/FactoryPreset.h"
      "${_shared}/UserPresets.h"
      "${_shared}/UserPresets.cpp"
      "${_shared}/ui/Theme.h"
      "${_shared}/ui/StackBackground.h"
      "${_shared}/ui/StackBackground.cpp"
      "${_shared}/ui/Controls.h"
      "${_shared}/ui/Controls.cpp"
      "${_shared}/ui/TextEntryStyle.h"
      ${_platform_sources}
    RESOURCES
      "${_shared}/fonts/Roboto-Regular.ttf"
      "${_shared}/fonts/UncialAntiqua-Regular.ttf"
    FORMATS ${_formats}
    LINK celestial_dsp
    # Right-click on a knob resets it, so iPlug2's host context menu (VST3) on right-click is off.
    DEFINES IGRAPHICS_NO_CONTEXT_MENU
  )

  foreach(_fmt vst3 au)
    if(TARGET ${name}-${_fmt})
      target_include_directories(${name}-${_fmt} PRIVATE "${_shared}")
    endif()
  endforeach()

  # Windows: fonts/images must be embedded as Win32 resources, or the UI renders without text.
  # iPlug2's CMake only does this for the standalone app, so we wire it up for the VST3 here.
  if(WIN32)
    set(_rc "${CMAKE_CURRENT_SOURCE_DIR}/resources/main.rc")
    target_sources(${name}-vst3 PRIVATE "${_rc}")
    set_source_files_properties("${_rc}" PROPERTIES
      COMPILE_FLAGS "/I\"${_shared}/fonts\" /I\"${CMAKE_CURRENT_SOURCE_DIR}/resources\" /I\"${CMAKE_CURRENT_SOURCE_DIR}\""
    )
  endif()
endfunction()
