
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
        include/hsi/wt_fbb.hpp)

include(ConfigRMQRMM)
set(RMQRMM_LIB rmqrmm)
set(LIBS ${LIBS} ${RMQRMM_LIB})

add_library(hsi ${SOURCE_FILES})
add_dependencies(hsi ${LIBS})
