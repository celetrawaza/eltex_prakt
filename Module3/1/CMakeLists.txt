cmake_minimum_required(VERSION 4.4)
project(3_1 C)

set(CMAKE_C_STANDARD 11)

enable_testing()

add_subdirectory(src)

#add_test(NAME tests_all COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
#        run_tests_all
#)

add_test(NAME test_pipe COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
        run_test_pipe
)

add_test(NAME test_fifo COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
        run_test_fifo
)

#add_test(NAME test_missing COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
#        run_test_missing
#)

add_test(NAME test_noarg COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
        run_test_noarg
)

add_test(NAME test_badopt COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
        run_test_badopt
)

add_test(NAME test_badinfo COMMAND bash ${CMAKE_SOURCE_DIR}/tests/test.sh $<TARGET_FILE:3_1_app>
        run_test_badfifo
)
