add_library(celestial_dsp STATIC
  src/AmpProcessor.cpp
  src/Oversampler.cpp
  src/PitchDetector.cpp
  src/ToneStack.cpp
  src/Cabinet.cpp
  src/BassProcessor.cpp
)
target_include_directories(celestial_dsp PUBLIC include)
target_compile_features(celestial_dsp PUBLIC cxx_std_17)
set_target_properties(celestial_dsp PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(MSVC)
  target_compile_options(celestial_dsp PRIVATE /W4)
else()
  target_compile_options(celestial_dsp PRIVATE -Wall -Wextra -Wpedantic)
endif()
