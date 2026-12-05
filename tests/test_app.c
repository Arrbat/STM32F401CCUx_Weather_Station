/*
Issue is appeared multiple times accross this test file:
fix: the place of call in calls' sequence is a magic number
In other words "call_count == X" is a comparasion with magic number
*/


#include "app.h"
#include "driver_uart.h"
#include "logger.h"
#include "test_support.h"
#include <string.h>

static enum drv_uart_status uart_init_status;
static enum logger_status logger_init_status;
static enum logger_status logger_log_status;
static int call_order[3];
static size_t call_count;
static void *uart_arg;
static enum log_level logged_level;
static const char *logged_message;

enum drv_uart_status
drv_uart_init(void *handle)
{
    call_order[call_count++] = 1;
    uart_arg = handle;
    return uart_init_status;
}

enum logger_status
logger_init(void)
{
    call_order[call_count++] = 2;
    return logger_init_status;
}

enum logger_status
logger_log(enum log_level level, const char *message)
{
    call_order[call_count++] = 3;
    logged_level = level;
    logged_message = message;
    return logger_log_status;
}

static void
reset_mocks(void)
{
    call_count = 0U;
    uart_arg = NULL;
    uart_init_status = DRV_UART_OK;
    logger_init_status = LOGGER_OK;
    logger_log_status = LOGGER_OK;
}

static int
success_order_and_repeat(void)
{
    int handle;
    reset_mocks();
    CHECK(app_init(&handle) == APP_OK);
    CHECK(call_count == 3U);
    CHECK(call_order[0] == 1 && call_order[1] == 2 && call_order[2] == 3);
    CHECK(uart_arg == &handle);
    CHECK(logged_level == LOG_LEVEL_INFO);
    /* fix: test is dependent on log message inside implementation */
    CHECK(strcmp(logged_message, "Initialized main components") == 0);

    call_count = 0U;
    CHECK(app_init(&handle) == APP_OK);
    CHECK(call_count == 2U);
    CHECK(call_order[0] == 1 && call_order[1] == 2);
    return EXIT_SUCCESS;
}

static int
already_initialized_components(void)
{
    int handle;
    reset_mocks();
    uart_init_status = DRV_UART_ERR_ALREADY_INIT;
    logger_init_status = LOGGER_ERR_ALREADY_INIT;
    CHECK(app_init(&handle) == APP_OK);
    CHECK(call_count == 3U);
    CHECK(call_order[0] == 1 && call_order[1] == 2 && call_order[2] == 3);
    CHECK(uart_arg == &handle);
    return EXIT_SUCCESS;
}

static int
uart_error(void)
{
    int handle;
    reset_mocks();
    uart_init_status = DRV_UART_ERR_PARAM;
    CHECK(app_init(&handle) == APP_ERR_UART);
    CHECK(call_count == 1U && call_order[0] == 1);
    return EXIT_SUCCESS;
}

static int
logger_init_error(void)
{
    int handle;
    reset_mocks();
    uart_init_status = DRV_UART_ERR_ALREADY_INIT;
    logger_init_status = LOGGER_ERR_PARAM;
    CHECK(app_init(&handle) == APP_ERR_LOGGER_INIT);
    CHECK(call_count == 2U);
    CHECK(call_order[0] == 1 && call_order[1] == 2);
    return EXIT_SUCCESS;
}

static int
logger_write_error(void)
{
    int handle;
    reset_mocks();
    logger_init_status = LOGGER_ERR_ALREADY_INIT;
    logger_log_status = LOGGER_ERR_BUSY;
    CHECK(app_init(&handle) == APP_ERR_LOGGER);
    CHECK(call_count == 3U);
    CHECK(call_order[0] == 1 && call_order[1] == 2 && call_order[2] == 3);
    return EXIT_SUCCESS;
}

int
main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    if (strcmp(argv[1], "success_order_and_repeat") == 0)
    {
        return success_order_and_repeat();
    }
    if (strcmp(argv[1], "already_initialized_components") == 0)
    {
        return already_initialized_components();
    }
    if (strcmp(argv[1], "uart_error") == 0)
    {
        return uart_error();
    }
    if (strcmp(argv[1], "logger_init_error") == 0)
    {
        return logger_init_error();
    }
    if (strcmp(argv[1], "logger_write_error") == 0)
    {
        return logger_write_error();
    }
    return EXIT_FAILURE;
}
