add_executable(2_1_tests
        main.c
        utils/stringop.c
        utils/io.c
        tests.h
        struct/array.c
        interactive/menu.c
)

target_include_directories(2_1_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}) # include root tests.h

target_link_libraries(2_1_tests PRIVATE 2_1_core ${CMAKE_DL_LIBS}) # allow dlsym

set_target_properties(2_1_tests PROPERTIES
        ENABLE_EXPORTS TRUE # force symbol export
)

add_test(NAME 2_1.utils.stringop.trim COMMAND 2_1_tests test_trim)

add_test(NAME 2_1.utils.io.multiprint COMMAND 2_1_tests test_multiprint)
add_test(NAME 2_1.utils.io.readline COMMAND 2_1_tests test_readline)

add_test(NAME 2_1.struct.array COMMAND 2_1_tests test_array)

add_test(NAME 2_1.interactive.menu COMMAND 2_1_tests test_menu)
