#include "driver_uart.h"
#include "logger.h"
#include "test_support.h"
#include <string.h>

static enum drv_uart_status write_status;
static char written[MAX_LOG_LENGTH];
static size_t written_length;
static unsigned int write_count;

enum drv_uart_status
drv_uart_write(const char *buffer, size_t buffer_length)
{
    written_length = buffer_length;
    if (buffer_length <= sizeof(written))
    {
        memcpy(written, buffer, buffer_length);
    }
    write_count++;
    return write_status;
}

static void
reset_writer(void)
{
    write_status = DRV_UART_OK;
    written_length = 0U;
    write_count = 0U;
    memset(written, 0, sizeof(written));
}

static int
initialization_and_precondition(void)
{
    reset_writer();
    CHECK(logger_log(LOG_LEVEL_INFO, "not ready") == LOGGER_ERR_NOT_INIT);
    CHECK(write_count == 0U);
    CHECK(logger_init() == LOGGER_OK);
    CHECK(logger_init() == LOGGER_ERR_ALREADY_INIT);
    CHECK(logger_log(LOG_LEVEL_INFO, "ready") == LOGGER_OK);
    CHECK(write_count == 1U);
    return EXIT_SUCCESS;
}

static int
levels_and_empty_message(void)
{
    static const char *const frames[] = {
        "[NONE] value\r\n", "[ERROR] value\r\n", "[WARNING] value\r\n",
        "[INFO] value\r\n", "[DEBUG] value\r\n",
    };

    static const enum log_level levels[] = {
        LOG_LEVEL_NONE, LOG_LEVEL_ERROR, LOG_LEVEL_WARNING,
        LOG_LEVEL_INFO, LOG_LEVEL_DEBUG,
    };

    reset_writer();
    CHECK(logger_init() == LOGGER_OK);
    for (size_t i = 0U; i < (sizeof(levels) / sizeof(levels[0])); i++)
    {
        CHECK(logger_log(levels[i], "value") == LOGGER_OK);
        CHECK(written_length == strlen(frames[i]));
        CHECK(memcmp(written, frames[i], written_length) == 0);
    }
    CHECK(logger_log(LOG_LEVEL_NONE, "") == LOGGER_OK);
    CHECK(written_length == strlen("[NONE] \r\n"));
    CHECK(memcmp(written, "[NONE] \r\n", written_length) == 0);
    return EXIT_SUCCESS;
}

static int
truncation_and_length(void)
{
    char message[160];
    memset(message, 'x', sizeof(message) - 1U);
    message[sizeof(message) - 1U] = '\0';
    reset_writer();
    CHECK(logger_init() == LOGGER_OK);
    CHECK(logger_log(LOG_LEVEL_INFO, message) == LOGGER_OK);
    CHECK(written_length == MAX_LOG_LENGTH);
    CHECK(memcmp(written, "[INFO] ", 7U) == 0);
    for (size_t i = 7U; i < MAX_LOG_LENGTH - 2U; i++)
    {
        CHECK(written[i] == 'x');
    }
    CHECK(written[MAX_LOG_LENGTH - 2U] == '\r');
    CHECK(written[MAX_LOG_LENGTH - 1U] == '\n');
    return EXIT_SUCCESS;
}

static int
invalid_arguments(void)
{
    reset_writer();
    CHECK(logger_init() == LOGGER_OK);
    CHECK(logger_log(LOG_LEVEL_INFO, NULL) == LOGGER_ERR_PARAM);
    CHECK(logger_log((enum log_level)99, "invalid") == LOGGER_ERR_PARAM);
    CHECK(write_count == 0U);
    return EXIT_SUCCESS;
}

static int
driver_status_mapping(void)
{
    static const struct
    {
        enum drv_uart_status driver_status;
        enum logger_status logger_status;
    } cases[] = {
        { DRV_UART_OK, LOGGER_OK },
        { DRV_UART_ERR_BUSY, LOGGER_ERR_BUSY },
        { DRV_UART_ERR_PARAM, LOGGER_ERR_DRIVER },
        { DRV_UART_ERR_NOT_INIT, LOGGER_ERR_DRIVER },
        { DRV_UART_ERR_ALREADY_INIT, LOGGER_ERR_DRIVER },
        { DRV_UART_ERR_HAL, LOGGER_ERR_DRIVER },
        { (enum drv_uart_status)99, LOGGER_ERR_DRIVER },
    };

    reset_writer();
    CHECK(logger_init() == LOGGER_OK);
    for (size_t i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++)
    {
        write_status = cases[i].driver_status;
        CHECK(logger_log(LOG_LEVEL_ERROR, "mapping") == cases[i].logger_status);
    }
    CHECK(write_count == sizeof(cases) / sizeof(cases[0]));
    return EXIT_SUCCESS;
}

int
main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    if (strcmp(argv[1], "initialization_and_precondition") == 0)
    {
        return initialization_and_precondition();
    }
    if (strcmp(argv[1], "levels_and_empty_message") == 0)
    {
        return levels_and_empty_message();
    }
    if (strcmp(argv[1], "truncation_and_length") == 0)
    {
        return truncation_and_length();
    }
    if (strcmp(argv[1], "invalid_arguments") == 0)
    {
        return invalid_arguments();
    }
    if (strcmp(argv[1], "driver_status_mapping") == 0)
    {
        return driver_status_mapping();
    }
    return EXIT_FAILURE;
}
