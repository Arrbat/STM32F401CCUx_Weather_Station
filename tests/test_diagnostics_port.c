#include "diagnostics.h"
#include "diagnostics_port.h"
#include "stm32f4xx_hal.h"
#include "test_support.h"
#include <string.h>

static CoreDebug_Type core_debug;
CoreDebug_Type *CoreDebug = &core_debug;
static uint32_t mock_tick;
static unsigned int tick_reads;
static unsigned int delay_calls;
static uint32_t last_delay;
static unsigned int disable_calls;
static HAL_StatusTypeDef transmit_result;
static unsigned int transmit_calls;
static uint8_t transmitted[32];
static uint16_t transmitted_length;
static uint32_t transmit_timeout;
static UART_HandleTypeDef *transmit_uart;

void
__disable_irq(void)
{
    disable_calls++;
}

void
mock_bkpt(uint32_t value)
{
    (void)value;
}

HAL_StatusTypeDef
HAL_UART_Transmit(UART_HandleTypeDef *uart, const uint8_t *data,
                  uint16_t length, uint32_t timeout_ms)
{
    transmit_uart = uart;
    transmitted_length = length;
    transmit_timeout = timeout_ms;
    if (length <= sizeof(transmitted))
    {
        memcpy(transmitted, data, length);
    }
    transmit_calls++;
    return transmit_result;
}

uint32_t
HAL_GetTick(void)
{
    tick_reads++;
    return mock_tick++;
}

void
HAL_Delay(uint32_t delay_ms)
{
    delay_calls++;
    last_delay = delay_ms;
}

static void
reset_hal_observations(void)
{
    mock_tick = 0U;
    tick_reads = 0U;
    delay_calls = 0U;
    last_delay = 0U;
    disable_calls = 0U;
    transmit_result = HAL_OK;
    transmit_calls = 0U;
    transmitted_length = 0U;
    transmit_timeout = 0U;
    transmit_uart = NULL;
    memset(transmitted, 0, sizeof(transmitted));
    g_log_error = 0U;
}

static int
warning_success(void)
{
    UART_HandleTypeDef uart = { .gState = HAL_UART_STATE_READY };
    uint8_t message[] = "warning";
    reset_hal_observations();
    g_log_error = 0x55U;
    stm32_diagnostics_write_warning(&uart, message, sizeof(message) - 1U);
    CHECK(transmit_calls == 1U);
    CHECK(transmit_uart == &uart);
    CHECK(transmitted_length == sizeof(message) - 1U);
    CHECK(memcmp(transmitted, message, transmitted_length) == 0);
    CHECK(transmit_timeout == 100U);
    CHECK(g_log_error == 0x55U);
    return EXIT_SUCCESS;
}

static int
warning_not_ready_timeout(void)
{
    UART_HandleTypeDef uart = { .gState = HAL_UART_STATE_BUSY };
    uint8_t message[] = "warning";
    reset_hal_observations();
    stm32_diagnostics_write_warning(&uart, message, sizeof(message) - 1U);
    CHECK(transmit_calls == 0U);
    CHECK(tick_reads == 201U);
    CHECK(g_log_error == (ERROR_CODE_LOG_WARNING | (uint32_t)HAL_ERROR));
    return EXIT_SUCCESS;
}

static int
warning_hal_errors(void)
{
    UART_HandleTypeDef uart = { .gState = HAL_UART_STATE_READY };
    uint8_t message[] = "x";
    static const HAL_StatusTypeDef statuses[]
        = { HAL_ERROR, HAL_BUSY, HAL_TIMEOUT };
    for (size_t i = 0U; i < (sizeof(statuses) / sizeof(statuses[0])); i++)
    {
        reset_hal_observations();
        transmit_result = statuses[i];
        stm32_diagnostics_write_warning(&uart, message, 1U);
        CHECK(transmit_calls == 1U);
        CHECK(g_log_error == (ERROR_CODE_LOG_WARNING | (uint32_t)statuses[i]));
    }
    return EXIT_SUCCESS;
}

static int
delay_and_interrupt_control(void)
{
    reset_hal_observations();
    stm32_diagnostics_delay(NULL, UINT32_MAX);
    CHECK(delay_calls == 1U && last_delay == UINT32_MAX);
    stm32_diagnostics_disable_interrupts();
    CHECK(disable_calls == 1U);
    return EXIT_SUCCESS;
}

int
main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    if (strcmp(argv[1], "warning_success") == 0)
    {
        return warning_success();
    }
    if (strcmp(argv[1], "warning_not_ready_timeout") == 0)
    {
        return warning_not_ready_timeout();
    }
    if (strcmp(argv[1], "warning_hal_errors") == 0)
    {
        return warning_hal_errors();
    }
    if (strcmp(argv[1], "delay_and_interrupt_control") == 0)
    {
        return delay_and_interrupt_control();
    }
    return EXIT_FAILURE;
}
