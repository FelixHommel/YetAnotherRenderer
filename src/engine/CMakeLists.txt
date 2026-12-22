set(NAME "YetAnotherRendererEngine")
include(${PROJECT_SOURCE_DIR}/cmake/StaticAnalyzers.cmake)

add_library(
    ${NAME}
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
    ./graphics/Barrier.cpp
    ./input/Input.cpp
    ./scene/Camera.cpp
    ./scene/FlyCameraController.cpp
    ./voxels/VoxelRenderer.cpp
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
                ./graphics/Barrier.hpp
                ./input/Input.hpp
                ./utility/UniqueHandle.hpp
                ./utility/VmaUniqueHandle.hpp
                ./scene/Camera.hpp
                ./scene/FlyCameraController.hpp
                ./voxels/VoxelDefinitions.hpp
                ./voxels/VoxelRenderer.hpp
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
    PUBLIC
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
)
