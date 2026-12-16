add_library(3_C2_core STATIC
        comms/ipc.h
        comms/server.c
        comms/server.h
        utils/fd.c
        utils/fd.h
        utils/epoll.c
        utils/epoll.h
)

target_include_directories(3_C2_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(3_C2_app main.c)

target_link_libraries(3_C2_app PRIVATE 3_C2_core)
