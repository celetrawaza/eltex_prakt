add_library(2_1_core STATIC
        struct/phonebook.c
        struct/phonebook.h
        struct/fullname.c
        struct/fullname.h
        struct/array.c
        struct/array.h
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

target_include_directories(2_1_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(2_1_app main.c)

target_link_libraries(2_1_app PRIVATE 2_1_core)
