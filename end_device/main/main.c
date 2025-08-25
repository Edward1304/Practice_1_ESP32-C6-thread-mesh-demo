#include "esp_openthread.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "openthread/coap.h"
#include "openthread/thread.h"
#include "cJSON.h"
#include "esp_random.h"

static const char *TAG = "END_DEVICE";

void sensor_data_task(void *pvParameters)
{
    otInstance *instance = esp_openthread_get_instance();
    
    // Esperar conexión como child
    while (otThreadGetDeviceRole(instance) != OT_DEVICE_ROLE_CHILD) {
        ESP_LOGI(TAG, "Esperando conexión como child...");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    
    ESP_LOGI(TAG, "End Device conectado como child");
    
    while (1) {
        // Datos simulados diferentes (ej: sensor de movimiento)
        bool motion_detected = (esp_random() % 2) == 1;
        int light_level = esp_random() % 100; // 0-100%
        int battery_level = 40 + (esp_random() % 50); // 40-90% (menor que router)
        float temperature = 18.0 + (esp_random() % 150) / 10.0; // 18-33°C
        
        ESP_LOGI(TAG, "Datos: Motion=%s, Light=%d%%, BAT=%d%%, T=%.1f°C", 
                 motion_detected ? "YES" : "NO", light_level, battery_level, temperature);
        
        // Crear JSON
        cJSON *json = cJSON_CreateObject();
        cJSON_AddStringToObject(json, "device_id", "end_device_motion");
        cJSON_AddBoolToObject(json, "motion_detected", motion_detected);
        cJSON_AddNumberToObject(json, "light_level", light_level);
        cJSON_AddNumberToObject(json, "battery_level", battery_level);
        cJSON_AddNumberToObject(json, "temperature", temperature);
        cJSON_AddNumberToObject(json, "timestamp", esp_timer_get_time() / 1000000);
        
        char *json_string = cJSON_Print(json);
        
        // Enviar al Border Router
        otMessage *message = otCoapNewMessage(instance, NULL);
        if (message) {
            otCoapMessageInit(message, OT_COAP_TYPE_CONFIRMABLE, OT_COAP_CODE_POST);
            otCoapMessageGenerateToken(message, 2);
            otCoapMessageAppendUriPathOptions(message, "sensor_data");
            otMessageAppend(message, json_string, strlen(json_string));
            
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
                    ESP_LOGE(TAG, "Error enviando: %s", otThreadErrorToString(error));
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
        
        vTaskDelay(pdMS_TO_TICKS(15000)); // Cada 15 segundos (menor frecuencia)
    }
}

void network_status_task(void *pvParameters)
{
    while (1) {
        otInstance *instance = esp_openthread_get_instance();
        otDeviceRole role = otThreadGetDeviceRole(instance);
        
        ESP_LOGI(TAG, "=== Estado del End Device ===");
        ESP_LOGI(TAG, "Rol: %s", otThreadDeviceRoleToString(role));
        
        if (role == OT_DEVICE_ROLE_CHILD) {
            uint16_t rloc16 = otThreadGetRloc16(instance);
            ESP_LOGI(TAG, "RLOC16: 0x%04x", rloc16);
            
            otRouterInfo parentInfo;
            if (otThreadGetParentInfo(instance, &parentInfo) == OT_ERROR_NONE) {
                ESP_LOGI(TAG, "Conectado a padre RLOC16: 0x%04x", parentInfo.mRloc16);
                ESP_LOGI(TAG, "RSSI del padre: %d dBm", parentInfo.mRssi);
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(30000)); // Cada 30 segundos
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== ESP32-C6 End Device Iniciando ===");
    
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
    
    // Configurar como End Device (no router elegible)
    otThreadSetRouterEligible(instance, false);
    
    ESP_LOGI(TAG, "End Device iniciado. Buscando red Thread...");
    
    // Crear tareas
    xTaskCreate(sensor_data_task, "sensor_task", 8192, NULL, 5, NULL);
    xTaskCreate(network_status_task, "status_task", 4096, NULL, 3, NULL);
    
    esp_openthread_launch_mainloop();
}
