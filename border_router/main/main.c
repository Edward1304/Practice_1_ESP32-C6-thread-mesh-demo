#include "esp_openthread.h"
#include "esp_openthread_border_router.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "openthread/coap.h"
#include "openthread/thread.h"
#include "cJSON.h"

static const char *TAG = "BORDER_ROUTER";

// Configurar estos valores según tu red WiFi
#define WIFI_SSID "TU_WIFI_SSID"
#define WIFI_PASSWORD "TU_WIFI_PASSWORD"

// Estructura para almacenar datos de dispositivos
typedef struct {
    char device_id[32];
    float temperature;
    int humidity;
    bool led_status;
    int battery_level;
    bool motion_detected;
    int light_level;
    uint32_t last_update;
    char parent_rloc[16];
} device_data_t;

static device_data_t connected_devices[10];
static int device_count = 0;

// Callback para recibir datos CoAP
static void coap_sensor_handler(void *context, otMessage *message, const otMessageInfo *messageInfo)
{
    char payload[512];
    uint16_t payloadLength = otMessageRead(message, otMessageGetOffset(message), payload, sizeof(payload) - 1);
    payload[payloadLength] = '\0';
    
    ESP_LOGI(TAG, "Datos recibidos de RLOC16 0x%04x: %s", messageInfo->mPeerAddr.mFields.m16[7], payload);
    
    // Parsear JSON
    cJSON *json = cJSON_Parse(payload);
    if (json) {
        cJSON *device_id = cJSON_GetObjectItem(json, "device_id");
        cJSON *temperature = cJSON_GetObjectItem(json, "temperature");
        cJSON *humidity = cJSON_GetObjectItem(json, "humidity");
        cJSON *led_status = cJSON_GetObjectItem(json, "led_status");
        cJSON *battery = cJSON_GetObjectItem(json, "battery_level");
        cJSON *motion = cJSON_GetObjectItem(json, "motion_detected");
        cJSON *light = cJSON_GetObjectItem(json, "light_level");
        
        if (device_id && cJSON_IsString(device_id)) {
            // Buscar o crear entrada del dispositivo
            int device_index = -1;
            for (int i = 0; i < device_count; i++) {
                if (strcmp(connected_devices[i].device_id, device_id->valuestring) == 0) {
                    device_index = i;
                    break;
                }
            }
            
            if (device_index == -1 && device_count < 10) {
                device_index = device_count++;
            }
            
            if (device_index >= 0) {
                strcpy(connected_devices[device_index].device_id, device_id->valuestring);
                connected_devices[device_index].temperature = temperature ? temperature->valuedouble : 0;
                connected_devices[device_index].humidity = humidity ? humidity->valueint : 0;
                connected_devices[device_index].led_status = led_status ? cJSON_IsTrue(led_status) : false;
                connected_devices[device_index].battery_level = battery ? battery->valueint : 0;
                connected_devices[device_index].motion_detected = motion ? cJSON_IsTrue(motion) : false;
                connected_devices[device_index].light_level = light ? light->valueint : 0;
                connected_devices[device_index].last_update = esp_timer_get_time() / 1000000;
                
                // Obtener RLOC del peer
                snprintf(connected_devices[device_index].parent_rloc, sizeof(connected_devices[device_index].parent_rloc), 
                        "0x%04x", messageInfo->mPeerAddr.mFields.m16[7]);
            }
        }
        
        cJSON_Delete(json);
    }
}

void setup_coap_server(void)
{
    otInstance *instance = esp_openthread_get_instance();
    otCoapStart(instance, OT_DEFAULT_COAP_PORT);
    
    // Configurar recurso CoAP para recibir datos de sensores
    static otCoapResource resource = {
        .mUriPath = "sensor_data",
        .mHandler = coap_sensor_handler,
        .mContext = NULL,
        .mNext = NULL
    };
    
    otCoapAddResource(instance, &resource);
    ESP_LOGI(TAG, "Servidor CoAP iniciado en puerto %d", OT_DEFAULT_COAP_PORT);
}

void wifi_init(void)
{
    ESP_LOGI(TAG, "Inicializando WiFi...");
    
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
        },
    };
    
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());
    
    ESP_LOGI(TAG, "WiFi configurado. Conectando a %s...", WIFI_SSID);
}

void print_network_topology_task(void *pvParameters)
{
    vTaskDelay(pdMS_TO_TICKS(10000)); // Esperar a que la red se estabilice
    
    while (1) {
        otInstance *instance = esp_openthread_get_instance();
        
        // Crear JSON con topología completa
        cJSON *topology = cJSON_CreateObject();
        cJSON *timestamp = cJSON_CreateNumber(esp_timer_get_time() / 1000000);
        cJSON *network_info = cJSON_CreateObject();
        cJSON *devices = cJSON_CreateArray();
        cJSON *connections = cJSON_CreateArray();
        
        // Información de red
        cJSON_AddStringToObject(network_info, "network_name", otThreadGetNetworkName(instance));
        cJSON_AddStringToObject(network_info, "role", otThreadDeviceRoleToString(otThreadGetDeviceRole(instance)));
        cJSON_AddNumberToObject(network_info, "channel", otLinkGetChannel(instance));
        cJSON_AddNumberToObject(network_info, "panid", otLinkGetPanId(instance));
        
        // Agregar Border Router como dispositivo
        cJSON *border_router = cJSON_CreateObject();
        cJSON_AddStringToObject(border_router, "device_id", "border_router");
        cJSON_AddStringToObject(border_router, "role", "leader");
        cJSON_AddStringToObject(border_router, "rloc16", "0x0000");
        cJSON_AddNumberToObject(border_router, "last_seen", esp_timer_get_time() / 1000000);
        cJSON_AddItemToArray(devices, border_router);
        
        // Agregar dispositivos con datos de sensores
        for (int i = 0; i < device_count; i++) {
            if ((esp_timer_get_time() / 1000000) - connected_devices[i].last_update < 120) { // Activos en últimos 120s
                cJSON *device = cJSON_CreateObject();
                cJSON_AddStringToObject(device, "device_id", connected_devices[i].device_id);
                cJSON_AddStringToObject(device, "role", "end_device");
                cJSON_AddStringToObject(device, "rloc16", connected_devices[i].parent_rloc);
                cJSON_AddNumberToObject(device, "temperature", connected_devices[i].temperature);
                cJSON_AddNumberToObject(device, "humidity", connected_devices[i].humidity);
                cJSON_AddBoolToObject(device, "led_status", connected_devices[i].led_status);
                cJSON_AddNumberToObject(device, "battery_level", connected_devices[i].battery_level);
                cJSON_AddBoolToObject(device, "motion_detected", connected_devices[i].motion_detected);
                cJSON_AddNumberToObject(device, "light_level", connected_devices[i].light_level);
                cJSON_AddNumberToObject(device, "last_seen", connected_devices[i].last_update);
                cJSON_AddItemToArray(devices, device);
                
                // Agregar conexión
                cJSON *connection = cJSON_CreateObject();
                cJSON_AddStringToObject(connection, "source", "border_router");
                cJSON_AddStringToObject(connection, "target", connected_devices[i].device_id);
                cJSON_AddStringToObject(connection, "type", "mesh_link");
                cJSON_AddItemToArray(connections, connection);
            }
        }
        
        cJSON_AddItemToObject(topology, "timestamp", timestamp);
        cJSON_AddItemToObject(topology, "network_info", network_info);
        cJSON_AddItemToObject(topology, "devices", devices);
        cJSON_AddItemToObject(topology, "connections", connections);
        
        // Enviar JSON por serial al PC
        char *json_string = cJSON_Print(topology);
        printf("TOPOLOGY_DATA:%s\n", json_string);
        
        free(json_string);
        cJSON_Delete(topology);
        
        vTaskDelay(pdMS_TO_TICKS(5000)); // Cada 5 segundos
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== ESP32-C6 Border Router Iniciando ===");
    
    // Inicializar NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // Inicializar networking
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    // Inicializar WiFi
    wifi_init();
    
    // Configurar OpenThread
    esp_openthread_platform_config_t config = {
        .radio_config = ESP_OPENTHREAD_DEFAULT_RADIO_CONFIG(),
        .host_config = ESP_OPENTHREAD_DEFAULT_HOST_CONFIG(),
        .port_config = ESP_OPENTHREAD_DEFAULT_PORT_CONFIG(),
    };
    
    ESP_ERROR_CHECK(esp_openthread_init(&config));
    ESP_ERROR_CHECK(esp_openthread_cli_init());
    ESP_ERROR_CHECK(esp_openthread_border_router_init());
    
    otInstance *instance = esp_openthread_get_instance();
    
    // Crear nueva red Thread
    otOperationalDataset dataset;
    otDatasetCreateNewNetwork(instance, &dataset);
    otDatasetSetActive(instance, &dataset);
    
    ESP_LOGI(TAG, "Red Thread creada. Border Router iniciado como Leader");
    
    // Configurar servidor CoAP
    setup_coap_server();
    
    // Crear tarea para reportar topología
    xTaskCreate(print_network_topology_task, "topology_task", 8192, NULL, 5, NULL);
    
    esp_openthread_launch_mainloop();
}
