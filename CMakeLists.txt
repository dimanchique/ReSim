cmake_minimum_required(VERSION 3.22)

project(
    ReSim
    VERSION 0.1.0
    LANGUAGES CXX
)

if (PRINT_DIAGNOSTICS)
    add_compile_definitions(PRINT_DIAGNOSTICS)
endif ()

if(RESIM_BUILD_SHARED)
    set(RESIM_BUILD_TYPE SHARED)
else()
    set(RESIM_BUILD_TYPE STATIC)
endif()

add_subdirectory(core)
add_subdirectory(base)
add_subdirectory(chips)
add_subdirectory(applications)

if(RESIM_BUILD_TESTING)
    add_subdirectory(tests)
    enable_testing()
endif()
