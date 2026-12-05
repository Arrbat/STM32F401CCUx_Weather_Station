#include "diagnostics.h"
#include "test_support.h"
#include <string.h>

static int
phase_codes(void)
{
    diagnostics_set_phase(ERROR_PHASE_BOOT);
    CHECK(diagnostics_error_code_from_phase() == ERROR_CODE_BOOT);
    diagnostics_set_phase(ERROR_PHASE_CLOCK);
    CHECK(diagnostics_error_code_from_phase() == ERROR_CODE_CLOCK);
    diagnostics_set_phase(ERROR_PHASE_PERIPHERAL);
    CHECK(diagnostics_error_code_from_phase() == ERROR_CODE_PERIPHERAL);
    diagnostics_set_phase(ERROR_PHASE_APP_INIT);
    g_init_error = 0U;
    CHECK(diagnostics_error_code_from_phase() == ERROR_CODE_UNEXPECTED);
    g_init_error = 0x1234U;
    CHECK(diagnostics_error_code_from_phase() == 0x1234U);
    diagnostics_set_phase(ERROR_PHASE_READY);
    CHECK(diagnostics_error_code_from_phase() == ERROR_CODE_UNEXPECTED);
    diagnostics_set_phase(ERROR_PHASE_DEGRADED);
    CHECK(diagnostics_error_code_from_phase() == ERROR_CODE_UNEXPECTED);
    diagnostics_set_phase((enum diagnostics_phase)99);
    CHECK(diagnostics_error_code_from_phase() == ERROR_CODE_UNEXPECTED);
    return EXIT_SUCCESS;
}

static int
error_recording(void)
{
    diagnostics_set_phase(ERROR_PHASE_CLOCK);
    g_init_error = 0U;
    diagnostics_record_error(0U, 0x12345678U);
    CHECK(g_error_pc == 0x12345678U);
    CHECK(g_init_error == ERROR_CODE_CLOCK);

    diagnostics_set_phase(ERROR_PHASE_BOOT);
    diagnostics_record_error(1U, 0U);
    CHECK(g_error_pc == 0U);
    CHECK(g_init_error == ERROR_CODE_ISR);

    diagnostics_set_phase(ERROR_PHASE_APP_INIT);
    g_init_error = 0xA005U;
    diagnostics_record_error(0U, UINT32_MAX);
    CHECK(g_error_pc == UINT32_MAX);
    CHECK(g_init_error == 0xA005U);
    return EXIT_SUCCESS;
}

static int
assertion_recording(void)
{
    static const uint8_t file_name[] = "source.c";
    diagnostics_record_assert(file_name, 0U);
    CHECK(g_assert_file == file_name);
    CHECK(g_assert_line == 0U);
    diagnostics_record_assert(NULL, UINT32_MAX);
    CHECK(g_assert_file == NULL);
    CHECK(g_assert_line == UINT32_MAX);
    return EXIT_SUCCESS;
}

int
main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    if (strcmp(argv[1], "phase_codes") == 0)
    {
        return phase_codes();
    }
    if (strcmp(argv[1], "error_recording") == 0)
    {
        return error_recording();
    }
    if (strcmp(argv[1], "assertion_recording") == 0)
    {
        return assertion_recording();
    }
    return EXIT_FAILURE;
}
