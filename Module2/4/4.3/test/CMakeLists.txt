add_executable(4_3_tests
        main.c
        tests.h
        struct/binary_tree.c
)

target_include_directories(4_3_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}) # include root tests.h

target_link_libraries(4_3_tests PRIVATE 4_3_struct ${CMAKE_DL_LIBS}) # allow dlsym

set_target_properties(4_3_tests PROPERTIES
        ENABLE_EXPORTS TRUE # force symbol export
)

add_test(NAME 4_3.binary_tree.lifecycle.regular COMMAND 4_3_tests test_binary_tree_lifecycle)
