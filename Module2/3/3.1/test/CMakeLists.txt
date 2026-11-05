add_executable(3_1_tests
        main.c
        tests.h
        model/chmod.c
)

target_include_directories(3_1_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}) # include root tests.h

target_link_libraries(3_1_tests PRIVATE 3_1_core ${CMAKE_DL_LIBS}) # allow dlsym

set_target_properties(3_1_tests PROPERTIES
        ENABLE_EXPORTS TRUE # force symbol export
)

add_test(NAME 3_1.chmod.convert.octal COMMAND 3_1_tests test_convert_octal)
add_test(NAME 3_1.chmod.convert.letter COMMAND 3_1_tests test_convert_letter)
add_test(NAME 3_1.chmod.operate.add COMMAND 3_1_tests test_operate_add)
add_test(NAME 3_1.chmod.operate.sub COMMAND 3_1_tests test_operate_sub)
#add_test(NAME 3_1.chmod.operate.set COMMAND 3_1_tests test_operate_set)
