cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

message(STATUS "Configuring chips...")
message(STATUS "ReSim chips build type: ${RESIM_BUILD_TYPE}")

file(GLOB subdirs "${CMAKE_CURRENT_SOURCE_DIR}/*")

foreach(chipdir ${subdirs})
    if(IS_DIRECTORY ${chipdir})
        get_filename_component(chipdir_name ${chipdir} NAME)
        message(STATUS "found chipdir: ${chipdir_name}")
        if(EXISTS "${chipdir}/CMakeLists.txt")
            add_subdirectory(${chipdir_name})
            if(chipdir_name STREQUAL "MOS6502")
                execute_process(
                    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/gen_mos6502.py
                    RESULT_VARIABLE mos6502_codegen_result
                )
                if(NOT mos6502_codegen_result EQUAL 0)
                    message(FATAL_ERROR "MOS6502 code generation failed")
                endif()
            elseif(chipdir_name STREQUAL "I8080")
                execute_process(
                    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/gen_i8080.py
                    RESULT_VARIABLE i8080_codegen_result
                )
                if(NOT i8080_codegen_result EQUAL 0)
                    message(FATAL_ERROR "I8080 code generation failed")
                endif()
            elseif(chipdir_name STREQUAL "I8086")
                execute_process(
                    COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/gen_i8086.py
                    RESULT_VARIABLE i8086_codegen_result
                )
                if(NOT i8086_codegen_result EQUAL 0)
                    message(FATAL_ERROR "I8086 code generation failed")
                endif()
            else()
                execute_process(COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/code_gen.py ${chipdir_name})
            endif()
        else ()
            message(WARNING "${chipdir_name} found but doesn't contain CMakeLists.txt")
        endif()
    endif()
endforeach()
