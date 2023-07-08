# Adapted from https://github.com/Crascit/DownloadProject/blob/master/CMakeLists.txt
#
# CAVEAT: use DownloadProject.cmake
#~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
#
if (CMAKE_VERSION VERSION_LESS 3.2)
    set(UPDATE_DISCONNECTED_IF_AVAILABLE "")
else ()
    set(UPDATE_DISCONNECTED_IF_AVAILABLE "UPDATE_DISCONNECTED 1")
endif ()

include(DownloadProject)
download_project(PROJ rmqrmm
        GIT_REPOSITORY https://github.com/duscob/rmq.git
        GIT_TAG master
        ${UPDATE_DISCONNECTED_IF_AVAILABLE})


set(rmqrmm_build_tools OFF CACHE BOOL "")
set(rmqrmm_build_tests OFF CACHE BOOL "")
set(rmqrmm_build_benchmarks OFF CACHE BOOL "")
set(rmqrmm_install OFF CACHE BOOL "")

add_subdirectory(${rmqrmm_SOURCE_DIR} ${rmqrmm_BINARY_DIR} EXCLUDE_FROM_ALL)

include_directories("${rmqrmm_SOURCE_DIR}/include")
