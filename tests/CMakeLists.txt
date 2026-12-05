function(add_host_test target test_source)
    add_executable(${target} ${test_source} ${ARGN})
    target_include_directories(${target} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/mocks
        ${PROJECT_SOURCE_DIR}/app/inc
        ${PROJECT_SOURCE_DIR}/drivers
        ${PROJECT_SOURCE_DIR}/platform/stm32
        ${PROJECT_SOURCE_DIR}/toolchain
    )
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endfunction()

function(add_host_cases target)
    foreach(test_case IN LISTS ARGN)
        add_test(NAME ${target}.${test_case}
                 COMMAND ${target} ${test_case})
    endforeach()
endfunction()

add_host_test(test_app test_app.c
    ${PROJECT_SOURCE_DIR}/app/src/app.c)
add_host_cases(test_app
    success_order_and_repeat
    already_initialized_components
    uart_error
    logger_init_error
    logger_write_error)

add_host_test(test_diagnostics test_diagnostics.c
    ${PROJECT_SOURCE_DIR}/app/src/diagnostics.c)
add_host_cases(test_diagnostics
    phase_codes
    error_recording
    assertion_recording)

add_host_test(test_logger test_logger.c
    ${PROJECT_SOURCE_DIR}/app/src/logger.c)
add_host_cases(test_logger
    initialization_and_precondition
    levels_and_empty_message
    truncation_and_length
    invalid_arguments
    driver_status_mapping)

add_host_test(test_startup test_startup.c
    ${PROJECT_SOURCE_DIR}/app/src/startup.c
    ${PROJECT_SOURCE_DIR}/app/src/diagnostics.c)
add_host_cases(test_startup
    immediate_success
    retry_then_success
    retry_exhausted
    fatal_failure
    logger_failure_reporting
    degraded_report)

add_host_test(test_driver_uart test_driver_uart.c
    ${PROJECT_SOURCE_DIR}/drivers/driver_uart.c)
add_host_cases(test_driver_uart
    initialization_contract
    write_preconditions
    maximum_write
    full_queue_boundary
    initial_hal_errors
    deferred_hal_error
    deferred_hal_busy
    ignores_unrelated_completion)


add_host_test(test_diagnostics_port test_diagnostics_port.c
    ${PROJECT_SOURCE_DIR}/platform/stm32/diagnostics_port.c
    ${PROJECT_SOURCE_DIR}/app/src/diagnostics.c)
add_host_cases(test_diagnostics_port
    warning_success
    warning_not_ready_timeout
    warning_hal_errors
    delay_and_interrupt_control)
