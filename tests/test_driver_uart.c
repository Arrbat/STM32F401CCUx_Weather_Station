#include "driver_uart.h"
#include "stm32f4xx_hal.h"
#include "test_support.h"
#include <string.h>

static HAL_StatusTypeDef next_hal_status;
static unsigned int hal_call_count;
static size_t last_transfer_length;
static uint8_t last_transfer[DRV_UART_TX_BUFFER_SIZE];
static UART_HandleTypeDef *last_uart;
static uint32_t primask;

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *uart);

HAL_StatusTypeDef
HAL_UART_Transmit_IT(UART_HandleTypeDef *uart, const uint8_t *data,
                     uint16_t length)
{
    last_uart = uart;
    last_transfer_length = length;
    if (length <= sizeof(last_transfer))
    {
        memcpy(last_transfer, data, length);
    }
    hal_call_count++;
    return next_hal_status;
}

uint32_t
__get_PRIMASK(void)
{
    return primask;
}

void
__disable_irq(void)
{
    primask = 1U;
}

void
__enable_irq(void)
{
    primask = 0U;
}

static void
set_hal_result(HAL_StatusTypeDef status)
{
    next_hal_status = status;
}

static int
initialization_contract(void)
{
    UART_HandleTypeDef uart;
    UART_HandleTypeDef another_uart;
    CHECK(drv_uart_init(NULL) == DRV_UART_ERR_PARAM);
    CHECK(drv_uart_init(&uart) == DRV_UART_OK);
    CHECK(drv_uart_init(&uart) == DRV_UART_ERR_ALREADY_INIT);
    CHECK(drv_uart_init(&another_uart) == DRV_UART_ERR_PARAM);
    CHECK(drv_uart_write("x", 1U) == DRV_UART_OK);
    CHECK(last_uart == &uart && last_transfer_length == 1U);
    return EXIT_SUCCESS;
}

static int
write_preconditions(void)
{
    CHECK(drv_uart_write(NULL, 1U) == DRV_UART_ERR_PARAM);
    CHECK(drv_uart_write("x", 0U) == DRV_UART_ERR_PARAM);
    CHECK(drv_uart_write("x", (size_t)DRV_UART_TX_BUFFER_SIZE + 1U)
          == DRV_UART_ERR_PARAM);
    CHECK(drv_uart_write("x", 1U) == DRV_UART_ERR_NOT_INIT);
    CHECK(hal_call_count == 0U);
    return EXIT_SUCCESS;
}

static int
maximum_write(void)
{
    UART_HandleTypeDef uart;
    uint8_t message[DRV_UART_TX_BUFFER_SIZE];
    for (size_t i = 0U; i < sizeof(message); i++)
    {
        message[i] = (uint8_t)('a' + (i % 26U));
    }
    CHECK(drv_uart_init(&uart) == DRV_UART_OK);
    CHECK(drv_uart_write((const char *)message, sizeof(message))
          == DRV_UART_OK);
    CHECK(hal_call_count == 1U);
    CHECK(last_uart == &uart && last_transfer_length == sizeof(message));
    CHECK(memcmp(last_transfer, message, sizeof(message)) == 0);
    HAL_UART_TxCpltCallback(&uart);
    HAL_UART_TxCpltCallback(&uart);
    CHECK(hal_call_count == 1U);
    CHECK(drv_uart_write("z", 1U) == DRV_UART_OK);
    CHECK(hal_call_count == 2U);
    CHECK(last_transfer_length == 1U && last_transfer[0] == (uint8_t)'z');
    return EXIT_SUCCESS;
}

static int
full_queue_boundary(void)
{
    UART_HandleTypeDef uart;
    char first[400];
    char second[300];
    memset(first, 'a', sizeof(first));
    memset(second, 'b', sizeof(second));
    CHECK(drv_uart_init(&uart) == DRV_UART_OK);
    CHECK(drv_uart_write(first, sizeof(first)) == DRV_UART_OK);
    CHECK(last_transfer_length == sizeof(first));
    HAL_UART_TxCpltCallback(&uart);

    CHECK(drv_uart_write(second, sizeof(second)) == DRV_UART_OK);
    CHECK(last_transfer_length == DRV_UART_TX_BUFFER_SIZE - 400U);
    CHECK(memcmp(last_transfer, second, last_transfer_length) == 0);
    CHECK(drv_uart_write("overflow", DRV_UART_TX_BUFFER_SIZE - 299U)
          == DRV_UART_ERR_BUSY);
    HAL_UART_TxCpltCallback(&uart);
    CHECK(last_transfer_length == 188U);
    CHECK(memcmp(last_transfer, second + 112U, 188U) == 0);
    HAL_UART_TxCpltCallback(&uart);
    CHECK(drv_uart_write(first, sizeof(first)) == DRV_UART_OK);
    CHECK(hal_call_count == 4U);
    return EXIT_SUCCESS;
}

static int
initial_hal_errors(void)
{
    UART_HandleTypeDef uart;
    CHECK(drv_uart_init(&uart) == DRV_UART_OK);
    set_hal_result(HAL_BUSY);
    CHECK(drv_uart_write("b", 1U) == DRV_UART_ERR_BUSY);
    set_hal_result(HAL_ERROR);
    CHECK(drv_uart_write("e", 1U) == DRV_UART_ERR_HAL);
    set_hal_result(HAL_OK);
    CHECK(drv_uart_write("o", 1U) == DRV_UART_OK);
    CHECK(last_transfer_length == 1U && last_transfer[0] == (uint8_t)'o');
    return EXIT_SUCCESS;
}

static int
deferred_hal_error(void)
{
    UART_HandleTypeDef uart;
    CHECK(drv_uart_init(&uart) == DRV_UART_OK);
    CHECK(drv_uart_write("a", 1U) == DRV_UART_OK);
    CHECK(drv_uart_write("b", 1U) == DRV_UART_OK);
    set_hal_result(HAL_ERROR);
    HAL_UART_TxCpltCallback(&uart);
    CHECK(drv_uart_write("c", 1U) == DRV_UART_ERR_HAL);
    set_hal_result(HAL_OK);
    CHECK(drv_uart_write("c", 1U) == DRV_UART_OK);
    CHECK(last_transfer_length == 1U && last_transfer[0] == (uint8_t)'b');
    return EXIT_SUCCESS;
}

static int
deferred_hal_busy(void)
{
    UART_HandleTypeDef uart;
    CHECK(drv_uart_init(&uart) == DRV_UART_OK);
    CHECK(drv_uart_write("a", 1U) == DRV_UART_OK);
    CHECK(drv_uart_write("b", 1U) == DRV_UART_OK);
    set_hal_result(HAL_BUSY);
    HAL_UART_TxCpltCallback(&uart);
    CHECK(drv_uart_write("c", 1U) == DRV_UART_ERR_BUSY);
    set_hal_result(HAL_OK);
    CHECK(drv_uart_write("c", 1U) == DRV_UART_OK);
    CHECK(last_transfer_length == 1U && last_transfer[0] == (uint8_t)'b');
    CHECK(hal_call_count == 3U);
    return EXIT_SUCCESS;
}

static int
ignores_unrelated_completion(void)
{
    UART_HandleTypeDef uart;
    UART_HandleTypeDef unrelated;
    CHECK(drv_uart_init(&uart) == DRV_UART_OK);
    CHECK(drv_uart_write("a", 1U) == DRV_UART_OK);
    HAL_UART_TxCpltCallback(&unrelated);
    CHECK(drv_uart_write("b", 1U) == DRV_UART_OK);
    CHECK(hal_call_count == 1U);
    HAL_UART_TxCpltCallback(&uart);
    CHECK(hal_call_count == 2U);
    CHECK(last_transfer_length == 1U && last_transfer[0] == (uint8_t)'b');
    HAL_UART_TxCpltCallback(&uart);
    CHECK(hal_call_count == 2U);
    return EXIT_SUCCESS;
}

int
main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    if (strcmp(argv[1], "initialization_contract") == 0)
    {
        return initialization_contract();
    }
    if (strcmp(argv[1], "write_preconditions") == 0)
    {
        return write_preconditions();
    }
    if (strcmp(argv[1], "maximum_write") == 0)
    {
        return maximum_write();
    }
    if (strcmp(argv[1], "full_queue_boundary") == 0)
    {
        return full_queue_boundary();
    }
    if (strcmp(argv[1], "initial_hal_errors") == 0)
    {
        return initial_hal_errors();
    }
    if (strcmp(argv[1], "deferred_hal_error") == 0)
    {
        return deferred_hal_error();
    }
    if (strcmp(argv[1], "deferred_hal_busy") == 0)
    {
        return deferred_hal_busy();
    }
    if (strcmp(argv[1], "ignores_unrelated_completion") == 0)
    {
        return ignores_unrelated_completion();
    }
    return EXIT_FAILURE;
}
