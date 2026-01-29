#include "udp_handler.h"

#include "lwip/sockets.h"

#include "esp_log.h"

#ifndef UDP_PORT_TC_IN
#define UDP_PORT_TC_IN 51524
#endif

#ifndef UDP_PORT_TC_RSP
#define UDP_PORT_TC_RSP 51525
#endif

#ifndef UDP_PORT_TM
#define UDP_PORT_TM 51526
#endif

static const char *TAG = "udp_handler";

bool udp_handler_init(int *g_sock_in, int *g_sock_out) {
  *g_sock_in = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
  if (*g_sock_in < 0) {
    ESP_LOGE(TAG, "socket(in) failed");
    return false;
  }

  struct sockaddr_in addr = {0};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(UDP_PORT_TC_IN);

  if (bind(*g_sock_in, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    ESP_LOGE(TAG, "bind(%d) failed", UDP_PORT_TC_IN);
    close(*g_sock_in);
    *g_sock_in = -1;
    return false;
  }

  *g_sock_out = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
  if (*g_sock_out < 0) {
    ESP_LOGE(TAG, "socket(out) failed");
    close(*g_sock_in);
    *g_sock_in = -1;
    return false;
  }

  ESP_LOGI(TAG, "UDP ready: listen :%d, out ports %d/%d", UDP_PORT_TC_IN, UDP_PORT_TC_RSP, UDP_PORT_TM);
  return true;
}
