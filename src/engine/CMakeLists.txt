set(NAME "YetAnotherRendererEngine")
include(${PROJECT_SOURCE_DIR}/cmake/StaticAnalyzers.cmake)

add_executable(
    ${NAME}
    ./main.cpp
    ./external/VmaImplementation.cpp
    ./graphics/Window.cpp
    ./graphics/Instance.cpp
    ./graphics/Surface.cpp
    ./graphics/Device.cpp
    ./graphics/Swapchain.cpp
    ./graphics/DescriptorSetLayout.cpp
    ./graphics/DescriptorPool.cpp
    ./graphics/DescriptorWriter.cpp
    ./graphics/ComputePipeline.cpp
    ./graphics/Image.cpp
    ./graphics/Buffer.cpp
)

target_sources(
    ${NAME}
    PRIVATE
        FILE_SET HEADERS
            FILES
                ./FatalFailure.hpp
                ./VulkanCheck.hpp
                ./graphics/Window.hpp
                ./graphics/Instance.hpp
                ./graphics/Surface.hpp
                ./graphics/Device.hpp
                ./graphics/Swapchain.hpp
                ./graphics/DescriptorSetLayout.hpp
                ./graphics/DescriptorPool.hpp
                ./graphics/DescriptorWriter.hpp
                ./graphics/ComputePipeline.hpp
                ./graphics/Image.hpp
                ./graphics/Buffer.hpp
                ./utility/UniqueHandle.hpp
                ./utility/VulkanDeleter.hpp
                ./utility/VulkanHandleTraits.hpp
                ./utility/VmaUniqueHandle.hpp
                ./voxels/VoxelDefinitions.hpp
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
    INTERFACE $<$<COMPILE_LANGUAGE:CXX>:${PROJECT_WARNINGS}>
)

target_link_libraries(
    ${NAME}
    PRIVATE
        glfw
        glm::glm
        GPUOpen::VulkanMemoryAllocator
        spdlog::spdlog
        Vulkan::Vulkan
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
