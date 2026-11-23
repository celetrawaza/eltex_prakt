add_library(4_3_struct STATIC
        struct/binary_tree.c
        struct/binary_tree.h
)

target_include_directories(4_3_struct PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

#add_executable(4_3_app main.c)

#target_link_libraries(4_3_app PRIVATE 4_3_struct)
