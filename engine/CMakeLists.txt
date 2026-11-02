add_library(drumtuna_engine INTERFACE)
add_library(drumtuna::engine ALIAS drumtuna_engine)

target_include_directories(drumtuna_engine INTERFACE include)
target_compile_features(drumtuna_engine INTERFACE cxx_std_20)

if(DRUMTUNA_BUILD_TESTS)
    add_subdirectory(tests)
endif()
