add_library(3_1_core STATIC
        model/chmod.c
        model/chmod.h
        interactive/display.c
        interactive/display.h
        model/bitmap.h
        utils/file.c
        utils/file.h
)

target_include_directories(3_1_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(3_1_app main.c)

target_link_libraries(3_1_app PRIVATE 3_1_core)
