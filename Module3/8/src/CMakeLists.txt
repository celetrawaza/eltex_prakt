#add_library(3_8_core STATIC
#)
#
#target_include_directories(3_8_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(3_8_app main.c)

#target_link_libraries(3_8_app PRIVATE 3_8_core)
