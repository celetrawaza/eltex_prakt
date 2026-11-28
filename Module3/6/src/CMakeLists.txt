add_library(3_6_core STATIC
        comms/server.c
        comms/server.h
        comms/struct.c
        comms/struct.h
        utility.h
)

target_include_directories(3_6_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

#target_link_libraries(3_6_core PRIVATE stc)

add_executable(3_6_app main.c)

target_link_libraries(3_6_app PRIVATE 3_6_core)
target_link_libraries(3_6_app PRIVATE stc)
