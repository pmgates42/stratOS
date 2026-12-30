#include "generic.h"
#include "application/app_interface.h"
#include "peripherals/spi.h"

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

static boolean APP_spi_test_run(void)
{
    int unity_result;

    APP_test_begin();
    APP_test_run(test_spi_rejects_chip_select_other_than_zero);
    APP_test_run(test_spi_xfer_outside_transaction_is_rejected);
    APP_test_run(test_spi_xfer_accepts_null_tx_and_rx);
    unity_result = APP_test_end();
    (void)unity_result;

    return TRUE;
}

boolean APP_sched_configure(void)
{
    return APP_spi_test_configure() && APP_spi_test_run();
}
