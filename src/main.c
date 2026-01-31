#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "nvs_flash.h"

#include "lwip/inet.h"
#include "lwip/netdb.h"

#include "uart.h"
#include "udp_handler.h"
#include "cobs.h"
#include "codec.h"
#include "wifi.h"

// Max payload for your "UDP datagram payload"
#define MAX_DGRAM    1024
#define RX_ENC_CAP   (MAX_DGRAM + 64)
#define RX_DEC_CAP   (MAX_DGRAM + 32)
#define TX_ENC_CAP   (MAX_DGRAM + 64)

// Channels
enum {
  CHAN_TC_IN  = 0,
  CHAN_TC_RSP = 1,
  CHAN_TM_OUT = 2,
};

static const char *TAG = "udp_uart_bridge";

// "last-sender wins"
static struct sockaddr_in g_last_sender;
static volatile bool g_have_sender = false;

// UDP sockets
static int g_sock_in = -1;
static int g_sock_out = -1;

// UART RX: read bytes, split by 0x00, COBS decode, CRC check, route to UDP
static void uart_rx_task(void *arg) {
  (void)arg;
  uint8_t uart_buf[256];
  uint8_t rx_enc[RX_ENC_CAP];
  size_t rx_enc_len = 0;

  uint8_t rx_dec[RX_DEC_CAP];

  while (1) {
    int n = uart_read_bytes(UART_PORT, uart_buf, sizeof(uart_buf), pdMS_TO_TICKS(50));
    if (n <= 0) continue;

    for (int i = 0; i < n; i++) {
      uint8_t b = uart_buf[i];

      if (b == 0x00) {
        if (rx_enc_len == 0) continue;

        size_t dec_len = cobs_decode(rx_enc, rx_enc_len, rx_dec, sizeof(rx_dec));
        if (dec_len == 0) {
          rx_enc_len = 0;
          continue;
        }

        uint8_t chan;
        const uint8_t *payload;
        size_t plen;
        if (!parse_decoded_frame(rx_dec, dec_len, &chan, &payload, &plen)) {
          rx_enc_len = 0;
          continue;
        }

        // Need a destination to send to
        if (!g_have_sender) {
          // No "owner" yet -> drop (or you could buffer, but keep it UDP-like)
          rx_enc_len = 0;
          continue;
        }

        // Build destination: last sender IP, fixed ports by channel
        struct sockaddr_in dst = g_last_sender;
        if (chan == CHAN_TC_RSP) dst.sin_port = htons(UDP_PORT_TC_RSP);
        else if (chan == CHAN_TM_OUT) dst.sin_port = htons(UDP_PORT_TM);
        else {
          rx_enc_len = 0;
          continue;
        }

        (void)sendto(g_sock_out, payload, plen, 0, (struct sockaddr *)&dst, sizeof(dst));

        rx_enc_len = 0;
        continue;
      }

      if (rx_enc_len < sizeof(rx_enc)) {
        rx_enc[rx_enc_len++] = b;
      } else {
        // Oversize block, drop until delimiter
        rx_enc_len = 0;
      }
    }
  }
}

// UDP RX (TC_IN): receive UDP datagrams and push to UART as channel 0 frames
static void udp_rx_task(void *arg) {
  (void)arg;

  uint8_t udp_buf[MAX_DGRAM];
  uint8_t scratch_dec[RX_DEC_CAP];
  uint8_t tx_enc[TX_ENC_CAP];

  while (true) {
    struct sockaddr_in src = {0};
    socklen_t slen = sizeof(src);
    int n = recvfrom(g_sock_in, udp_buf, sizeof(udp_buf), 0, (struct sockaddr *)&src, &slen);
    if (n <= 0) continue;

    ESP_LOGI(TAG, "UDP RX: %d bytes from %s:%u", n, inet_ntoa(src.sin_addr), ntohs(src.sin_port));

    // Record last sender
    g_last_sender = src;
    g_have_sender = true;

    size_t enc_len = build_encoded_frame(CHAN_TC_IN, udp_buf, (size_t)n,
                                         tx_enc, sizeof(tx_enc),
                                         scratch_dec, sizeof(scratch_dec));
    if (enc_len == 0) {
      ESP_LOGW(TAG, "UDP RX: build_encoded_frame failed");
      continue;
    }

    ESP_LOGI(TAG, "UDP RX: encoded %zu bytes for UART", enc_len);

    // Write to UART (best-effort)
    int bytes_written = uart_write_bytes(UART_PORT, (const char *)tx_enc, (size_t)enc_len);
    ESP_LOGI(TAG, "UDP RX: wrote %d bytes to UART", bytes_written);
  }
}

void app_main(void) {
  ESP_ERROR_CHECK(nvs_flash_init());  // Wi-Fi driver uses NVS

  wifi_init_sta();

  uart_init_bridge();
  if (!udp_handler_init(&g_sock_in, &g_sock_out)) {
    ESP_LOGE(TAG, "UDP init failed");
    return;
  }

  xTaskCreate(uart_rx_task, "uart_rx", 4096, NULL, 10, NULL);
  xTaskCreate(udp_rx_task,  "udp_rx",  8192, NULL, 10, NULL);

  ESP_LOGI(TAG, "Bridge running. last-sender wins on UDP:%d", UDP_PORT_TC_IN);
}
