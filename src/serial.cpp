#include "serial.h"
#include "bsp.h"
#include <whad.h>
#include "nrf_power.h"
#include "nrf_gpio.h"

uint8_t tmp_buf[64];

SerialComm* SerialComm::instance = NULL;

/*
 * Magic values used by the Nordic Secure DFU bootloader to decide, on reset,
 * whether it must stay in DFU mode. These mirror BOOTLOADER_DFU_GPREGRET and
 * BOOTLOADER_DFU_START from the nRF5 SDK (components/libraries/bootloader/
 * nrf_bootloader_info.h); they are repeated here so the application does not
 * need to pull in the bootloader include tree.
 */
#define DFU_GPREGRET_MASK       (0xF8)
#define DFU_GPREGRET_MAGIC      (0xB0)
#define DFU_START_BIT_MASK      (0x01)
#define DFU_START_MAGIC_MASK    (DFU_GPREGRET_MASK | DFU_START_BIT_MASK)
#define DFU_START_MAGIC         (DFU_GPREGRET_MAGIC | DFU_START_BIT_MASK)

/*
 * Detect a "touch 1200" request: the host opens the CDC port at 1200 bps.
 * This is the established way to ask an application to reboot into its
 * bootloader without a physical button.
 */
static bool isDfuTouchRequested(void)
{
    /*
     * Read the line coding the host configured in SET_LINE_CODING. The SDK
     * stores it in the class context (app_usbd_cdc_acm_ctx_t::line_coding),
     * not in the request buffer, so read it from there.
     */
    app_usbd_cdc_line_coding_t const *pLine = &m_app_cdc_acm.specific.p_data->ctx.line_coding;

    /* dwDTERate is stored little-endian as a 4-byte array. */
    uint32_t baudRate = (uint32_t)pLine->dwDTERate[0] |
                        ((uint32_t)pLine->dwDTERate[1] << 8) |
                        ((uint32_t)pLine->dwDTERate[2] << 16) |
                        ((uint32_t)pLine->dwDTERate[3] << 24);

    return (baudRate == 1200);
}

/*
 * Arm the Nordic Secure DFU bootloader and reset the device.
 *
 * Two mechanisms are used together, because we cannot know how the factory
 * bootloader on a clone dongle was configured:
 *
 *  1. GPREGRET magic (BOOTLOADER_DFU_START) for bootloaders built with
 *     NRF_BL_DFU_ENTER_METHOD_GPREGRET.
 *  2. Pin reset via the GPIO wired to the RESET pin (P0.19 on PCA10059). This
 *     is the mechanism the nRF5 SDK DFU Trigger Library uses, and it is what
 *     nRF Connect Programmer relies on.
 *
 * Either one makes the dongle stay in DFU mode without a physical button.
 */
static void enterBootloader(void)
{
    /* Stop the radio before we leave the application. */
    Radio::instance->disable();

    /* Arm the GPREGRET magic used by GPREGRET-based bootloaders. */
    nrf_power_gpregret_set(
        (nrf_power_gpregret_get() & ~DFU_START_MAGIC_MASK) | DFU_START_MAGIC);

    /*
     * Pull the self-pinreset GPIO low. On PCA10059 this pin is wired to the
     * RESET line, so the core resets immediately and the bootloader sees a
     * pin reset, which puts it into DFU mode.
     */
    nrf_gpio_cfg_output(BSP_SELF_PINRESET_PIN);
    nrf_gpio_pin_clear(BSP_SELF_PINRESET_PIN);

    /* Give the reset a moment to happen, then reset explicitly as fallback. */
    for (volatile uint32_t i = 0; i < 1000000; i++) {}

    NVIC_SystemReset();

    /* Not reached. */
    while (true) {}
}

void SerialComm::cdcAcmHandler(app_usbd_class_inst_t const * p_inst, app_usbd_cdc_acm_user_event_t event) {

	switch (event)
	{
		case APP_USBD_CDC_ACM_USER_EVT_PORT_OPEN:
		{
            /* Remember that the host has the port open; the DFU touch check
             * runs from process() because the line coding arrives later. */
            SerialComm::instance->portOpen = true;

            /*
                Start a read operation, if it succeeds then we will catch data in the
                APP_USBD_CDC_ACM_USER_EVT_RX_DONE event.

                We read at most (RX_BUFFER_SIZE - instance->rxState.index) bytes in
                order to avoid an overflow :)
            */
            ret_code_t ret = app_usbd_cdc_acm_read_any(
                &m_app_cdc_acm,
                instance->rxBuffer,
                RX_BUFFER_SIZE
            );

			UNUSED_VARIABLE(ret);
		}
  	    break;

		case APP_USBD_CDC_ACM_USER_EVT_PORT_CLOSE:
			SerialComm::instance->portOpen = false;
			NVIC_SystemReset();
			break;

		case APP_USBD_CDC_ACM_USER_EVT_TX_DONE:
            ret_code_t ret;
			//SerialComm::instance->txState.done = true;
            //Core::instance->getLedModule()->off(LED2);
            SerialComm::instance->txInProgress = false;
            whad_transport_data_sent();

            /* Fetch up to RX_BUFFER_SIZE bytes from the internal buffer */
            ret = app_usbd_cdc_acm_read_any(
                &m_app_cdc_acm,
                instance->rxBuffer,
                RX_BUFFER_SIZE
            );
			UNUSED_VARIABLE(ret);

			break;

		case APP_USBD_CDC_ACM_USER_EVT_RX_DONE:
		{
            int size;
			ret_code_t ret;

            /* Exit if read operation did not read anything. */
            size = app_usbd_cdc_acm_rx_size(&m_app_cdc_acm);
            if (size > 0)
            {
                /* Forward read data to WHAD library. */
                whad_transport_data_received(instance->rxBuffer, size);
            }

            /* Send pending data, if any. */
            if (!SerialComm::instance->txInProgress)
            {
                whad_transport_send_pending();
            }

            if (!SerialComm::instance->txInProgress)
            {
                ret = app_usbd_cdc_acm_read_any(
                    &m_app_cdc_acm,
                    instance->rxBuffer,
                    RX_BUFFER_SIZE
                );
            }

            UNUSED_VARIABLE(ret);
        }
        break;


        default:
            break;
    }
}

void  SerialComm::usbdHandler(app_usbd_event_type_t event)
{
	switch (event)
	{
		case APP_USBD_EVT_DRV_SUSPEND:
			break;
		case APP_USBD_EVT_DRV_RESUME:
			break;
		case APP_USBD_EVT_STARTED:
			break;
		case APP_USBD_EVT_STOPPED:
			app_usbd_disable();
			break;
		case APP_USBD_EVT_POWER_DETECTED:
			if (!nrf_drv_usbd_is_enabled())
			{
				app_usbd_enable();
			}
			break;
		case APP_USBD_EVT_POWER_REMOVED:
			app_usbd_stop();
			break;
		case APP_USBD_EVT_POWER_READY:
			app_usbd_start();
			break;
		default:
			break;
	}
}


SerialComm::SerialComm(void) {
    instance = this;
    this->rxState.index = 0;
    this->rxState.decoding = false;
    this->rxState.last_received_byte = 0x00;
    this->txState.size = 0;
    this->txState.waiting = false;
    this->txState.done = true;
    this->currentByte = 0x00;
    this->txInProgress = false;
    this->portOpen = false;
    this->init();
}

void SerialComm::init() {

	ret_code_t ret;

    /* Configure USBD event handler. */
	static app_usbd_config_t usbdConfig;
    usbdConfig.ev_state_proc = SerialComm::usbdHandler;
	
    ret = nrf_drv_clock_init();
	APP_ERROR_CHECK(ret);

	nrf_drv_clock_lfclk_request(NULL);

	while(!nrf_drv_clock_lfclk_is_running());

	ret = app_timer_init();
	APP_ERROR_CHECK(ret);

	app_usbd_serial_num_generate();

	ret = app_usbd_init(&usbdConfig);
	APP_ERROR_CHECK(ret);

	app_usbd_class_inst_t const * classCdcAcm = app_usbd_cdc_acm_class_inst_get(&m_app_cdc_acm);
	ret = app_usbd_class_append(classCdcAcm);
	APP_ERROR_CHECK(ret);
	if (USBD_POWER_DETECTION)
	{
		ret = app_usbd_power_events_enable();
		APP_ERROR_CHECK(ret);
	}
	else
	{
		app_usbd_enable();
		app_usbd_start();
	}
}

bool SerialComm::send(uint8_t *buffer, size_t size) {
    ret_code_t ret;

    do
    {
        ret = app_usbd_cdc_acm_write(&m_app_cdc_acm, buffer, size);
    } while (ret != NRF_SUCCESS);

    this->txInProgress = true;
    return true;
}

void SerialComm::process() {
    ret_code_t ret;

    /*
     * Touchless DFU entry.
     *
     * The host signals "reboot into the bootloader" by opening the serial port
     * at 1200 baud. The CDC line coding is only available once the host has
     * issued SET_LINE_CODING, which happens after PORT_OPEN, so the check has
     * to run from the main loop instead of the open event.
     */
    if (this->portOpen && isDfuTouchRequested())
    {
        enterBootloader();
    }

    /* Read awaiting data. */
    if (!this->txInProgress)
    {
        ret = app_usbd_cdc_acm_read_any(
            &m_app_cdc_acm,
            instance->rxBuffer,
            RX_BUFFER_SIZE
        );
    }

    whad_transport_send_pending();

    /*  Process events. */
    app_usbd_event_queue_process();
		UNUSED_VARIABLE(ret);
}
