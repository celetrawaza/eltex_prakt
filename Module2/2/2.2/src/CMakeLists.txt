add_library(2_2_core STATIC
        calculator/calc.c
        calculator/calc.h
        functions/common.h
        interactive/menu.c
        interactive/menu.h
        utils/stringop.c
        utils/stringop.h
        utils/loader.c
        utils/loader.h
)

add_library(2_2_functions_additive SHARED
        functions/additive.c
        functions/additive.h
)
#target_link_options(2_2_functions_additive PRIVATE "-Wl,-Bsymbolic")
#target_compile_options(2_2_functions_additive PRIVATE "-fno-builtin-div" "-fno-builtin")
#target_link_options(2_2_functions_additive PRIVATE "-nodefaultlibs" "-lc")
add_library(2_2_functions_multiplicative SHARED
        functions/multiplicative.c
        functions/multiplicative.h
)
#target_link_options(2_2_functions_multiplicative PRIVATE "-Wl,-Bsymbolic")
#target_compile_options(2_2_functions_multiplicative PRIVATE "-fno-builtin-div" "-fno-builtin")
#target_link_options(2_2_functions_multiplicative PRIVATE "-nodefaultlibs" "-lc")

target_include_directories(2_2_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # allow includes from other folders

add_executable(2_2_app main.c)

target_link_libraries(2_2_app PRIVATE 2_2_core)
