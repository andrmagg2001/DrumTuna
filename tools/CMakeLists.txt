add_executable(synth_report synth_report/main.cpp)
target_include_directories(synth_report PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_link_libraries(synth_report PRIVATE drumtuna::engine drumtuna_warnings)

add_executable(analyze_wav analyze_wav/main.cpp analyze_wav/dr_wav.cpp)
target_include_directories(analyze_wav SYSTEM PRIVATE third_party/dr_libs)
target_link_libraries(analyze_wav PRIVATE drumtuna::engine drumtuna_warnings)
# Third-party implementation: keep its own warnings out of our build.
set_source_files_properties(analyze_wav/dr_wav.cpp PROPERTIES COMPILE_OPTIONS "-w")
