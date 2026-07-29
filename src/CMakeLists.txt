add_library(fieldlab_core STATIC)
add_library(fieldlab_algorithms STATIC)
add_library(fieldlab_io STATIC)
add_library(fieldlab_workflow STATIC)
add_library(fieldlab_result_io STATIC)

add_executable(fieldlab_cli cli/main.cpp)

target_link_libraries(fieldlab_algorithms PUBLIC fieldlab_core)
target_link_libraries(fieldlab_io PUBLIC fieldlab_core)

target_link_libraries(fieldlab_workflow
    PUBLIC fieldlab_core fieldlab_algorithms)

target_link_libraries(fieldlab_result_io
    PUBLIC fieldlab_core fieldlab_io fieldlab_workflow)

target_link_libraries(fieldlab_cli
    PRIVATE
        CLI11::CLI11 
        fieldlab_io 
        fieldlab_workflow 
        fieldlab_result_io
)

target_compile_definitions(fieldlab_cli PRIVATE
    FIELDLAB_VERSION="${PROJECT_VERSION}"
    FIELDLAB_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
    FIELDLAB_RESULT_CONTRACT_VERSION="1.0"
)

target_sources(fieldlab_core
    PRIVATE 
        core/point_cloud.cpp
)
target_include_directories(fieldlab_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include/fieldlab
)

target_sources(fieldlab_algorithms
    PRIVATE 
        algorithms/algorithms.cpp
)
target_include_directories(fieldlab_algorithms
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include/fieldlab
)

target_sources(fieldlab_io
    PRIVATE
        io/fieldlab_io.cpp
)
target_include_directories(fieldlab_io
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include/fieldlab
)

target_sources(fieldlab_workflow
    PRIVATE
        workflow/workflow.cpp
)
target_include_directories(fieldlab_workflow
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include/fieldlab
)

target_sources(fieldlab_result_io
    PRIVATE
        result_io/result_io.cpp
)
target_include_directories(fieldlab_result_io
    PUBLIC          
        ${PROJECT_SOURCE_DIR}/include/fieldlab
)

foreach(target
        fieldlab_core
        fieldlab_algorithms
        fieldlab_io
        fieldlab_workflow
        fieldlab_result_io
        fieldlab_cli)
    fieldlab_enable_warnings(${target})
    fieldlab_enable_sanitizers(${target})
endforeach()