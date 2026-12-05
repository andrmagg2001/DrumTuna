add_library(drumtuna_engine INTERFACE)
add_library(drumtuna::engine ALIAS drumtuna_engine)

target_include_directories(drumtuna_engine INTERFACE include)
target_include_directories(drumtuna_engine SYSTEM INTERFACE third_party/pocketfft)
# pocketfft keeps no shared state when its plan cache is off (the default), and threads are not needed.
target_compile_definitions(drumtuna_engine INTERFACE POCKETFFT_NO_MULTITHREADING)
target_compile_features(drumtuna_engine INTERFACE cxx_std_20)

if(DRUMTUNA_BUILD_TESTS)
    add_subdirectory(tests)
endif()
