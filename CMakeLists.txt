cmake_minimum_required(VERSION 3.25)

project(hoihoi
    VERSION 0.0.1
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
    Debug
    Release
)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc"
)

add_executable(hoihoi ${SOURCES}
    include/hash.h)

target_include_directories(hoihoi PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_compile_options(hoihoi PRIVATE
    $<$<CONFIG:Debug>:-g3>
    $<$<CONFIG:Debug>:-O0>

    $<$<CONFIG:Release>:-02>
)

target_compile_definitions(hoihoi PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
    $<$<CONFIG:RElease>:NDEBUG>
)