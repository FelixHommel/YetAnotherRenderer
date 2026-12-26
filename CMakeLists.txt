cmake_minimum_required(VERSION 3.30)
project(
    YetAnotherRenderer
    DESCRIPTION "Just another renderer"
    LANGUAGES C CXX
    VERSION 1.0.0
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
add_compile_definitions(YAR_ROOT="${CMAKE_SOURCE_DIR}/")
add_compile_definitions(YAR_RESOURCES="${CMAKE_SOURCE_DIR}/resources")

find_package(Vulkan REQUIRED COMPONENTS glslc)
include(cmake/vcpkg-dependencies.cmake)
include(cmake/DefaultProjectSettings.cmake)
include(cmake/CodeCoverage.cmake)

add_library(project_warnings INTERFACE)
include(cmake/CompilerWarnings.cmake)
set_project_warnings(project_warnings)

add_subdirectory(src)
