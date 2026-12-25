set(NAME "VoxParser")
include(${PROJECT_SOURCE_DIR}/cmake/StaticAnalyzers.cmake)

add_library(${NAME} ./VoxParser.cpp ./utility/BinaryReader.cpp ./utility/VoxBuilder.cpp)

target_sources(
    ${NAME}
    PRIVATE
        FILE_SET HEADERS
            FILES
                ./VoxParser.hpp
                ./chunks/VoxChunkHeader.hpp
                ./chunks/VoxChunkId.hpp
                ./chunks/VoxChunkTags.hpp
                ./components/VoxDocument.hpp
                ./components/VoxModel.hpp
                ./components/VoxPalette.hpp
                ./components/VoxVersion.hpp
                ./utility/BinaryReader.hpp
                ./utility/VoxBuilder.hpp
                ./utility/VoxError.hpp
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

target_link_libraries(${NAME} PUBLIC glm::glm)
target_include_directories(${NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
