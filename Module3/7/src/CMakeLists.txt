add_library(3_7_core STATIC
        roles/client.c
        roles/client.h
        roles/server.c
        roles/server.h
        comms/protocol.c
        comms/protocol.h
        utils/signals.c
        utils/signals.h
        comms/net.c
        comms/net.h
)

target_include_directories(3_7_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(3_7_app main.c)

target_link_libraries(3_7_app PRIVATE 3_7_core)
