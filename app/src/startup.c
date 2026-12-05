#include "startup.h"
#include "app.h"
#include "diagnostics.h"
#include <stdbool.h>

enum
{
    APP_RETRY_COUNT = 1U,
    APP_RETRY_INTERVAL_MS = 1000U,
};

static bool
app_status_is_retryable(enum app_status status)
{
    if (status == APP_ERR_UART || status == APP_ERR_LOGGER_INIT
        || status == APP_ERR_LOGGER)
    {
        return true;
    }

    return false;
}

enum startup_result
startup_run(void *uart_handle, const struct startup_callbacks *callbacks,
            void *context)
{
    static uint8_t retry_message[] = "[WARN] App init failed; retrying\r\n";

    for (uint32_t attempt = 0U;; attempt++)
    {
        enum app_status status = app_init(uart_handle);

        if (status == APP_OK)
        {
            g_init_error = 0U;
            return STARTUP_OK;
        }

        g_init_error
            = (uint32_t)ERROR_CODE_APP_BASE
              | ((uint32_t)status & (uint32_t)ERROR_CODE_APP_STATUS_MASK);
        if (status == APP_ERR_LOGGER)
        {
            g_log_error = ERROR_CODE_LOG_WARNING;
        }

        if (!app_status_is_retryable(status))
        {
            return STARTUP_FATAL;
        }

        if (attempt >= APP_RETRY_COUNT)
        {
            return STARTUP_DEGRADED;
        }

        callbacks->write_warning(context, retry_message,
                                 sizeof(retry_message) - 1U);
        callbacks->delay(context, APP_RETRY_INTERVAL_MS);
    }
}

void
startup_report_degraded(const struct startup_callbacks *callbacks,
                        void *context)
{
    static uint8_t incomplete_message[]
        = "[WARN] App init incomplete after retries\r\n";

    diagnostics_set_phase(ERROR_PHASE_DEGRADED);
    g_init_error = ERROR_CODE_APP_DEGRADED;
    callbacks->write_warning(context, incomplete_message,
                             sizeof(incomplete_message) - 1U);
}
