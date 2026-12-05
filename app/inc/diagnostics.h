#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include <stdint.h>

enum diagnostics_error_code
{
    ERROR_CODE_BOOT = 0xE001U,
    ERROR_CODE_CLOCK = 0xE101U,
    ERROR_CODE_PERIPHERAL = 0xE201U,
    ERROR_CODE_UNEXPECTED = 0xE2FFU,
    ERROR_CODE_ISR = 0xE3FFU,
    ERROR_CODE_APP_BASE = 0xA000U,
    ERROR_CODE_APP_STATUS_MASK = 0xFFU,
    ERROR_CODE_LOG_WARNING = 0xA100U,
    ERROR_CODE_APP_DEGRADED = 0xA1FFU,
};

enum diagnostics_phase
{
    ERROR_PHASE_BOOT = 0U,
    ERROR_PHASE_CLOCK = 1U,
    ERROR_PHASE_PERIPHERAL = 2U,
    ERROR_PHASE_APP_INIT = 3U,
    ERROR_PHASE_READY = 4U,
    ERROR_PHASE_DEGRADED = 5U,
};

extern const uint8_t *volatile g_assert_file;
extern volatile uint32_t g_assert_line;
extern volatile uint32_t g_init_error;
extern volatile uint32_t g_error_phase;
extern volatile uint32_t g_error_pc;
extern volatile uint32_t g_log_error;

void diagnostics_set_phase(enum diagnostics_phase phase);
uint32_t diagnostics_error_code_from_phase(void);
void diagnostics_record_error(uint32_t interrupt_status,
                              uint32_t return_address);
void diagnostics_record_assert(const uint8_t *file, uint32_t line);

#endif /* DIAGNOSTICS_H */
