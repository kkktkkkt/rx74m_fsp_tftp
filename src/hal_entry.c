#include "hal_data.h"
#include "app_led.h"
#include "app_log.h"

void hal_entry (void)
{
    if (FSP_SUCCESS != log_init())
    {
        led_set(LED_RED, true);
        while (1)
        {
            ;
        }
    }

    log_printf("\nrx74m_fsp_tftp build " __DATE__ " " __TIME__ " FSP %s\n", FSP_VERSION_STRING);
    log_printf("boot ok\n");

    uint32_t sec = 0U;
    while (1)
    {
        for (uint32_t i = 0U; i < 2U; i++)
        {
            led_toggle(LED_BLUE);
            R_BSP_SoftwareDelay(500U, BSP_DELAY_UNITS_MILLISECONDS);
        }

        sec++;
        log_printf("alive %lu\n", (unsigned long) sec);
    }
}
