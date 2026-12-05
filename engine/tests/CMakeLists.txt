add_executable(test_smoke test_smoke.cpp)
target_link_libraries(test_smoke PRIVATE drumtuna::engine drumtuna_warnings)
add_test(NAME smoke COMMAND test_smoke)

find_package(Threads REQUIRED)

add_executable(drumtuna_tests
    test_main.cpp
    test_notes.cpp
    test_spectrum.cpp
    test_onset.cpp
    test_pitch.cpp
    test_averaging.cpp
    test_intervals.cpp
    test_threading.cpp
    test_engine.cpp)
target_include_directories(drumtuna_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(drumtuna_tests SYSTEM PRIVATE third_party/doctest)
target_link_libraries(drumtuna_tests PRIVATE drumtuna::engine drumtuna_warnings Threads::Threads)
add_test(NAME engine COMMAND drumtuna_tests)
