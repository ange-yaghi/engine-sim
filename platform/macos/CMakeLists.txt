# Builds the parts of delta-studio that engine-sim uses from the staged copy
# created by setup.cmake, along with the SDL2 backend.

find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(Boost REQUIRED COMPONENTS filesystem)

set(CMAKE_CXX_STANDARD 17)

file(GLOB DELTA_CORE_SOURCES ${ATG_DELTA_DIR}/src/*.cpp)
list(FILTER DELTA_CORE_SOURCES EXCLUDE REGEX
    "/yds_(d3d|ds8|vulkan|windows|opengl_windows|timing)[^/]*$")

add_library(delta-core STATIC
    ${DELTA_CORE_SOURCES}
    backend/yds_audio_wave_file.cpp
    backend/yds_sdl_audio.cpp
    backend/yds_sdl_audio.h
    backend/yds_sdl_opengl_context.cpp
    backend/yds_sdl_opengl_context.h
    backend/yds_sdl_window_system.cpp
    backend/yds_sdl_window_system.h
    backend/yds_timing.cpp
)

target_include_directories(delta-core
    PRIVATE backend ${ATG_DELTA_DIR}/include)

target_link_libraries(delta-core PUBLIC
    SDL2::SDL2
    SDL2_image::SDL2_image
    Boost::filesystem
    "-framework OpenGL")

file(GLOB DELTA_PHYSICS_SOURCES ${ATG_DELTA_DIR}/physics/src/*.cpp)
add_library(delta-physics STATIC ${DELTA_PHYSICS_SOURCES})
target_link_libraries(delta-physics PUBLIC delta-core)

file(GLOB DELTA_BASIC_SOURCES ${ATG_DELTA_DIR}/engines/basic/src/*.cpp)
add_library(delta-basic STATIC ${DELTA_BASIC_SOURCES})
target_include_directories(delta-basic
    PRIVATE ${ATG_DELTA_DIR}/dependencies/libraries ${ATG_DELTA_DIR}/dependencies/libraries/stb)
target_link_libraries(delta-basic PUBLIC delta-core delta-physics)

# Third-party code: warnings here aren't actionable
foreach (target delta-core delta-physics delta-basic)
    target_compile_options(${target} PRIVATE -w)
endforeach ()
