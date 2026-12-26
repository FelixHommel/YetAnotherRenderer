set(NAME "VoxParser")
include(${PROJECT_SOURCE_DIR}/cmake/StaticAnalyzers.cmake)

add_library(
    ${NAME}
    ./VoxPalette.cpp
    ./VoxParser.cpp
    ./format/Chunk.cpp
    ./format/ChunkParsers.cpp
    ./utility/BinaryReader.cpp
)

target_sources(
    ${NAME}
    PRIVATE
        FILE_SET HEADERS
            FILES
                ./VoxDocument.hpp
                ./VoxError.hpp
                ./VoxPalette.hpp
                ./VoxParser.hpp
                ./format/Chunk.hpp
                ./format/ChunkParsers.hpp
                ./utility/BinaryReader.hpp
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
