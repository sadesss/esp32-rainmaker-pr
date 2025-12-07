#include "uart_bridge.h"

#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "UART_BRIDGE";

#define UART_NUM        UART_NUM_2
#define UART_TX_PIN     17      // TX2 ESP32
#define UART_RX_PIN     16      // RX2 ESP32
#define UART_BUF_SIZE   256

static esp_rmaker_device_t *g_device          = NULL;
static esp_rmaker_param_t  *g_temp_param      = NULL;
static esp_rmaker_param_t  *g_hum_param       = NULL;
static esp_rmaker_param_t  *g_press_param     = NULL;
static esp_rmaker_param_t  *g_ext_temp_param  = NULL;

// Парсим строку вида "DHT_T=23;DHT_H=45;BMP_T=24;BMP_P=1007;"
static void parse_and_update(char *str)
{
    int t_dht = -128, h_dht = -128, t_bmp = -128, p_bmp = -128;

    char *p;

    p = strstr(str, "DHT_T=");
    if (p) t_dht = atoi(p + 6);

    p = strstr(str, "DHT_H=");
    if (p) h_dht = atoi(p + 6);

    p = strstr(str, "BMP_T=");
    if (p) t_bmp = atoi(p + 6);

    p = strstr(str, "BMP_P=");
    if (p) p_bmp = atoi(p + 6);

    ESP_LOGI(TAG, "Parsed: DHT_T=%d, DHT_H=%d, BMP_T=%d, BMP_P=%d",
             t_dht, h_dht, t_bmp, p_bmp);

    if (g_temp_param && t_dht > -120) {
        esp_rmaker_param_update_and_report(g_temp_param, esp_rmaker_float(t_dht));
    }
    if (g_hum_param && h_dht > -120) {
        esp_rmaker_param_update_and_report(g_hum_param, esp_rmaker_float(h_dht));
    }
    if (g_ext_temp_param && t_bmp > -120) {
        esp_rmaker_param_update_and_report(g_ext_temp_param, esp_rmaker_float(t_bmp));
    }
    if (g_press_param && p_bmp > -120) {
        esp_rmaker_param_update_and_report(g_press_param, esp_rmaker_float(p_bmp));
    }
}

static void uart_task(void *arg)
{
    uint8_t data[UART_BUF_SIZE];

    while (1) {
        int len = uart_read_bytes(UART_NUM, data, UART_BUF_SIZE - 1,
                                  100 / portTICK_PERIOD_MS);

        if (len > 0) {
            // лог длины
            ESP_LOGI(TAG, "RX len=%d", len);

            // лог в HEX
            char hex[3 * UART_BUF_SIZE];
            int pos = 0;
            for (int i = 0; i < len; i++) {
                pos += sprintf(&hex[pos], "%02X ", data[i]);
                if (pos >= (int)sizeof(hex) - 4) break;
            }
            hex[pos] = 0;
            ESP_LOGI(TAG, "RX HEX: %s", hex);

            // как строка
            data[len] = 0;
            ESP_LOGI(TAG, "RX STR: '%s'", (char *)data);

            parse_and_update((char *)data);
        }
    }
}


void uart_bridge_init(esp_rmaker_device_t *device,
                      esp_rmaker_param_t *temp_param,
                      esp_rmaker_param_t *hum_param,
                      esp_rmaker_param_t *press_param,
                      esp_rmaker_param_t *ext_temp_param)
{
    g_device          = device;
    g_temp_param      = temp_param;
    g_hum_param       = hum_param;
    g_press_param     = press_param;
    g_ext_temp_param  = ext_temp_param;

    // Настройка UART2 (TX2/RX2)
    uart_config_t cfg = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_param_config(UART_NUM, &cfg);
    uart_set_pin(UART_NUM, UART_TX_PIN, UART_RX_PIN,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(UART_NUM, UART_BUF_SIZE, 0, 0, NULL, 0);

    ESP_LOGI(TAG, "UART2 init OK. Waiting for data from STM32...");

    xTaskCreate(uart_task, "uart_task", 4096, NULL, 5, NULL);
}
