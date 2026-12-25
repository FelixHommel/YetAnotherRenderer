set(NAME "YetAnotherRendererTests")

include(${PROJECT_SOURCE_DIR}/cmake/StaticAnalyzers.cmake)

add_executable(${NAME} ./voxParser/VoxParserTests.cpp)

# target_sources(${NAME} PRIVATE FILE_SET HEADERS FILES)

target_compile_features(${NAME} PRIVATE cxx_std_23)
target_compile_options(
    ${NAME}
    INTERFACE $<$<COMPILE_LANGUAGE:CXX>:${PROJECT_WARNINGS}>
)
target_link_libraries(
    ${NAME}
    PRIVATE
        Catch2::Catch2WithMain
        trompeloeil::trompeloeil
        YetAnotherRendererEngine
        VoxParser
)

include(Catch)
include(CTest)
catch_discover_tests(${NAME})
