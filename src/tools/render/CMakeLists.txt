add_library(celestial_wav STATIC WavFile.cpp)
target_include_directories(celestial_wav PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(celestial-render main.cpp)
target_link_libraries(celestial-render PRIVATE celestial_dsp celestial_wav)
