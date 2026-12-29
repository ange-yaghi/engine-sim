# macOS build configuration. Included by the root CMakeLists.txt before any
# target is defined.

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif ()

# The pinned googletest revision predates CMake 4's minimum policy version
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

option(ATG_NATIVE_ARCH "Tune for the CPU of this machine" ON)

set(ATG_MACOS_DIR ${CMAKE_CURRENT_LIST_DIR})

# The bison that ships with macOS (2.3) is too old for piranha
if (NOT BISON_EXECUTABLE)
    find_program(ATG_BISON bison
        PATHS /opt/homebrew/opt/bison/bin /usr/local/opt/bison/bin
        NO_DEFAULT_PATH)
    if (ATG_BISON)
        set(BISON_EXECUTABLE ${ATG_BISON} CACHE FILEPATH "bison" FORCE)
    endif ()
endif ()

# ========================================================
# Staged, patched copy of delta-studio

set(ATG_DELTA_SOURCE ${CMAKE_SOURCE_DIR}/dependencies/submodules/delta-studio)
set(ATG_STAGING_DIR ${CMAKE_BINARY_DIR}/staging)
set(ATG_DELTA_DIR ${ATG_STAGING_DIR}/delta-studio)
set(ATG_DELTA_PATCH ${ATG_MACOS_DIR}/patches/delta-studio.patch)

if (NOT EXISTS ${ATG_DELTA_SOURCE}/include)
    message(FATAL_ERROR
        "Submodules are missing. Run: git submodule update --init --recursive")
endif ()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ATG_DELTA_PATCH})

file(SHA256 ${ATG_DELTA_PATCH} ATG_PATCH_HASH)
set(ATG_STAGED_HASH "")
if (EXISTS ${ATG_STAGING_DIR}/patch.sha256)
    file(READ ${ATG_STAGING_DIR}/patch.sha256 ATG_STAGED_HASH)
endif ()

if (NOT ATG_STAGED_HASH STREQUAL ATG_PATCH_HASH)
    message(STATUS "Staging delta-studio for macOS")
    file(REMOVE_RECURSE ${ATG_STAGING_DIR})
    foreach (dir include src physics engines/basic/include engines/basic/src dependencies/libraries/stb)
        get_filename_component(parent ${dir} DIRECTORY)
        file(COPY ${ATG_DELTA_SOURCE}/${dir} DESTINATION ${ATG_DELTA_DIR}/${parent})
    endforeach ()

    execute_process(
        COMMAND patch -p1 --batch -i ${ATG_DELTA_PATCH}
        WORKING_DIRECTORY ${ATG_DELTA_DIR}
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE output)
    if (NOT result EQUAL 0)
        message(FATAL_ERROR "Could not patch delta-studio:\n${output}")
    endif ()

    file(WRITE ${ATG_STAGING_DIR}/patch.sha256 ${ATG_PATCH_HASH})
endif ()

# ========================================================
# Flex

# Piranha bundles a FlexLexer.h that only matches the Windows build of flex, so
# the header that belongs to the installed flex has to be found first.
find_program(FLEX_EXECUTABLE flex)
get_filename_component(ATG_FLEX_BIN "${FLEX_EXECUTABLE}" REALPATH)
get_filename_component(ATG_FLEX_BIN "${ATG_FLEX_BIN}" DIRECTORY)
execute_process(
    COMMAND xcode-select -p
    OUTPUT_VARIABLE ATG_DEVELOPER_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE)
find_path(ATG_FLEX_INCLUDE_DIR FlexLexer.h
    PATHS
        ${ATG_FLEX_BIN}/../include
        ${ATG_DEVELOPER_DIR}/usr/include
        ${ATG_DEVELOPER_DIR}/Toolchains/XcodeDefault.xctoolchain/usr/include
    NO_DEFAULT_PATH)
if (NOT ATG_FLEX_INCLUDE_DIR)
    message(FATAL_ERROR "Could not find FlexLexer.h for ${FLEX_EXECUTABLE}")
endif ()
configure_file(${ATG_FLEX_INCLUDE_DIR}/FlexLexer.h ${ATG_STAGING_DIR}/flex/FlexLexer.h COPYONLY)

# ========================================================
# Global options

# The staged headers must shadow those of the submodule
include_directories(BEFORE
    ${ATG_MACOS_DIR}/compat ${ATG_STAGING_DIR} ${ATG_STAGING_DIR}/flex)
add_compile_options(
    "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include ${ATG_MACOS_DIR}/compat/msvc_compat.h>")

if (ATG_NATIVE_ARCH)
    add_compile_options(-mcpu=native)
endif ()
