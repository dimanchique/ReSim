cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

message("Configuring ReSim unit tests...")
enable_testing()

file(GLOB_RECURSE SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_executable(resim-unit-tests ${SOURCES})

target_include_directories(resim-unit-tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../chips/I8080/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../../chips/I8086/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/../../chips/MOS6502/inc
)

# Absolute path so the documentation cross-check works regardless of ctest's
# working directory (gtest_discover_tests also runs the binary at build time).
target_compile_definitions(resim-unit-tests PRIVATE
    RESIM_MOS6502_INSTRUCTIONS_MD="${CMAKE_CURRENT_SOURCE_DIR}/../../chips/MOS6502/INSTRUCTIONS_Main.MD"
)

target_link_libraries(resim-unit-tests
    PRIVATE ReSim::core
    PRIVATE ReSim::base
    PRIVATE GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(resim-unit-tests PROPERTIES LABELS "unit")

add_test(
    NAME mos6502-codegen-check
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/gen_mos6502.py --check
)
set_tests_properties(mos6502-codegen-check PROPERTIES LABELS "unit;codegen")

add_test(
    NAME i8080-codegen-check
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/gen_i8080.py --check
)
set_tests_properties(i8080-codegen-check PROPERTIES LABELS "unit;codegen")

add_test(
    NAME i8086-codegen-check
    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/gen_i8086.py --check
)
set_tests_properties(i8086-codegen-check PROPERTIES LABELS "codegen;i8086")
