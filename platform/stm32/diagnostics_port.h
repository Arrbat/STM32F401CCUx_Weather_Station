#ifndef DIAGNOSTICS_PORT_H
#define DIAGNOSTICS_PORT_H

#include <stddef.h>
#include <stdint.h>

void stm32_diagnostics_write_warning(void *context, uint8_t *message,
                                     size_t length);
void stm32_diagnostics_delay(void *context, uint32_t delay_ms);
void stm32_diagnostics_disable_interrupts(void);
_Noreturn void stm32_diagnostics_halt(void);

#endif /* DIAGNOSTICS_PORT_H */
