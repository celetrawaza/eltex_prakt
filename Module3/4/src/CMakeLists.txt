add_library(3_4_core STATIC
        comms/roles.c
        comms/roles.h
        utility.h
        comms/ipc.c
        comms/ipc.h
)

target_compile_definitions(3_4_core PUBLIC USE_POSIX)

target_include_directories(3_4_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(3_4_app main.c)

target_link_libraries(3_4_app PRIVATE 3_4_core)
