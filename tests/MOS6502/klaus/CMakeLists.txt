set(KLAUS_BIN_NAME "6502_functional_test.bin")
set(KLAUS_SOURCE_BIN "${CMAKE_CURRENT_SOURCE_DIR}/${KLAUS_BIN_NAME}")
set(KLAUS_BUILD_BIN "${CMAKE_CURRENT_BINARY_DIR}/${KLAUS_BIN_NAME}")

add_executable(klaus6502-test main.cpp)

target_link_libraries(klaus6502-test
    PRIVATE ReSim::chip::mos6502
)

target_compile_definitions(klaus6502-test PRIVATE
    KLAUS_TEST_BIN="${KLAUS_BUILD_BIN}"
)

# Keep the test executable self-contained: the runner reads the binary from
# its own build directory, not from the source tree.
add_custom_command(TARGET klaus6502-test POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${KLAUS_SOURCE_BIN}"
            "${KLAUS_BUILD_BIN}"
    COMMENT "Copying Klaus 6502 functional test binary"
)

add_test(NAME klaus6502 COMMAND klaus6502-test)
set_tests_properties(klaus6502 PROPERTIES
    LABELS "functional;isa;mos6502;klaus"
    TIMEOUT 60
)

add_custom_target(klaus6502-run
    COMMAND $<TARGET_FILE:klaus6502-test>
    DEPENDS klaus6502-test
    USES_TERMINAL
)
