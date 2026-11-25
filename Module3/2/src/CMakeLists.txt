add_library(3_2_core STATIC
        comms/roles.c
        comms/roles.h
)

target_include_directories(3_2_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

target_link_libraries(3_2_core PRIVATE stc)

add_executable(3_2_app main.c)

target_link_libraries(3_2_app PRIVATE 3_2_core)
