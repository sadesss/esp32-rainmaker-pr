#ifndef UART_BRIDGE_H
#define UART_BRIDGE_H

#include "esp_rmaker_core.h"
#include "esp_rmaker_standard_params.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Инициализация UART2 и задачи чтения данных от STM32.
 *
 * @param device          Устройство RainMaker.
 * @param temp_param      Параметр температуры (DHT).
 * @param hum_param       Параметр влажности (DHT).
 * @param press_param     Параметр давления (BMP).
 * @param ext_temp_param  Параметр второй температуры (BMP).
 */
void uart_bridge_init(esp_rmaker_device_t *device,
                      esp_rmaker_param_t *temp_param,
                      esp_rmaker_param_t *hum_param,
                      esp_rmaker_param_t *press_param,
                      esp_rmaker_param_t *ext_temp_param);

#ifdef __cplusplus
}
#endif

#endif // UART_BRIDGE_H
