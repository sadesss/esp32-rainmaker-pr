/* Temperature Sensor Example
   Modified to receive data from STM32 via UART2 (GPIO16/17)
*/

#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <nvs_flash.h>

#include <esp_rmaker_core.h>
#include <esp_rmaker_standard_params.h>
#include <esp_rmaker_standard_devices.h>

#include <app_network.h>
#include <app_insights.h>

#include "uart_bridge.h"
#include "app_priv.h"

static const char *TAG = "app_main";

/* ВАЖНО: это имя нужно app_driver.c,
 * поэтому оставляем именно temp_sensor_device */
esp_rmaker_device_t *temp_sensor_device;

void app_main()
{
    /* Инициализация железа (из примера RainMaker) */
    app_driver_init();

    /* Инициализация NVS */
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    /* Инициализация Wi-Fi (обязательно до esp_rmaker_node_init) */
    app_network_init();

    /* Инициализация RainMaker */
    esp_rmaker_config_t rainmaker_cfg = {
        .enable_time_sync = false,
    };
    esp_rmaker_node_t *node = esp_rmaker_node_init(
        &rainmaker_cfg,
        "ESP Weather Station",   // имя узла
        "Weather Sensor"         // тип узла
    );
    if (!node) {
        ESP_LOGE(TAG, "Could not initialise node. Aborting!");
        vTaskDelay(5000 / portTICK_PERIOD_MS);
        abort();
    }

    /* --------- СОЗДАЁМ УСТРОЙСТВО --------- */

    temp_sensor_device = esp_rmaker_device_create(
        "Weather Station",          // имя устройства (как в приложении)
        "esp.device.env-sensor",    // тип устройства (произвольная строка)
        NULL                        // priv_data не используем
    );
    if (!temp_sensor_device) {
        ESP_LOGE(TAG, "Could not create Weather Station device");
        vTaskDelay(5000 / portTICK_PERIOD_MS);
        abort();
    }

    /* --------- СОЗДАЁМ ПАРАМЕТРЫ --------- */

    // Температура в комнате (DHT11)
    esp_rmaker_param_t *room_temp_param =
        esp_rmaker_param_create("Room Temperature",
                                "esp.param.temperature",
                                esp_rmaker_float(25.0),
                                PROP_FLAG_READ | PROP_FLAG_TIME_SERIES);
    esp_rmaker_device_add_param(temp_sensor_device, room_temp_param);

    // Влажность (DHT11)
    esp_rmaker_param_t *humidity_param =
        esp_rmaker_param_create("Humidity",
                                "esp.param.humidity",
                                esp_rmaker_float(40.0),
                                PROP_FLAG_READ | PROP_FLAG_TIME_SERIES);
    esp_rmaker_device_add_param(temp_sensor_device, humidity_param);

    // Температура с BMP280
    esp_rmaker_param_t *outdoor_temp_param =
        esp_rmaker_param_create("Outdoor Temperature",
                                "esp.param.temperature",
                                esp_rmaker_float(24.0),
                                PROP_FLAG_READ | PROP_FLAG_TIME_SERIES);
    esp_rmaker_device_add_param(temp_sensor_device, outdoor_temp_param);

    // Давление с BMP280
    esp_rmaker_param_t *pressure_param =
        esp_rmaker_param_create("Pressure",
                                "esp.param.pressure",
                                esp_rmaker_float(1013.0),
                                PROP_FLAG_READ | PROP_FLAG_TIME_SERIES);
    esp_rmaker_device_add_param(temp_sensor_device, pressure_param);

    // Основной параметр — комнатная температура
    esp_rmaker_device_assign_primary_param(temp_sensor_device, room_temp_param);

    // Добавляем девайс к ноде
    esp_rmaker_node_add_device(node, temp_sensor_device);

    /* --------- ИНИЦИАЛИЗАЦИЯ UART-МОСТА --------- */
    // STM32 шлёт строки вида: DHT_T=23;DHT_H=45;BMP_T=24;BMP_P=1007;
    uart_bridge_init(
        temp_sensor_device,
        room_temp_param,      // температура DHT
        humidity_param,       // влажность DHT
        pressure_param,       // давление BMP
        outdoor_temp_param    // температура BMP
    );

    /* OTA как в примере */
    esp_rmaker_ota_enable_default();

    /* Insights как в примере (если включено в menuconfig) */
    app_insights_enable();

    /* Запуск RainMaker-агента */
    esp_rmaker_start();

    /* Старт Wi-Fi (provisioning или подключение) */
    err = app_network_start(POP_TYPE_RANDOM);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Could not start Wifi. Aborting!");
        vTaskDelay(5000 / portTICK_PERIOD_MS);
        abort();
    }
}
