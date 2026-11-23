add_executable(4_1_tests
        main.c
        utils/stringop.c
        utils/io.c
        tests.h
#        struct/array.c
        struct/sorted_deque.c
        interactive/menu.c
)

target_include_directories(4_1_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}) # include root tests.h

target_link_libraries(4_1_tests PRIVATE 4_1_core ${CMAKE_DL_LIBS}) # allow dlsym

set_target_properties(4_1_tests PROPERTIES
        ENABLE_EXPORTS TRUE # force symbol export
)

add_test(NAME 4_1.utils.stringop.trim COMMAND 4_1_tests test_trim)

add_test(NAME 4_1.utils.io.multiprint COMMAND 4_1_tests test_multiprint)
add_test(NAME 4_1.utils.io.readline COMMAND 4_1_tests test_readline)

#add_test(NAME 4_1.struct.array COMMAND 4_1_tests test_array)

add_test(NAME 4_1.interactive.menu COMMAND 4_1_tests test_menu)

add_test(NAME 4_1.deque.insert.regular COMMAND 4_1_tests test_deque_order)
#add_test(NAME 4_1.deque.insert.priority COMMAND 4_1_tests test_deque_order_priority) # got no priorities here
