cmake_minimum_required(VERSION 4.4)
project(3_2 C)

set(CMAKE_C_STANDARD 11)

#enable_testing()

# Add STC
include(FetchContent)
FetchContent_Declare(
        stc
        GIT_REPOSITORY https://github.com/stclib/STC
        GIT_TAG        main # Or pin to a specific release tag, e.g., v4.2
)
FetchContent_MakeAvailable(stc)
#file(GLOB STC_SOURCES "${stc_SOURCE_DIR}/src/*.c")
add_library(stc INTERFACE)
#add_library(stc STATIC ${STC_SOURCES})
target_include_directories(stc INTERFACE "${stc_SOURCE_DIR}/include")
#target_include_directories(stc PUBLIC "${stc_SOURCE_DIR}/include")

add_subdirectory(src)

#add_test(NAME test_args COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
#        run_test_args
#)
#
#add_test(NAME test_lifecycle COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
#        run_test_lifecycle
#)
