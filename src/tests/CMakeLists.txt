add_executable(celestial-dsp-tests dsp_tests.cpp)
target_link_libraries(celestial-dsp-tests PRIVATE celestial_dsp)
add_test(NAME dsp COMMAND celestial-dsp-tests)
