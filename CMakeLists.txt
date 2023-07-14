cmake_minimum_required(VERSION 3.10)

#Project Information
project(hsi)

option(HSI_ENABLE_TOOLS "Enable tools of the ${PROJECT_NAME} project." ON)
option(HSI_ENABLE_BENCHMARKS "Enable benchmarks of the ${PROJECT_NAME} project." ON)


# Location of internal cmake modules
set(CMAKE_MODULE_PATH
        ${CMAKE_MODULE_PATH}
        ${PROJECT_SOURCE_DIR}/cmake)

# Guard against in-source builds and bad build-type strings
include(ConfigSafeGuards)


#Global Setup
set(CMAKE_CXX_STANDARD 14)

#TODO Verify these compilation flags
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -ggdb -g")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -fstrict-aliasing -DNDEBUG -march=native -fopenmp")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-g -ggdb -Ofast -fstrict-aliasing -march=native")


# Setup dependencies
find_library(RMQRMM_LIB rmqrmm)
if (NOT RMQRMM_LIB)
    include(ConfigRMQRMM)
    set(RMQRMM_LIB rmqrmm)
endif ()
list(APPEND LIBS ${RMQRMM_LIB})

find_package(sdsl 2.1.1 EXACT)
if (NOT sdsl_FOUND)
    include(ConfigSDSL)
endif ()
list(APPEND LIBS sdsl divsufsort divsufsort64)

# Set common include folder for module
set(COMMON_INCLUDES
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_INSTALL_PREFIX}/include
        ${CMAKE_PREFIX_PATH}/include)
include_directories(${COMMON_INCLUDES})

# Build targets
set(SOURCE_FILES
        ${PROJECT_SOURCE_DIR}/include/hsi/HybridSelfIndex.h
        ${PROJECT_SOURCE_DIR}/src/HybridSelfIndex.cpp
        ${PROJECT_SOURCE_DIR}/include/hsi/wt_fbb.hpp
        ${PROJECT_SOURCE_DIR}/include/hsi/sais.hxx
        ${PROJECT_SOURCE_DIR}/include/hsi/compute_sa.hpp
        ${PROJECT_SOURCE_DIR}/include/hsi/byte_rank.hpp
        ${PROJECT_SOURCE_DIR}/include/hsi/rmq_tree.hpp
        ${PROJECT_SOURCE_DIR}/include/hsi/compute_lz77.hpp)

add_library(hsi ${SOURCE_FILES})
target_link_libraries(hsi ${LIBS})


list(APPEND LIBS hsi)

if (HSI_ENABLE_TOOLS)
    add_executable(computelz77_hi tool/compute_lz77.cpp)
    target_link_libraries(computelz77_hi ${LIBS})

    add_executable(build_hsi tool/build_hsi.cpp)
    target_link_libraries(build_hsi ${LIBS})

    add_executable(load_hsi tool/load_hsi.cpp)
    target_link_libraries(load_hsi ${LIBS})
endif ()


if (HSI_ENABLE_BENCHMARKS)
    set(benchmark_LIBS ${LIBS})

    include(ConfigSRIBenchmark)

    find_package(benchmark 1.6)
    if (NOT benchmark_FOUND)
        include(ConfigGBenchmark)
    endif ()
    list(APPEND benchmark_LIBS benchmark::benchmark benchmark::benchmark_main)

    find_library(GFLAGS_LIB gflags REQUIRED)
    list(APPEND benchmark_LIBS ${GFLAGS_LIB})
    find_package(Threads)
    list(APPEND benchmark_LIBS ${CMAKE_THREAD_LIBS_INIT})

    add_executable(bm_build_items benchmark/bm_build_items.cpp)
    target_link_libraries(bm_build_items "${benchmark_LIBS}")

    add_executable(bm_locate benchmark/bm_locate.cpp)
    target_link_libraries(bm_locate "${benchmark_LIBS}")
endif ()