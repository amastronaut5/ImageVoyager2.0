cmake_minimum_required(VERSION 3.16)
project(ImageVoyagerBenchmarks LANGUAGES CXX)

# Normally use OpenCVConfig.cmake. The explicit paths also support a minimal,
# locally extracted SDK without the complete OpenCV CMake package.
set(BENCH_OPENCV_INCLUDE_DIR "" CACHE PATH "Optional OpenCV include directory")
set(BENCH_OPENCV_CORE_LIBRARY "" CACHE FILEPATH "Optional OpenCV core library")
set(BENCH_OPENCV_IMGPROC_LIBRARY "" CACHE FILEPATH "Optional OpenCV imgproc library")
add_executable(bench_pipeline bench_pipeline.cpp)
target_compile_features(bench_pipeline PRIVATE cxx_std_17)
if(BENCH_OPENCV_INCLUDE_DIR AND BENCH_OPENCV_CORE_LIBRARY AND BENCH_OPENCV_IMGPROC_LIBRARY)
    target_include_directories(bench_pipeline PRIVATE "${BENCH_OPENCV_INCLUDE_DIR}")
    target_link_libraries(bench_pipeline PRIVATE "${BENCH_OPENCV_CORE_LIBRARY}" "${BENCH_OPENCV_IMGPROC_LIBRARY}")
else()
    find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc)
    target_include_directories(bench_pipeline PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(bench_pipeline PRIVATE ${OpenCV_LIBS})
endif()
if(WIN32)
    target_link_libraries(bench_pipeline PRIVATE Psapi)
endif()
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
execute_process(COMMAND git rev-parse HEAD WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/.."
    OUTPUT_VARIABLE BENCH_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
target_compile_definitions(bench_pipeline PRIVATE
    BENCH_SOURCE_COMMIT="${BENCH_COMMIT}"
    BENCH_BUILD_TYPE="$<CONFIG>"
    BENCH_COMPILER="${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}"
    BENCH_DEFAULT_OUTPUT="${CMAKE_CURRENT_SOURCE_DIR}")
