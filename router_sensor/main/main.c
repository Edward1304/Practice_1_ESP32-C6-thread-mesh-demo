#include "esp_openthread.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "openthread/coap.h"
#include "openthread/thread.h"
#include "cJSON.h"
#include "esp_random.h"

static const char *TAG = "ROUTER_SENSOR";

void sensor_data_task(void *pvParameters)
{
    otInstance *instance = esp_openthread_get_instance();
    
    // Esperar a que se conecte a la red
    while (otThreadGetDeviceRole(instance) == OT_DEVICE_ROLE_DISABLED ||
           otThreadGetDeviceRole(instance) == OT_DEVICE_ROLE_DETACHED) {
        ESP_LOGI(TAG, "Esperando conexión a red Thread...");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    
    ESP_LOGI(TAG, "Dispositivo conectado a la red Thread como %s", 
             otThreadDeviceRoleToString(otThreadGetDeviceRole(instance)));
    
    while (1) {
        // Generar datos simulados del sensor
        float temperature = 20.0 + (esp_random() % 200) / 10.0; // 20-40°C
        int humidity = 30 + (esp_random() % 50); // 30-80%
        int battery_level = 60 + (esp_random() % 40); // 60-100%
        bool led_status = (esp_random() % 2) == 1;
        
        ESP_LOGI(TAG, "Datos del sensor: T=%.1f°C, H=%d%%, BAT=%d%%, LED=%s", 
                 temperature, humidity, battery_level, led_status ? "ON" : "OFF");
        
        // Crear JSON con datos
        cJSON *json = cJSON_CreateObject();
        cJSON_AddStringToObject(json, "device_id", "router_sensor");
        cJSON_AddNumberToObject(json, "temperature", temperature);
        cJSON_AddNumberToObject(json, "humidity", humidity);
        cJSON_AddNumberToObject(json, "battery_level", battery_level);
        cJSON_AddBoolToObject(json, "led_status", led_status);
        cJSON_AddNumberToObject(json, "timestamp", esp_timer_get_time() / 1000000);
        
        char *json_string = cJSON_Print(json);
        
        // Enviar datos por CoAP al Border Router
        otMessage *message = otCoapNewMessage(instance, NULL);
        if (message) {
            otCoapMessageInit(message, OT_COAP_TYPE_CONFIRMABLE, OT_COAP_CODE_POST);
            otCoapMessageGenerateToken(message, 2);
            otCoapMessageAppendUriPathOptions(message, "sensor_data");
            otMessageAppend(message, json_string, strlen(json_string));
            
            // Dirección del Border Router (Leader)
            otIp6Address leaderAddr;
            otError addrError = otThreadGetLeaderRloc(instance, &leaderAddr);
            
            if (addrError == OT_ERROR_NONE) {
                otMessageInfo messageInfo = {0};
                messageInfo.mPeerAddr = leaderAddr;
                messageInfo.mPeerPort = OT_DEFAULT_COAP_PORT;
                
                otError error = otCoapSendRequest(instance, message, &messageInfo, NULL, NULL);
                if (error == OT_ERROR_NONE) {
                    ESP_LOGI(TAG, "Datos enviados al Border Router");
                } else {
                    ESP_LOGE(TAG, "Error enviando datos: %s", otThreadErrorToString(error));
                    otMessageFree(message);
                }
            } else {
                ESP_LOGE(TAG, "No se pudo obtener dirección del Leader");
                otMessageFree(message);
            }
        } else {
            ESP_LOGE(TAG, "No se pudo crear mensaje CoAP");
        }
        
        free(json_string);
        cJSON_Delete(json);
        
        vTaskDelay(pdMS_TO_TICKS(10000)); // Enviar cada 10 segundos
    }
}

void network_status_task(void *pvParameters)
{
    while (1) {
        otInstance *instance = esp_openthread_get_instance();
        otDeviceRole role = otThreadGetDeviceRole(instance);
        
        ESP_LOGI(TAG, "=== Estado del Router ===");
        ESP_LOGI(TAG, "Rol: %s", otThreadDeviceRoleToString(role));
        ESP_LOGI(TAG, "Canal: %d", otLinkGetChannel(instance));
        ESP_LOGI(TAG, "PAN ID: 0x%04x", otLinkGetPanId(instance));
        
        if (role != OT_DEVICE_ROLE_DISABLED && role != OT_DEVICE_ROLE_DETACHED) {
            uint16_t rloc16 = otThreadGetRloc16(instance);
            ESP_LOGI(TAG, "RLOC16: 0x%04x", rloc16);
            
            // Información del padre (si existe)
            otRouterInfo parentInfo;
            if (otThreadGetParentInfo(instance, &parentInfo) == OT_ERROR_NONE) {
                ESP_LOGI(TAG, "Padre RLOC16: 0x%04x", parentInfo.mRloc16);
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(30000)); // Cada 30 segundos
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== ESP32-C6 Router con Sensor Iniciando ===");
    
    // Inicializar NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // Configurar OpenThread
    esp_openthread_platform_config_t config = {
        .radio_config = ESP_OPENTHREAD_DEFAULT_RADIO_CONFIG(),
        .host_config = ESP_OPENTHREAD_DEFAULT_HOST_CONFIG(),
        .port_config = ESP_OPENTHREAD_DEFAULT_PORT_CONFIG(),
    };
    
    ESP_ERROR_CHECK(esp_openthread_init(&config));
    ESP_ERROR_CHECK(esp_openthread_cli_init());
    
    otInstance *instance = esp_openthread_get_instance();
    
    // Configurar como router elegible
    otThreadSetRouterEligible(instance, true);
    
    ESP_LOGI(TAG, "Router con Sensor iniciado. Buscando red Thread...");
    
    // Crear tareas
    xTaskCreate(sensor_data_task, "sensor_task", 8192, NULL, 5, NULL);
    xTaskCreate(network_status_task, "status_task", 4096, NULL, 3, NULL);
    
    esp_openthread_launch_mainloop();
}
