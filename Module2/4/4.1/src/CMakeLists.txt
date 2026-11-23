add_library(4_1_core STATIC
        struct/phonebook.c
        struct/phonebook.h
        struct/fullname.c
        struct/fullname.h
        utils/helpers.h
        utils/io.c
        utils/io.h
        interactive/display.c
        interactive/display.h
        interactive/menu.c
        interactive/menu.h
        utils/stringop.c
        utils/stringop.h
)

add_library(4_1_struct SHARED
        struct/sorted_deque.c
        struct/sorted_deque.h
)

target_include_directories(4_1_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders
target_include_directories(4_1_struct PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(4_1_app main.c)

target_link_libraries(4_1_core PRIVATE 4_1_struct)
target_link_libraries(4_1_app PRIVATE 4_1_core)
