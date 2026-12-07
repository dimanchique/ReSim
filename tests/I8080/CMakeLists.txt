cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

message("Configuring I8080 tests...")
enable_testing()

file(GLOB_RECURSE HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/inc/*.h)
file(GLOB_RECURSE SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_executable(i8080-test ${HEADERS} ${SOURCES})

target_include_directories(i8080-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/inc)
target_link_libraries(i8080-test
    PRIVATE ReSim::chip::i8080
    PRIVATE GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(i8080-test PROPERTIES LABELS "functional;isa;i8080")

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/asm")
add_custom_command(TARGET i8080-test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
        "${CMAKE_CURRENT_SOURCE_DIR}/asm/*"
        "${CMAKE_CURRENT_BINARY_DIR}/asm/"
)
target_compile_definitions(i8080-test PRIVATE TESTS_SOURCE_DIR="${CMAKE_CURRENT_BINARY_DIR}/asm")

# ---------------------------------------------------------------------------
# CP/M conformance programs
# ---------------------------------------------------------------------------

add_executable(i8080-cpm-runner cpm/cpm_runner.cpp)
target_link_libraries(i8080-cpm-runner PRIVATE ReSim::chip::i8080)

add_test(
    NAME i8080-cpm-pre
    COMMAND $<TARGET_FILE:i8080-cpm-runner> "${CMAKE_CURRENT_SOURCE_DIR}/cpm/8080PRE.COM"
)
set_tests_properties(i8080-cpm-pre PROPERTIES
    LABELS "functional;isa;i8080;cpm"
    TIMEOUT 60
    PASS_REGULAR_EXPRESSION "8080 Preliminary tests complete"
)

if(RESIM_ENABLE_LONG_TESTS)
    add_test(
        NAME i8080-cpm-ex1
        COMMAND $<TARGET_FILE:i8080-cpm-runner> "${CMAKE_CURRENT_SOURCE_DIR}/cpm/8080EX1.COM"
    )
    set_tests_properties(i8080-cpm-ex1 PROPERTIES
        LABELS "functional;isa;i8080;cpm;long"
        TIMEOUT 1800
        PASS_REGULAR_EXPRESSION "Tests complete"
        FAIL_REGULAR_EXPRESSION "ERROR"
    )
endif()
