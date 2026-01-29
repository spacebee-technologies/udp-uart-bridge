#include "uart.h"

#include "esp_err.h"
#include "esp_log.h"

#define UART_RX_BUF_SIZE 2048
#define UART_TX_BUF_SIZE 2048

static const char *TAG = "uart_handler";

#ifndef UART_BAUD
#define UART_BAUD 460800
#endif

#ifndef UART_PORT
#define UART_PORT UART_NUM_2
#endif

#ifndef UART_TX_PIN
#define UART_TX_PIN 17
#endif

#ifndef UART_RX_PIN
#define UART_RX_PIN 16
#endif

void uart_init_bridge(void) {
  uart_config_t cfg = {
    .baud_rate = UART_BAUD,
    .data_bits = UART_DATA_8_BITS,
    .parity    = UART_PARITY_DISABLE,
    .stop_bits = UART_STOP_BITS_1,
    .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    .source_clk = UART_SCLK_APB,
  };

  ESP_ERROR_CHECK(uart_driver_install(UART_PORT, UART_RX_BUF_SIZE, UART_TX_BUF_SIZE, 0, NULL, 0));
  ESP_ERROR_CHECK(uart_param_config(UART_PORT, &cfg));
  ESP_ERROR_CHECK(uart_set_pin(UART_PORT, UART_TX_PIN, UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

  ESP_LOGI(TAG, "UART ready: port=%d baud=%d tx=%d rx=%d",
           (int)UART_PORT, UART_BAUD, UART_TX_PIN, UART_RX_PIN);
}
