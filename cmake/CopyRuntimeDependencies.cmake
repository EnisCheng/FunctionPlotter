# Recursively copy the non-system runtime DLLs used by FunctionPlotter next to
# the executable. This is needed for MinGW/MSYS2 builds, where SFML's transitive
# dependencies are not exposed as CMake runtime targets.
cmake_policy(PUSH)
if(POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW)
endif()

if(NOT FP_EXECUTABLE OR NOT FP_DESTINATION OR NOT FP_COMPILER_BIN_DIR)
    message(FATAL_ERROR "FP_EXECUTABLE, FP_DESTINATION and FP_COMPILER_BIN_DIR are required")
endif()

file(GET_RUNTIME_DEPENDENCIES
    EXECUTABLES "${FP_EXECUTABLE}"
    RESOLVED_DEPENDENCIES_VAR dependencies
    UNRESOLVED_DEPENDENCIES_VAR unresolved
    DIRECTORIES "${FP_COMPILER_BIN_DIR}" "${FP_DESTINATION}"
    PRE_EXCLUDE_REGEXES "api-ms-.*" "ext-ms-.*"
    POST_EXCLUDE_REGEXES ".*[Ww][Ii][Nn][Dd][Oo][Ww][Ss]/[Ss][Yy][Ss][Tt][Ee][Mm]32/.*"
)

foreach(dependency IN LISTS dependencies)
    if(NOT dependency STREQUAL FP_EXECUTABLE)
        file(COPY "${dependency}" DESTINATION "${FP_DESTINATION}")
    endif()
endforeach()

if(unresolved)
    message(WARNING "Unresolved runtime dependencies: ${unresolved}")
endif()

cmake_policy(POP)
