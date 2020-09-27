option(hsi_build_tools "Build all of hsi's tools." ON)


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
set(CMAKE_CXX_STANDARD 11)


# Set common include folder for module
set(COMMON_INCLUDES
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_INSTALL_PREFIX}/include
        ${CMAKE_PREFIX_PATH}/include)

include_directories(${COMMON_INCLUDES})


set(SOURCE_FILES
        include/hsi/HybridSelfIndex.h
        src/HybridSelfIndex.cpp
        include/hsi/wt_fbb.hpp
        include/hsi/sais.hxx
        include/hsi/compute_sa.hpp
        include/hsi/byte_rank.hpp
        include/hsi/rmq_tree.hpp
        include/hsi/compute_lz77.hpp)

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
