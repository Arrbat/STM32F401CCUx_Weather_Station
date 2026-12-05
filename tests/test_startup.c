#include "app.h"
#include "diagnostics.h"
#include "startup.h"
#include "test_support.h"
#include <string.h>

static enum app_status app_statuses[3];
static size_t app_status_count;
static size_t app_call_count;
static size_t warning_count;
static size_t delay_count;
static size_t warning_length;
static uint8_t warning_message[80];
static uint32_t delay_value;
static void *expected_context;
static int event_order[4];
static size_t event_count;
static int callback_failed;

enum app_status
app_init(void *uart_handle)
{
    (void)uart_handle;
    size_t index = app_call_count++;
    if (index >= app_status_count)
    {
        return APP_ERR_UART;
    }
    return app_statuses[index];
}

static void
write_warning(void *context, uint8_t *message, size_t length)
{
    if (context != expected_context || length > sizeof(warning_message))
    {
        callback_failed = 1;
        return;
    }
    memcpy(warning_message, message, length);
    warning_length = length;
    warning_count++;
    event_order[event_count++] = 1;
}

static void
delay_callback(void *context, uint32_t delay_ms)
{
    if (context != expected_context)
    {
        callback_failed = 1;
        return;
    }
    delay_value = delay_ms;
    delay_count++;
    event_order[event_count++] = 2;
}

static const struct startup_callbacks callbacks = {
    .write_warning = write_warning,
    .delay = delay_callback,
};

static void
reset_observations(void)
{
    app_status_count = 0U;
    app_call_count = 0U;
    warning_count = 0U;
    delay_count = 0U;
    warning_length = 0U;
    delay_value = 0U;
    event_count = 0U;
    callback_failed = 0;
    memset(warning_message, 0, sizeof(warning_message));
    memset(event_order, 0, sizeof(event_order));
    g_init_error = 0U;
    g_log_error = 0U;
    expected_context = NULL;
}

static int
immediate_success(void)
{
    int context;
    reset_observations();
    expected_context = &context;
    app_statuses[0] = APP_OK;
    app_status_count = 1U;
    CHECK(startup_run(NULL, &callbacks, expected_context) == STARTUP_OK);
    CHECK(app_call_count == 1U);
    CHECK(warning_count == 0U && delay_count == 0U);
    CHECK(g_init_error == 0U);
    CHECK(callback_failed == 0);
    return EXIT_SUCCESS;
}

static int
retry_then_success(void)
{
    int context;
    reset_observations();
    expected_context = &context;
    app_statuses[0] = APP_ERR_UART;
    app_statuses[1] = APP_OK;
    app_status_count = 2U;
    CHECK(startup_run(NULL, &callbacks, expected_context) == STARTUP_OK);
    CHECK(app_call_count == 2U);
    CHECK(warning_count == 1U && delay_count == 1U);
    CHECK(event_count == 2U && event_order[0] == 1 && event_order[1] == 2);
    CHECK(warning_length == strlen("[WARN] App init failed; retrying\r\n"));
    CHECK(memcmp(warning_message, "[WARN] App init failed; retrying\r\n",
                 warning_length)
          == 0);
    CHECK(delay_value == 1000U);
    CHECK(g_init_error == 0U);
    CHECK(callback_failed == 0);
    return EXIT_SUCCESS;
}

static int
retry_exhausted(void)
{
    int context;
    reset_observations();
    expected_context = &context;
    app_statuses[0] = APP_ERR_LOGGER_INIT;
    app_statuses[1] = APP_ERR_LOGGER_INIT;
    app_status_count = 2U;
    CHECK(startup_run(NULL, &callbacks, expected_context) == STARTUP_DEGRADED);
    CHECK(app_call_count == 2U);
    CHECK(warning_count == 1U && delay_count == 1U);
    CHECK(callback_failed == 0);
    CHECK((g_init_error & ERROR_CODE_APP_STATUS_MASK)
          == (uint32_t)APP_ERR_LOGGER_INIT);
    return EXIT_SUCCESS;
}

static int
fatal_failure(void)
{
    reset_observations();
    app_statuses[0] = (enum app_status)99;
    app_status_count = 1U;
    CHECK(startup_run(NULL, &callbacks, NULL) == STARTUP_FATAL);
    CHECK(app_call_count == 1U);
    CHECK(warning_count == 0U && delay_count == 0U);
    CHECK(g_init_error
          == ((uint32_t)ERROR_CODE_APP_BASE
              | ((uint32_t)99U & ERROR_CODE_APP_STATUS_MASK)));
    return EXIT_SUCCESS;
}

static int
logger_failure_reporting(void)
{
    reset_observations();
    app_statuses[0] = APP_ERR_LOGGER;
    app_statuses[1] = APP_ERR_LOGGER;
    app_status_count = 2U;
    CHECK(startup_run(NULL, &callbacks, NULL) == STARTUP_DEGRADED);
    CHECK(g_log_error == ERROR_CODE_LOG_WARNING);
    CHECK(g_init_error == (ERROR_CODE_APP_BASE | APP_ERR_LOGGER));
    return EXIT_SUCCESS;
}

static int
degraded_report(void)
{
    int context;
    reset_observations();
    expected_context = &context;
    startup_report_degraded(&callbacks, expected_context);
    CHECK(g_error_phase == ERROR_PHASE_DEGRADED);
    CHECK(g_init_error == ERROR_CODE_APP_DEGRADED);
    CHECK(callback_failed == 0);
    CHECK(warning_count == 1U);
    CHECK(warning_length
          == strlen("[WARN] App init incomplete after retries\r\n"));
    CHECK(memcmp(warning_message,
                 "[WARN] App init incomplete after retries\r\n", warning_length)
          == 0);
    CHECK(delay_count == 0U);
    return EXIT_SUCCESS;
}

int
main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    if (strcmp(argv[1], "immediate_success") == 0)
    {
        return immediate_success();
    }
    if (strcmp(argv[1], "retry_then_success") == 0)
    {
        return retry_then_success();
    }
    if (strcmp(argv[1], "retry_exhausted") == 0)
    {
        return retry_exhausted();
    }
    if (strcmp(argv[1], "fatal_failure") == 0)
    {
        return fatal_failure();
    }
    if (strcmp(argv[1], "logger_failure_reporting") == 0)
    {
        return logger_failure_reporting();
    }
    if (strcmp(argv[1], "degraded_report") == 0)
    {
        return degraded_report();
    }
    return EXIT_FAILURE;
}
