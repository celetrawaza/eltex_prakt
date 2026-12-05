add_executable(4_2_tests
        main.c
        tests.h
        struct/priority_deque.c
)

target_include_directories(4_2_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}) # include root tests.h

target_link_libraries(4_2_tests PRIVATE 4_2_core ${CMAKE_DL_LIBS}) # allow dlsym

set_target_properties(4_2_tests PROPERTIES
        ENABLE_EXPORTS TRUE # force symbol export
)

add_test(NAME 4_2.deque.insert.regular COMMAND 4_2_tests test_deque_order)
add_test(NAME 4_2.deque.insert.priority COMMAND 4_2_tests test_deque_order_priority)
add_test(NAME 4_2.deque.pop.priority.closest COMMAND 4_2_tests test_deque_extraction_priority_closest)