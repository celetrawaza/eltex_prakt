add_library(3_2_core STATIC
        model/ip.c
        model/ip.h
)

target_include_directories(3_2_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(3_2_app main.c)

target_link_libraries(3_2_app PRIVATE 3_2_core)
