cmake_minimum_required(VERSION 4.4)
project(3_6 C)

set(CMAKE_C_STANDARD 11)

# Add STC
include(FetchContent)
FetchContent_Declare(
        stc
        GIT_REPOSITORY https://github.com/stclib/STC
        GIT_TAG        main
)
FetchContent_MakeAvailable(stc)
add_library(stc INTERFACE)
target_include_directories(stc INTERFACE "${stc_SOURCE_DIR}/include")

add_subdirectory(src)
