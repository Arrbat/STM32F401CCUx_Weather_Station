#include "driver_uart.h"
#include "usart.h"
#include <stdbool.h>
#include <stdint.h>

/* These queue variables are shared with the UART completion ISR. */
/* NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables) */
static uint8_t uart_tx_buffer[DRV_UART_TX_BUFFER_SIZE];
static volatile size_t uart_tx_head;
static volatile size_t uart_tx_tail;
static volatile size_t uart_tx_used;
static volatile size_t uart_tx_in_flight_length;
static volatile bool uart_tx_active;
static volatile enum drv_uart_status uart_tx_deferred_status;
/* NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables) */

static UART_HandleTypeDef **
drv_uart_handle_storage(void)
{
    static UART_HandleTypeDef *handle;
    return &handle;
}

static uint32_t
uart_lock(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static void
uart_unlock(uint32_t primask)
{
    if (primask == 0U)
    {
        __enable_irq();
    }
}

static size_t
uart_ring_advance(size_t index, size_t length)
{
    return (index + length) % (size_t)DRV_UART_TX_BUFFER_SIZE;
}

static enum drv_uart_status
uart_tx_start(UART_HandleTypeDef *handle)
{
    size_t transfer_length = (size_t)DRV_UART_TX_BUFFER_SIZE - uart_tx_tail;

    if (transfer_length > uart_tx_used)
    {
        transfer_length = uart_tx_used;
    }

    HAL_StatusTypeDef hal_status = HAL_UART_Transmit_IT(
        handle, &uart_tx_buffer[uart_tx_tail], (uint16_t)transfer_length);

    if (hal_status == HAL_BUSY)
    {
        return DRV_UART_ERR_BUSY;
    }

    if (hal_status != HAL_OK)
    {
        return DRV_UART_ERR_HAL;
    }

    uart_tx_in_flight_length = transfer_length;
    uart_tx_active = true;
    return DRV_UART_OK;
}

enum drv_uart_status
drv_uart_init(void *handle)
{
    UART_HandleTypeDef **handle_storage = drv_uart_handle_storage();

    if (handle == NULL)
    {
        return DRV_UART_ERR_PARAM;
    }

    if (*handle_storage != NULL)
    {
        if (*handle_storage == handle)
        {
            return DRV_UART_ERR_ALREADY_INIT;
        }
        return DRV_UART_ERR_PARAM;
    }

    *handle_storage = (UART_HandleTypeDef *)handle;

    return DRV_UART_OK;
}

enum drv_uart_status
drv_uart_write(const char *buffer, size_t buffer_length)
{
    UART_HandleTypeDef *handle = *drv_uart_handle_storage();

    if (buffer == NULL || buffer_length == 0
        || buffer_length > DRV_UART_TX_BUFFER_SIZE)
    {
        return DRV_UART_ERR_PARAM;
    }

    if (handle == NULL)
    {
        return DRV_UART_ERR_NOT_INIT;
    }

    uint32_t primask = uart_lock();

    if (uart_tx_deferred_status != DRV_UART_OK)
    {
        enum drv_uart_status status = uart_tx_deferred_status;
        uart_tx_deferred_status = DRV_UART_OK;
        uart_unlock(primask);
        return status;
    }

    if (!uart_tx_active && uart_tx_used > 0U)
    {
        enum drv_uart_status status = uart_tx_start(handle);
        if (status != DRV_UART_OK)
        {
            uart_unlock(primask);
            return status;
        }
    }

    if (buffer_length > (size_t)DRV_UART_TX_BUFFER_SIZE - uart_tx_used)
    {
        uart_unlock(primask);
        return DRV_UART_ERR_BUSY;
    }

    size_t original_head = uart_tx_head;
    size_t original_used = uart_tx_used;

    for (size_t i = 0U; i < buffer_length; i++)
    {
        uart_tx_buffer[uart_tx_head] = (uint8_t)buffer[i];
        uart_tx_head = uart_ring_advance(uart_tx_head, 1U);
    }
    uart_tx_used += buffer_length;

    if (!uart_tx_active)
    {
        enum drv_uart_status status = uart_tx_start(handle);
        if (status != DRV_UART_OK)
        {
            uart_tx_head = original_head;
            uart_tx_used = original_used;
            uart_unlock(primask);
            return status;
        }
    }

    uart_unlock(primask);
    return DRV_UART_OK;
}

void
HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != *drv_uart_handle_storage() || !uart_tx_active)
    {
        return;
    }

    uart_tx_tail = uart_ring_advance(uart_tx_tail, uart_tx_in_flight_length);
    uart_tx_used -= uart_tx_in_flight_length;
    uart_tx_in_flight_length = 0U;
    uart_tx_active = false;

    if (uart_tx_used > 0U)
    {
        enum drv_uart_status status = uart_tx_start(huart);
        if (status != DRV_UART_OK)
        {
            uart_tx_deferred_status = status;
        }
    }
}

