add_library(3_1_core STATIC
        io/ipc.c
        io/ipc.h
        io/io_general.c
        io/io_general.h
        io/file_transfer.c
        io/file_transfer.h
        utility.h
)

target_include_directories(3_1_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(3_1_app main.c)

target_link_libraries(3_1_app PRIVATE 3_1_core)
