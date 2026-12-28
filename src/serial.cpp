#include "serial.h"
#include "bsp.h"
#include "nrf_delay.h"
#include "nrf_gpio.h"
#include <whad.h>

uint8_t tmp_buf[64];

SerialComm* SerialComm::instance = NULL;

/*
 * Opening and closing the serial port at 1200 baud restarts the dongle into its
 * bootloader, so that it can be updated without a reset button.
 *
 * - The bootloader from Adafruit looks for a value in GPREGRET.
 * - The one Nordic ships on the PCA10059 starts after a pin reset. The board
 *   connects P0.19 to the reset pin for this, Nordic's own DFU trigger library
 *   uses it as well. Some builds of the bootloader also accept a value in
 *   GPREGRET.
 */
#define BOOTLOADER_TOUCH_BAUDRATE   1200
#define BOOTLOADER_ADAFRUIT_ADDRESS 0xF4000
#define BOOTLOADER_ADAFRUIT_UF2     0x57
#define BOOTLOADER_NORDIC_DFU       0xB1
#define BOOTLOADER_NORDIC_RESET_PIN NRF_GPIO_PIN_MAP(0, 19)

static void prepareBootloader() {
	const uint8_t *rate = m_app_cdc_acm.specific.p_data->ctx.line_coding.dwDTERate;

	if (uint32_decode(rate) != BOOTLOADER_TOUCH_BAUDRATE) {
		return;
	}

	if (NRF_UICR->NRFFW[0] == BOOTLOADER_ADAFRUIT_ADDRESS) {
		NRF_POWER->GPREGRET = BOOTLOADER_ADAFRUIT_UF2;
	} else {
		NRF_POWER->GPREGRET = BOOTLOADER_NORDIC_DFU;
#ifdef BOARD_PCA10059
		nrf_gpio_cfg_output(BOOTLOADER_NORDIC_RESET_PIN);
		nrf_gpio_pin_clear(BOOTLOADER_NORDIC_RESET_PIN);
		nrf_delay_ms(20);
#endif
	}
}

void SerialComm::cdcAcmHandler(app_usbd_class_inst_t const * p_inst, app_usbd_cdc_acm_user_event_t event) {

	switch (event)
	{
		case APP_USBD_CDC_ACM_USER_EVT_PORT_OPEN:
		{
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
			prepareBootloader();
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
