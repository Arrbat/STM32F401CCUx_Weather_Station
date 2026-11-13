#ifndef DRIVER_UART_H
#define DRIVER_UART_H

#include "gcc.h"
#include <stddef.h>
#include <stdint.h>

enum
{
    DRV_UART_TX_BUFFER_SIZE = 512U,
};

enum drv_uart_status
{
    DRV_UART_OK = 0,
    DRV_UART_ERR_PARAM,
    DRV_UART_ERR_NOT_INIT,
    DRV_UART_ERR_ALREADY_INIT,
    DRV_UART_ERR_BUSY,
    DRV_UART_ERR_HAL,
};

/* A repeated init is accepted only when it uses the original handle. */
WS_MUST_CHECK enum drv_uart_status drv_uart_init(void *handle);

/*  Thread mode only.
    A complete message is queued or rejected with BUSY
    if the ring buffer does not have enough free space. */
WS_MUST_CHECK enum drv_uart_status drv_uart_write(const char *buffer,
                                                  size_t buffer_length);

#endif /* DRIVER_UART_H */
