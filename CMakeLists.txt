cmake_minimum_required(VERSION 3.22)

project(vectorization_demo LANGUAGES CXX)

find_package(HPX REQUIRED iostreams
    HINTS $ENV{HOME}/MyProjects/hpx-install
)

include(FetchContent)
FetchContent_Declare(
    nanobench
    GIT_REPOSITORY https://github.com/martinus/nanobench.git
    GIT_TAG        v4.3.11
)
FetchContent_MakeAvailable(nanobench)

add_hpx_executable(
    vectorization_demo
    SOURCES vectorization_demo.cpp
)
target_link_libraries(vectorization_demo PRIVATE nanobench::nanobench)

set_target_properties(vectorization_demo PROPERTIES
    BUILD_RPATH "${HPX_PREFIX}/lib"
    INSTALL_RPATH "${HPX_PREFIX}/lib"
)

target_compile_options(vectorization_demo PRIVATE
    -O3
    -march=native
    -ffast-math
)

add_hpx_executable(
    async_demo
    SOURCES async_demo.cpp
)
set_target_properties(async_demo PROPERTIES
    BUILD_RPATH "${HPX_PREFIX}/lib"
    INSTALL_RPATH "${HPX_PREFIX}/lib"
)
target_link_libraries(async_demo PRIVATE HPX::iostreams_component)


message(STATUS "HPX lib directory: ${HPX_PREFIX}/lib")


