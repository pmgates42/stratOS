/**********************************************************
 *
 *  w5500_test.c
 *
 *  DESCRIPTION:
 *      BCM-only Unity hardware test app for the W5500 driver.
 *
 *      APP_sched_configure() runs before boot.c calls spi_init(),
 *      so initialize SPI here before using the real W5500 bus.
 *
 */

#include "generic.h"
#include "application/app_interface.h"
#include "config.h"
#include "peripherals/spi.h"
#include "peripherals/timer.h"
#include "debug.h"
#include "utils.h"

#include "app_test.h"
#include "w5500.h"

static const uint8_t s_test_mac[W5500_MAC_SIZE] = W5500_DEFAULT_MAC;
static w5500_bus_t s_bus;
static w5500_t s_dev;

static boolean ensure_spi_ready(void);
static boolean prepare_hw_dev(w5500_t *dev);
static boolean APP_w5500_test_configure(void);
static boolean APP_w5500_test_run(void);
static void test_version_register_reads_0x04(void);
static void test_init_opens_macraw_socket(void);
static void test_phy_reports_link_when_cable_connected(void);

void APP_test_setup(void)
{
    clr_mem(&s_dev, sizeof s_dev);
    clr_mem(&s_bus, sizeof s_bus);
    s_dev.rst_pin = W5500_PIN_NOT_WIRED;
}

void APP_test_teardown(void)
{
}

static boolean APP_w5500_test_configure(void)
{
    return TRUE;
}

static void test_version_register_reads_0x04(void)
{
    uint8_t version = 0xEEU;

    if(!prepare_hw_dev(&s_dev))
    {
        TEST_FAIL_MESSAGE("SPI not ready");
    }

    TEST_ASSERT_EQUAL(ERR_NO_ERR, w5500_hw_reset(&s_dev));
    TEST_ASSERT_EQUAL(ERR_NO_ERR, w5500_read_version(&s_dev, &version));

    debug_printf("\n[W5500] VERSIONR = 0x%02x (rst pin %d)", version, s_dev.rst_pin);
    if(version != W5500_VERSIONR_VALUE)
    {
        debug_printf("\n[W5500] 0xFF: MISO stuck high (wiring/CS); 0x00: no power or MISO low; other: clock/phase");
    }
    TEST_ASSERT_EQUAL_HEX8(W5500_VERSIONR_VALUE, version);
}

static void test_init_opens_macraw_socket(void)
{
    uint8_t mac[W5500_MAC_SIZE];
    uint8_t status = 0xEEU;
    error_type err;

    if(!prepare_hw_dev(&s_dev))
    {
        TEST_FAIL_MESSAGE("SPI not ready");
    }

    TEST_ASSERT_EQUAL(ERR_NO_ERR, w5500_init(&s_dev, &s_bus, s_test_mac));
    TEST_ASSERT_TRUE(s_dev.initialized);

    clr_mem(mac, sizeof mac);
    err = w5500_read(&s_dev, W5500_BSB_COMMON, W5500_REG_SHAR, mac, W5500_MAC_SIZE);
    TEST_ASSERT_EQUAL(ERR_NO_ERR, err);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(s_test_mac, mac, W5500_MAC_SIZE);

    err = w5500_read8(&s_dev, W5500_BSB_SOCKET_REG(W5500_MACRAW_SOCKET), W5500_SN_SR, &status);
    TEST_ASSERT_EQUAL(ERR_NO_ERR, err);
    debug_printf("\n[W5500] Sn_SR(0) = 0x%02x", status);
    TEST_ASSERT_EQUAL_HEX8(W5500_SN_SR_MACRAW, status);
}

static void test_phy_reports_link_when_cable_connected(void)
{
    boolean up = FALSE;
    error_type err;
    uint64_t start_us;
    uint64_t elapsed_us;
    uint64_t remaining_us;
    const uint64_t timeout_us = 5000000ULL;
    const uint32_t poll_interval_us = 100000U;

    if(!prepare_hw_dev(&s_dev))
    {
        TEST_FAIL_MESSAGE("SPI not ready");
    }

    TEST_ASSERT_EQUAL(ERR_NO_ERR, w5500_init(&s_dev, &s_bus, s_test_mac));

    start_us = timer_get_time_us();
    for(;;)
    {
        elapsed_us = timer_get_time_us() - start_us;
        if(elapsed_us >= timeout_us)
        {
            break;
        }

        err = w5500_link_up(&s_dev, &up);
        TEST_ASSERT_EQUAL(ERR_NO_ERR, err);
        if(up)
        {
            debug_printf("\n[W5500] PHY link UP");
            return;
        }

        elapsed_us = timer_get_time_us() - start_us;
        if(elapsed_us >= timeout_us)
        {
            break;
        }

        remaining_us = timeout_us - elapsed_us;
        delay_us((uint32_t)((remaining_us < poll_interval_us) ? remaining_us : poll_interval_us));
    }

    debug_printf("\n[W5500] PHY link remained DOWN for 5 seconds (no cable/link partner?)");
    TEST_IGNORE_MESSAGE("link remained down for 5 seconds (no cable/link partner)");
}

static boolean APP_w5500_test_run(void)
{
    int unity_result;

    APP_test_begin();
    APP_test_run(test_version_register_reads_0x04);
    APP_test_run(test_init_opens_macraw_socket);
    APP_test_run(test_phy_reports_link_when_cable_connected);
    unity_result = APP_test_end();
    (void)unity_result;

    return TRUE;
}

boolean APP_sched_configure(void)
{
    return APP_w5500_test_configure() && APP_w5500_test_run();
}

/* boot.c runs spi_init() after APP_sched_configure(), so do it here */
static boolean ensure_spi_ready(void)
{
    static boolean attempted;
    static boolean ready;

    if(!attempted)
    {
        attempted = TRUE;
        ready = (spi_init() == ERR_NO_ERR) ? TRUE : FALSE;
    }

    return ready;
}

static boolean prepare_hw_dev(w5500_t *dev)
{
    uint32_t pin;

    if(dev == NULL || !ensure_spi_ready())
    {
        return FALSE;
    }

    clr_mem(dev, sizeof *dev);
    if(w5500_bus_from_spi(&s_bus) != ERR_NO_ERR)
    {
        return FALSE;
    }

    dev->bus = s_bus;
    dev->rst_pin = W5500_PIN_NOT_WIRED;
    if(config_lookup_pin(NET_HW_MODULE_PIN_ID__RST, &pin) == CONFIG_ERR_NONE &&
       pin < CFG_INVALID_PIN_NUMBER)
    {
        dev->rst_pin = pin;
    }

    return TRUE;
}
