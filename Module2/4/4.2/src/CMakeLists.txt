add_library(4_2_core STATIC
        struct/priority_deque.c
        struct/priority_deque.h
)

target_include_directories(4_2_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

#add_executable(4_2_app main.c)

#target_link_libraries(4_2_app PRIVATE 4_2_core)
