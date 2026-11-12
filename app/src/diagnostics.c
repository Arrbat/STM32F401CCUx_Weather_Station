#include "diagnostics.h"

/* Debugger-visible state is intentionally externally writable. */
/* NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables) */
const uint8_t *volatile g_assert_file;
volatile uint32_t g_assert_line;
volatile uint32_t g_init_error;
volatile uint32_t g_error_phase;
volatile uint32_t g_error_pc;
volatile uint32_t g_log_error;
/* NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables) */

void
diagnostics_set_phase(enum diagnostics_phase phase)
{
    g_error_phase = (uint32_t)phase;
}

uint32_t
diagnostics_error_code_from_phase(void)
{
    switch (g_error_phase)
    {
    case ERROR_PHASE_BOOT:
        return ERROR_CODE_BOOT;
    case ERROR_PHASE_CLOCK:
        return ERROR_CODE_CLOCK;
    case ERROR_PHASE_PERIPHERAL:
        return ERROR_CODE_PERIPHERAL;
    case ERROR_PHASE_APP_INIT:
        if (g_init_error != 0U)
        {
            return g_init_error;
        }

        return ERROR_CODE_UNEXPECTED;
    default:
        return ERROR_CODE_UNEXPECTED;
    }
}

void
diagnostics_record_error(uint32_t interrupt_status, uint32_t return_address)
{
    g_error_pc = return_address;
    if (interrupt_status != 0U)
    {
        g_init_error = ERROR_CODE_ISR;
    }
    else
    {
        g_init_error = diagnostics_error_code_from_phase();
    }
}

void
diagnostics_record_assert(const uint8_t *file, uint32_t line)
{
    g_assert_file = file;
    g_assert_line = line;
}
