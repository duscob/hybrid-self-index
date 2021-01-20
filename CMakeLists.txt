option(hsi_build_tools "Build all of hsi's tools." ON)
option(hsi_build_benchmarks "Build all of hsi's benchmarks." ON)


cmake_minimum_required(VERSION 3.0)


#Project Information
project(hsi)


# Location of internal cmake modules
set(CMAKE_MODULE_PATH
        ${CMAKE_MODULE_PATH}
        ${PROJECT_SOURCE_DIR}/cmake)

# Guard against in-source builds and bad build-type strings
include(ConfigSafeGuards)


#Global Setup
set(CMAKE_CXX_STANDARD 14)


# Set common include folder for module
set(COMMON_INCLUDES
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_INSTALL_PREFIX}/include
        ${CMAKE_PREFIX_PATH}/include)

include_directories(${COMMON_INCLUDES})

#TODO Verify these compilation flags
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -ggdb -g")
set(CMAKE_CXX_FLAGS_RELEASE "-Ofast -fstrict-aliasing -DNDEBUG -march=native -fopenmp")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-g -ggdb -Ofast -fstrict-aliasing -march=native")


set(SOURCE_FILES
        ${PROJECT_SOURCE_DIR}/include/hsi/HybridSelfIndex.h
        ${PROJECT_SOURCE_DIR}/src/HybridSelfIndex.cpp
        ${PROJECT_SOURCE_DIR}/include/hsi/wt_fbb.hpp
        ${PROJECT_SOURCE_DIR}/include/hsi/sais.hxx
        ${PROJECT_SOURCE_DIR}/include/hsi/compute_sa.hpp
        ${PROJECT_SOURCE_DIR}/include/hsi/byte_rank.hpp
        ${PROJECT_SOURCE_DIR}/include/hsi/rmq_tree.hpp
        ${PROJECT_SOURCE_DIR}/include/hsi/compute_lz77.hpp)

include(ConfigRMQRMM)
set(RMQRMM_LIB rmqrmm)
set(LIBS ${LIBS} ${RMQRMM_LIB})

find_library(SDSL_LIB sdsl REQUIRED)
find_library(DIVSUFSORT_LIB divsufsort REQUIRED)
find_library(DIVSUFSORT64_LIB divsufsort64 REQUIRED)
set(SDSL_LIBS ${SDSL_LIB} ${DIVSUFSORT_LIB} ${DIVSUFSORT64_LIB})
set(LIBS ${LIBS} ${SDSL_LIBS})

add_library(hsi ${SOURCE_FILES})
target_link_libraries(hsi ${LIBS})
set(LIBS ${LIBS} hsi)


if (hsi_build_tools)
    add_executable(computelz77_hi tool/compute_lz77.cpp)
    target_link_libraries(computelz77_hi ${LIBS})

    add_executable(build_hsi tool/build_hsi.cpp)
    target_link_libraries(build_hsi ${LIBS})

    add_executable(load_hsi tool/load_hsi.cpp)
    target_link_libraries(load_hsi ${LIBS})
endif ()

if (hsi_build_benchmarks)
    include(ConfigGBenchmark)

    find_library(GFLAGS_LIB gflags REQUIRED)
    find_package(Threads)

    add_executable(bm_build_items benchmark/bm_build_items.cpp)
    target_link_libraries(bm_build_items "${GFLAGS_LIB};benchmark;${LIBS};")

    add_executable(bm_locate benchmark/bm_locate.cpp)
    target_link_libraries(bm_locate "${GFLAGS_LIB};benchmark;${LIBS};")
endif ()