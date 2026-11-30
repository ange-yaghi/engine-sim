# Standalone check of ConvolutionFilter's FFT path against its direct form (correctness and speed).
#   cmake -S tools/convolution_test -B build/convolution_test -G Ninja \
#         -DCMAKE_CXX_COMPILER=clang++-18 -DCMAKE_BUILD_TYPE=Release
#   ninja -C build/convolution_test && build/convolution_test/convolution_test
cmake_minimum_required(VERSION 3.16)
project(convolution_test CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif ()

set(ENGINE_SIM_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

add_executable(convolution_test
    main.cpp
    ${ENGINE_SIM_ROOT}/src/convolution_filter.cpp
    ${ENGINE_SIM_ROOT}/src/filter.cpp
)
target_compile_definitions(convolution_test PRIVATE
    ENGINE_SIM_ASSETS_DIR="${ENGINE_SIM_ROOT}/assets")
if (MSVC)
    target_compile_options(convolution_test PRIVATE $<$<CONFIG:Release>:/O2>)
else ()
    target_compile_options(convolution_test PRIVATE -Wall -Wextra $<$<CONFIG:Release>:-O3>)
endif ()
if (APPLE)
    target_link_libraries(convolution_test PRIVATE "-framework Accelerate")
endif ()

enable_testing()
add_test(NAME convolution_test COMMAND convolution_test)
