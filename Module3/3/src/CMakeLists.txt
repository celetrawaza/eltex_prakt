#add_library(3_3_core STATIC
#
#)

#target_include_directories(3_3_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(3_3_app main.c)

#target_link_libraries(3_3_app PRIVATE 3_3_core)
