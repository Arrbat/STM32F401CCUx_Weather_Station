#include "diagnostics_port.h"
#include "diagnostics.h"
#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

enum
{
    UART_READY_TIMEOUT_MS = 200U,
    UART_WRITE_TIMEOUT_MS = 100U,
};

static bool
uart_wait_ready(UART_HandleTypeDef *uart, uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();

    while (uart->gState != HAL_UART_STATE_READY)
    {
        if ((HAL_GetTick() - start) >= timeout_ms)
        {
            return false;
        }
    }

    return true;
}

void
stm32_diagnostics_write_warning(void *context, uint8_t *message, size_t length)
{
    UART_HandleTypeDef *uart = context;
    HAL_StatusTypeDef status = HAL_ERROR;

    if (uart_wait_ready(uart, UART_READY_TIMEOUT_MS))
    {
        status = HAL_UART_Transmit(uart, message, (uint16_t)length,
                                   UART_WRITE_TIMEOUT_MS);
    }

    if (status != HAL_OK)
    {
        g_log_error = (uint32_t)ERROR_CODE_LOG_WARNING | (uint32_t)status;
    }
}

void
stm32_diagnostics_delay(void *context, uint32_t delay_ms)
{
    (void)context;
    HAL_Delay(delay_ms);
}

void
stm32_diagnostics_disable_interrupts(void)
{
    __disable_irq();
}

_Noreturn void
stm32_diagnostics_halt(void)
{
    __disable_irq();

    if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0U)
    {
        __BKPT(0);
    }

    while (true)
    {
    }
}
