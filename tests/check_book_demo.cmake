function(check_session commands expected_status expected_output expected_error)
    set(path "${CMAKE_CURRENT_BINARY_DIR}/book_demo_input.txt")
    file(WRITE "${path}" "${commands}")
    execute_process(COMMAND "${BOOK_DEMO}" ${ARGN} INPUT_FILE "${path}"
                    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    file(REMOVE "${path}")
    if(NOT status STREQUAL expected_status OR NOT output MATCHES "${expected_output}"
       OR NOT error STREQUAL expected_error)
        message(FATAL_ERROR "Unexpected exit ${status} or output: ${output} ${error}")
    endif()
    if(expected_status STREQUAL "1" AND output MATCHES "best bid:")
        message(FATAL_ERROR "Printed a snapshot after rejection: ${output}")
    endif()
endfunction()

set(duplicate "A 1 B 1.00 2\n\nA 1 S 1.05 3\nP\nQ\n")
check_session("${duplicate}" 1 "add rejected" "Error: command rejected at line 3.\n" --strict)
check_session("${duplicate}" 0 "best ask: n/a .*orders: 1" "")
check_session("A 1 B 1.00 2\r\n\r\nA 2 S 1.05 3\r\nP\r\nQ\r\n"
              0 "spread: 0[.]05 .*orders: 2" "" --strict)
check_session("A 7 B 1.00 1\nM 7.25\nP\n" 1 "usage: M" "Error: command rejected at line 2.\n" --strict)
check_session("P\n" 1 "^$" "Usage: book_demo [--strict]\n" --strcit)
check_session("A 7 B 1e17 1\nP\n" 1 "out-of-range price" "Error: command rejected at line 1.\n" --strict)
check_session("A 7 B 1e17 1\nP\nQ\n" 0 "orders: 0" "")
