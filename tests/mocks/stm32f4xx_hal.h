#ifndef TEST_STM32F4XX_HAL_H
#define TEST_STM32F4XX_HAL_H

#include <stdint.h>

typedef enum
{
    HAL_OK = 0,
    HAL_ERROR,
    HAL_BUSY,
    HAL_TIMEOUT,
} HAL_StatusTypeDef;

typedef enum
{
    HAL_UART_STATE_READY = 0x20U,
    HAL_UART_STATE_BUSY,
} HAL_UART_StateTypeDef;

typedef struct
{
    HAL_UART_StateTypeDef gState;
} UART_HandleTypeDef;

typedef struct
{
    uint32_t DHCSR;
} CoreDebug_Type;

extern CoreDebug_Type *CoreDebug;

#define CoreDebug_DHCSR_C_DEBUGEN_Msk 1U

uint32_t __get_PRIMASK(void);
void __disable_irq(void);
void __enable_irq(void);
void mock_bkpt(uint32_t value);

#define __BKPT(value) mock_bkpt(value)

HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef *uart,
                                       const uint8_t *data, uint16_t length);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *uart,
                                    const uint8_t *data, uint16_t length,
                                    uint32_t timeout_ms);
uint32_t HAL_GetTick(void);
void HAL_Delay(uint32_t delay_ms);

#endif
