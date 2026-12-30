#include "generic.h"
#include "app_test.h"

#ifdef EMBEDDED_BUILD
#include "peripherals/timer.h"
#include "uart.h"

#define APP_TEST_PROMPT_INTERVAL_US 1000000ULL

static boolean s_test_started;
#endif

void APP_test_platform_startup(void)
{
#ifdef EMBEDDED_BUILD
    uint64_t last_prompt_us;
    uint64_t now_us;
    uint8_t start_command;

    if(s_test_started)
    {
        return;
    }

    last_prompt_us = timer_get_time_us();
    uart_send_string("\n[APP_TEST] Waiting for Enter in PuTTY to start tests.\n");

    for(;;)
    {
        if(uart_is_rx_ready())
        {
            start_command = uart_recv();
            if((start_command == '\r') || (start_command == '\n'))
            {
                break;
            }

            uart_send_string("\n[APP_TEST] Input received; press Enter to start tests.\n");
        }

        now_us = timer_get_time_us();
        if((now_us - last_prompt_us) >= APP_TEST_PROMPT_INTERVAL_US)
        {
            uart_send_string("\n[APP_TEST] Waiting for Enter in PuTTY to start tests.\n");
            last_prompt_us = now_us;
        }
    }

    s_test_started = TRUE;
    uart_send_string("\n[APP_TEST] Enter received; starting tests.\n");
#endif
}

void setUp(void)
{
    APP_test_setup();
}

void tearDown(void)
{
    APP_test_teardown();
}
