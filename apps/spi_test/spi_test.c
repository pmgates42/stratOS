#include "generic.h"
#include "application/app_interface.h"
#include "peripherals/spi.h"

#ifdef EMBEDDED_BUILD
#include "config.h"
#include "debug.h"
#include "peripherals/gpio.h"
#include "utils.h"
#endif

#include "app_test.h"

void APP_test_setup(void)
{
}

void APP_test_teardown(void)
{
}

static boolean APP_spi_test_configure(void)
{
    return TRUE;
}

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

static void test_spi_rejects_chip_select_other_than_zero(void)
{
    TEST_ASSERT_EQUAL(ERR_INVALID, spi_begin(1));
    TEST_ASSERT_EQUAL(ERR_INVALID, spi_end(1));
}

static void test_spi_xfer_outside_transaction_is_rejected(void)
{
    uint8_t byte = 0;

    TEST_ASSERT_EQUAL(ERR_INVALID, spi_xfer(&byte, &byte, 1));
    TEST_ASSERT_EQUAL(ERR_INVALID, spi_end(0));
}

static void test_spi_xfer_accepts_null_tx_and_rx(void)
{
    uint8_t tx[4] = { 0xA5U, 0x5AU, 0xFFU, 0x00U };
    uint8_t rx[4];

    if(!ensure_spi_ready())
    {
        TEST_IGNORE_MESSAGE("spi_init() failed on this platform");
    }

    TEST_ASSERT_EQUAL(ERR_NO_ERR, spi_begin(0));
    TEST_ASSERT_EQUAL(ERR_INVALID, spi_begin(0));
    TEST_ASSERT_EQUAL(ERR_NO_ERR, spi_xfer(tx, rx, sizeof tx));
    TEST_ASSERT_EQUAL(ERR_NO_ERR, spi_xfer(tx, NULL, sizeof tx));
    TEST_ASSERT_EQUAL(ERR_NO_ERR, spi_xfer(NULL, rx, sizeof rx));
    TEST_ASSERT_EQUAL(ERR_NO_ERR, spi_xfer(NULL, NULL, 2));
    TEST_ASSERT_EQUAL(ERR_NO_ERR, spi_xfer(NULL, NULL, 0));
    TEST_ASSERT_EQUAL(ERR_NO_ERR, spi_end(0));
    TEST_ASSERT_EQUAL(ERR_INVALID, spi_end(0));
}

static void test_spi_mosi_to_miso_loopback(void)
{
#ifdef EMBEDDED_BUILD
    uint8_t tx[8] = { 0xA5U, 0x5AU, 0xFFU, 0x00U,
                      0x12U, 0x34U, 0xFEU, 0x01U };
    uint8_t rx[8] = { 0xE1U, 0xE2U, 0xE3U, 0xE4U,
                      0xE5U, 0xE6U, 0xE7U, 0xE8U };
    error_type begin_result;
    error_type xfer_result;
    error_type end_result;

    if(!ensure_spi_ready())
    {
        TEST_IGNORE_MESSAGE("spi_init() failed on this platform");
    }

    begin_result = spi_begin(0);
    if(begin_result != ERR_NO_ERR)
    {
        TEST_ASSERT_EQUAL(ERR_NO_ERR, begin_result);
        return;
    }

    xfer_result = spi_xfer(tx, rx, sizeof tx);
    end_result = spi_end(0);

    TEST_ASSERT_EQUAL(ERR_NO_ERR, xfer_result);
    TEST_ASSERT_EQUAL(ERR_NO_ERR, end_result);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(tx, rx, sizeof tx);
#else
    TEST_IGNORE_MESSAGE("requires physical MOSI-to-MISO loopback on BCM hardware");
#endif
}

static void test_spi_gpio_mosi_to_miso_loopback(void)
{
#ifdef EMBEDDED_BUILD
    uint32_t mosi_pin;
    uint32_t miso_pin;
    boolean mosi_low;
    boolean miso_low;
    boolean mosi_high;
    boolean miso_high;

    if(!ensure_spi_ready())
    {
        TEST_FAIL_MESSAGE("spi_init() failed on this platform");
    }

    TEST_ASSERT_EQUAL(CONFIG_ERR_NONE,
        config_lookup_pin(SPI_MODULE_PIN_ID__MOSI, &mosi_pin));
    TEST_ASSERT_EQUAL(CONFIG_ERR_NONE,
        config_lookup_pin(SPI_MODULE_PIN_ID__MISO, &miso_pin));
    TEST_ASSERT_TRUE(mosi_pin < CFG_INVALID_PIN_NUMBER);
    TEST_ASSERT_TRUE(miso_pin < CFG_INVALID_PIN_NUMBER);
    TEST_ASSERT_NOT_EQUAL(mosi_pin, miso_pin);

    gpio_pin_setas_outp(mosi_pin);
    gpio_pin_setas_inp(miso_pin);

    gpio_clr(mosi_pin);
    delay_us(10U);
    mosi_low = gpio_get(mosi_pin);
    miso_low = gpio_get(miso_pin);

    gpio_set(mosi_pin);
    delay_us(10U);
    mosi_high = gpio_get(mosi_pin);
    miso_high = gpio_get(miso_pin);

    debug_printf("\n[SPI] GPIO loopback: MOSI low=%d, MISO low=%d, "
                 "MOSI high=%d, MISO high=%d",
                 (int)mosi_low, (int)miso_low, (int)mosi_high, (int)miso_high);
    gpio_clr(mosi_pin);

    TEST_ASSERT_EQUAL(FALSE, mosi_low);
    TEST_ASSERT_EQUAL(FALSE, miso_low);
    TEST_ASSERT_EQUAL(TRUE, mosi_high);
    TEST_ASSERT_EQUAL(TRUE, miso_high);
#else
    TEST_IGNORE_MESSAGE("requires physical GPIO loopback on BCM hardware");
#endif
}

static boolean APP_spi_test_run(void)
{
    int unity_result;

    APP_test_begin();
    APP_test_run(test_spi_rejects_chip_select_other_than_zero);
    APP_test_run(test_spi_xfer_outside_transaction_is_rejected);
    APP_test_run(test_spi_xfer_accepts_null_tx_and_rx);
    APP_test_run(test_spi_mosi_to_miso_loopback);
    APP_test_run(test_spi_gpio_mosi_to_miso_loopback);
    unity_result = APP_test_end();
    (void)unity_result;

    return TRUE;
}

boolean APP_sched_configure(void)
{
    return APP_spi_test_configure() && APP_spi_test_run();
}
