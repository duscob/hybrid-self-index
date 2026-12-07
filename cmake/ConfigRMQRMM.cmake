set(ExternalProjectName rmqrmm)

include(FetchContent)
FetchContent_Declare(
        ${ExternalProjectName}
        GIT_REPOSITORY https://github.com/duscob/rmq.git
        GIT_TAG master
)

set(rmqrmm_build_tools OFF CACHE BOOL "")
set(rmqrmm_build_tests OFF CACHE BOOL "")
set(rmqrmm_build_benchmarks OFF CACHE BOOL "")
set(rmqrmm_install OFF CACHE BOOL "")

# rmq declares cmake_minimum_required(VERSION 3.0), which CMake 4 rejects
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_MakeAvailable(${ExternalProjectName})
unset(CMAKE_POLICY_VERSION_MINIMUM)

FetchContent_GetProperties(${ExternalProjectName})
include_directories(${${ExternalProjectName}_SOURCE_DIR}/include)
