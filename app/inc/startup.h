#ifndef STARTUP_H
#define STARTUP_H

#include <stddef.h>
#include <stdint.h>

enum startup_result
{
    STARTUP_OK,
    STARTUP_DEGRADED,
    STARTUP_FATAL,
};

struct startup_callbacks
{
    void (*write_warning)(void *context, uint8_t *message, size_t length);
    void (*delay)(void *context, uint32_t delay_ms);
};

enum startup_result startup_run(void *uart_handle,
                                const struct startup_callbacks *callbacks,
                                void *context);
void startup_report_degraded(const struct startup_callbacks *callbacks,
                             void *context);

#endif /* STARTUP_H */
