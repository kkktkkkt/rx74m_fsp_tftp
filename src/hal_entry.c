#include "hal_data.h"
#include "lwip/sys.h"
#include "app_led.h"
#include "app_log.h"
#include "app_net.h"

#define HEARTBEAT_MS    (500U)
#define ALIVE_MS        (1000U)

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

    if (!net_init())
    {
        /* 停止はしない: ループを回してログを出し続け、原因を追えるようにする */
        led_set(LED_RED, true);
    }

    /* ループ内で待たないよう、周期処理は sys_now()（CMT0 1ms）基準で回す */
    uint32_t led_ms   = sys_now();
    uint32_t alive_ms = led_ms;
    uint32_t sec      = 0U;
    while (1)
    {
        net_poll();

        uint32_t now = sys_now();
        if ((now - led_ms) >= HEARTBEAT_MS)
        {
            led_ms += HEARTBEAT_MS;
            led_toggle(LED_BLUE);
        }

        if ((now - alive_ms) >= ALIVE_MS)
        {
            alive_ms += ALIVE_MS;
            sec++;
            log_printf("alive %lu\n", (unsigned long) sec);
        }
    }
}
