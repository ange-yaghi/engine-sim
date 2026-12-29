if (APPLE)
    add_subdirectory(${CMAKE_SOURCE_DIR}/platform/macos ${CMAKE_BINARY_DIR}/delta)
else ()
    add_subdirectory(delta-studio)
    set_property(TARGET delta-basic-demo PROPERTY FOLDER "delta")
endif ()

set_property(TARGET delta-basic PROPERTY FOLDER "delta")
set_property(TARGET delta-core PROPERTY FOLDER "delta")
set_property(TARGET delta-physics PROPERTY FOLDER "delta")

add_subdirectory(simple-2d-constraint-solver)

set_property(TARGET simple-2d-constraint-solver PROPERTY FOLDER "scs")
set_property(TARGET simple-2d-constraint-solver-test PROPERTY FOLDER "scs")

add_subdirectory(csv-io)

set_property(TARGET csv-io PROPERTY FOLDER "csv-io")
set_property(TARGET csv-io-main PROPERTY FOLDER "csv-io")
set_property(TARGET csv-io-test PROPERTY FOLDER "csv-io")

if (DTV)
    add_subdirectory(direct-to-video)

    set_property(TARGET direct-to-video PROPERTY FOLDER "dtv")
    set_property(TARGET direct-to-video PROPERTY FOLDER "dtv")
endif (DTV)

add_subdirectory(piranha)

if (APPLE)
    # Source fixes that can be made without modifying the submodules
    set_source_files_properties(simple-2d-constraint-solver/src/sparse_matrix.cpp
        TARGET_DIRECTORY simple-2d-constraint-solver
        PROPERTIES COMPILE_OPTIONS
            "-include;${CMAKE_CURRENT_SOURCE_DIR}/simple-2d-constraint-solver/include/matrix.h")

    # path::is_complete() was removed from recent versions of Boost
    set_source_files_properties(piranha/src/path.cpp
        TARGET_DIRECTORY piranha
        PROPERTIES COMPILE_DEFINITIONS "is_complete=is_absolute")
endif (APPLE)

set_property(TARGET piranha PROPERTY FOLDER "piranha")
set_property(TARGET piranha_test PROPERTY FOLDER "piranha")
set_property(TARGET piranha_reference_compiler PROPERTY FOLDER "piranha")
