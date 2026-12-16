add_library(3_C1_core STATIC
        roles/client.c
        roles/client.h
        roles/server.c
        roles/server.h
        utils/signals.c
        utils/signals.h
        comms/net.c
        comms/net.h
        utils/debug.c
        utils/debug.h
)

target_include_directories(3_C1_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(3_C1_app main.c)

target_link_libraries(3_C1_app PRIVATE 3_C1_core)
