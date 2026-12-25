set(NAME "YetAnotherRendererApp")
include(${PROJECT_SOURCE_DIR}/cmake/StaticAnalyzers.cmake)

add_executable(
    ${NAME}
    ./main.cpp
    ./Application.cpp
    ./TestScene.cpp
    ./FrameContext.cpp
)

target_sources(
    ${NAME}
    PRIVATE
        FILE_SET HEADERS
            FILES ./Application.hpp ./TestScene.hpp ./FrameContext.hpp
)

target_compile_features(${NAME} PRIVATE cxx_std_23)

if(MSVC)
    target_compile_options(
        ${NAME}
        PRIVATE /external:W0 /external:anglebrackets /external:templates-
    )
endif()

target_compile_options(
    ${NAME}
    PRIVATE $<$<COMPILE_LANGUAGE:CXX>:${PROJECT_WARNINGS}>
)

target_link_libraries(
    ${NAME}
    PRIVATE VoxParser YetAnotherRendererEngine glm::glm spdlog::spdlog
)
target_include_directories(${NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(
    ${NAME}
    PUBLIC GLM_FORCE_RADIANS GLM_FORCE_DEPTH_ZERO_TO_ONE GLFW_INCLUDE_NONE
    PRIVATE SHADER_DIR="${CMAKE_BINARY_DIR}"
)

add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/voxel.comp.spv
    COMMAND
        Vulkan::glslc ${CMAKE_SOURCE_DIR}/shaders/voxel.comp -o
        ${CMAKE_BINARY_DIR}/voxel.comp.spv
    DEPENDS ${CMAKE_SOURCE_DIR}/shaders/voxel.comp
    VERBATIM
)

add_custom_target(voxel_shaders DEPENDS ${CMAKE_BINARY_DIR}/voxel.comp.spv)
add_dependencies(${NAME} voxel_shaders)
