function(check_report csv window)
    execute_process(COMMAND "${TICKSTATS}" "${csv}" --window "${window}"
                    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT status STREQUAL "0")
        message(FATAL_ERROR "tickstats failed on ${csv}: ${error}")
    endif()
    string(REGEX REPLACE " +" " " normalized "${output}")
    foreach(expected IN LISTS ARGN)
        string(FIND "${normalized}" "${expected}" pos)
        if(pos EQUAL -1)
            message(FATAL_ERROR "Missing '${expected}' in output:\n${output}")
        endif()
    endforeach()
endfunction()

# A price printed to cents would make these different trades look identical.
check_report("${CMAKE_CURRENT_LIST_DIR}/subcent.csv" 300
    "2025-01-15 00:00:00 0.03340000 0.03343000 0.03340000 0.03343000 3.0000 0.03341000 2"
    "trades: 2 malformed lines: 1 overall vwap: 0.03341000")

# Keep the two-decimal format shown in the README.
check_report("${CMAKE_CURRENT_LIST_DIR}/../data/sample_trades.csv" 60
    "2026-01-01 00:00:00 42154.18 42154.18 42079.03 42082.09 70.1966 42104.61 53"
    "trades: 150 malformed lines: 0 overall vwap: 42078.05 realized volatility: 0.1006%")
