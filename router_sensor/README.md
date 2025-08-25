# ESP32-C6 Router Sensor - Thread Mesh Router

**Proyecto 2 de 3: Router Thread con sensores simulados que enruta tráfico y genera datos**

## 🎯 Función del dispositivo

El Router Sensor tiene **doble función en la red Thread**:
- **Router Thread**: Enruta tráfico mesh entre dispositivos  
- **Sensor Node**: Genera datos simulados de sensores ambientales
- **Parent Node**: Puede aceptar End Devices como children
- **Data Source**: Envía datos al Border Router via CoAP

## 🔧 Características técnicas

### Radio activo:
- **IEEE 802.15.4 (2.4GHz)**: Comunicación Thread mesh únicamente
- **No WiFi**: Solo Thread, sin conectividad directa a Internet

### Roles Thread:
- **Rol primario**: Router (RLOC16: 0x1000)  
- **Capacidades**: Router eligible, acepta children, enrutamiento mesh
- **Parent**: Puede ser padre de End Devices
- **Attachment**: Se conecta al Border Router como child, luego se promociona

## 📊 Datos simulados generados

### Sensores ambientales simulados:
```c
// Generación cada 10 segundos:
temperatura: 20.0 - 40.0°C     // Simulación sensor DHT22
humedad: 30 - 80%              // Humedad relativa ambiente  
nivel_batería: 60 - 100%       // Simulación alimentación estable
estado_led: ON/OFF aleatorio   // Simulación actuador LED
```

### Formato JSON enviado:
```json
{
  "device_id": "router_sensor",
  "temperature": 25.7,          // float en °C
  "humidity": 65,               // int en %
  "battery_level": 87,          // int en %
  "led_status": true,           // boolean
  "timestamp": 1692889234       // tiempo UNIX
}
```

## 🔄 Flujo de operación

```mermaid
sequenceDiagram
    participant BR as ESP32 #1<br/>Border Router
    participant RS as ESP32 #2<br/>Router Sensor  
    participant ED as ESP32 #3<br/>End Device
    
    Note over RS: 1. Inicialización
    RS->>RS: Inicializar Thread
    RS->>RS: Escanear redes (Canal 11-26)
    RS->>BR: Encontrar Leader en Canal 15
    
    Note over RS: 2. Attachment Process
    RS->>BR: MLE Parent Request
    BR->>RS: MLE Parent Response (acepta)
    RS->>BR: MLE Child ID Request  
    BR->>RS: MLE Child ID Response (RLOC16: 0x1000)
    
    Note over RS: 3. Router Promotion
    RS->>RS: Promoción automática a Router
    RS->>BR: Anunciar servicios de Router
    
    Note over ED: 4. Aceptar Children
    ED->>RS: MLE Parent Request
    RS->>ED: MLE Parent Response (acepta)
    ED->>RS: MLE Child ID Request
    RS->>ED: MLE Child ID Response (RLOC16: 0x1001)
    
    Note over RS: 5. Datos + Routing
    RS->>RS: Generar datos simulados (cada 10s)
    RS->>BR: CoAP POST /sensor_data (datos propios)
    ED->>RS: CoAP POST /sensor_data (datos del child)
    RS->>BR: Reenviar datos del child
```

## 🚀 Compilación y flasheo

### Prerrequisitos:
```bash
# ESP-IDF configurado para ESP32-C6
. $HOME/esp-idf/export.sh
```

### Pasos:
```bash
cd router_sensor

# 1. Configurar target
idf.py set-target esp32c6

# 2. Configuración (opcional)
idf.py menuconfig
# → Component config → OpenThread → verificar habilitado
# → Component config → IEEE 802.15.4 → verificar habilitado

# 3. Compilar
idf.py build

# 4. Conectar ESP32 #2 por USB y flashear
idf.py flash

# 5. Monitorear funcionamiento
idf.py monitor
```

### Salida esperada en monitor:
```
I (1234) ROUTER_SENSOR: === ESP32-C6 Router con Sensor Iniciando ===
I (2345) ROUTER_SENSOR: Router con Sensor iniciado. Buscando red Thread...
I (5678) ROUTER_SENSOR: Esperando conexión a red Thread...
I (8901) ROUTER_SENSOR: Dispositivo conectado a la red Thread como router
I (10000) ROUTER_SENSOR: Datos del sensor: T=25.7°C, H=65%, BAT=87%, LED=ON
I (10100) ROUTER_SENSOR: Datos enviados al Border Router
I (30000) ROUTER_SENSOR: === Estado del Router ===
I (30001) ROUTER_SENSOR: Rol: router
I (30002) ROUTER_SENSOR: Canal: 15
I (30003) ROUTER_SENSOR: PAN ID: 0x1234
I (30004) ROUTER_SENSOR: RLOC16: 0x1000
I (30005) ROUTER_SENSOR: Padre RLOC16: 0x0000
```

## 🔧 Funciones principales del código

### `sensor_data_task()`
Tarea principal que:
1. Espera conexión Thread (estado `OT_DEVICE_ROLE_CHILD` o superior)
2. Genera datos simulados cada 10 segundos usando `esp_random()`
3. Crea mensaje CoAP POST con JSON de datos
4. Envía al Border Router (dirección Leader)
5. Procesa respuesta ACK

### `network_status_task()`  
Tarea de monitoreo que cada 30 segundos:
1. Verifica rol Thread actual
2. Muestra información de red (canal, PAN ID, RLOC16)
3. Reporta información del padre (si existe)
4. Útil para debugging y demostración

### Thread Network Attachment:
```c
// El dispositivo busca automáticamente redes Thread:
otThreadSetRouterEligible(instance, true);  // Habilita promoción a Router
// Thread stack maneja automáticamente:
// 1. Scan de canales 11-26
// 2. Detección de beacons  
// 3. Solicitud de attachment al mejor padre
// 4. Promoción a Router si es elegible
```

## 📡 Comunicación CoAP

### Construcción de mensaje:
```c
// Crear mensaje CoAP POST
otMessage *message = otCoapNewMessage(instance, NULL);
otCoapMessageInit(message, OT_COAP_TYPE_CONFIRMABLE, OT_COAP_CODE_POST);
otCoapMessageGenerateToken(message, 2);
otCoapMessageAppendUriPathOptions(message, "sensor_data");  // URI: /sensor_data
otMessageAppend(message, json_string, strlen(json_string)); // Payload JSON
```

### Envío al Leader:
```c
// Obtener dirección IPv6 del Leader automáticamente
otIp6Address leaderAddr;
otThreadGetLeaderRloc(instance, &leaderAddr);  // fd12:3456::1 (ejemplo)

// Configurar destino
otMessageInfo messageInfo = {0};
messageInfo.mPeerAddr = leaderAddr;   // Dirección del Border Router
messageInfo.mPeerPort = 5683;        // Puerto CoAP estándar

// Enviar mensaje
otCoapSendRequest(instance, message, &messageInfo, NULL, NULL);
```

## 🌐 Configuración Thread automática

### Network Discovery:
```c
// Thread automáticamente:
// 1. Escanea canales 11-26 buscando beacons
// 2. Evalúa calidad de señal (RSSI) de redes encontradas  
// 3. Selecciona la mejor red Thread disponible
// 4. Solicita attachment al Leader de esa red
```

### Router Promotion:
```c
otThreadSetRouterEligible(instance, true);
// Esto permite que el dispositivo:
// 1. Inicie como Child del Leader
// 2. Se promocione automáticamente a Router
// 3. Acepte sus propios Children
// 4. Participe en enrutamiento mesh
```

### Parámetros heredados del Leader:
- **Network Name**: Mismo que el Border Router
- **PAN ID**: Mismo que el Border Router  
- **Channel**: Mismo que el Border Router (ej: 15)
- **Network Key**: Recibido durante attachment
- **Mesh-Local Prefix**: Heredado para IPv6

## 🔄 Estados Thread del dispositivo

```mermaid
stateDiagram-v2
    [*] --> Disabled: Encendido
    Disabled --> Detached: Inicializar Thread
    Detached --> Child: Attachment exitoso
    Child --> Router: Promoción automática
    Router --> Router: Operación normal
    
    note right of Detached
        • Escanea canales 11-26
        • Busca beacons Thread
        • Evalúa calidad señal
    end note
    
    note right of Child  
        • Conectado al Leader
        • RLOC16 asignado
        • Puede comunicarse
    end note
    
    note right of Router
        • Enruta tráfico mesh
        • Acepta children
        • Servicios completos
    end note
```

## 📈 Métricas y monitoreo

### Variables de sensores simulados:
```c
float temperature = 20.0 + (esp_random() % 200) / 10.0;  // 20.0-40.0°C
int humidity = 30 + (esp_random() % 50);                 // 30-80%  
int battery_level = 60 + (esp_random() % 40);            // 60-100%
bool led_status = (esp_random() % 2) == 1;               // true/false
```

### Información de red reportada:
```c
// Estado cada 30 segundos:
otDeviceRole role = otThreadGetDeviceRole(instance);      // router
uint8_t channel = otLinkGetChannel(instance);            // 15
uint16_t panid = otLinkGetPanId(instance);               // 0x1234
uint16_t rloc16 = otThreadGetRloc16(instance);           // 0x1000

// Información del padre:
otRouterInfo parentInfo;
otThreadGetParentInfo(instance, &parentInfo);
// parentInfo.mRloc16 = 0x0000 (Border Router)
// parentInfo.mRssi = -45 dBm (calidad señal)
```

## 🔧 Configuración avanzada

### Ajustar frecuencia de datos:
```c
// En sensor_data_task(), cambiar línea final:
vTaskDelay(pdMS_TO_TICKS(10000));  // 10 segundos por defecto
// A cualquier valor deseado:
vTaskDelay(pdMS_TO_TICKS(5000));   // 5 segundos (más frecuente)
vTaskDelay(pdMS_TO_TICKS(30000));  // 30 segundos (menos frecuente)
```

### Personalizar datos simulados:
```c
// Cambiar rangos en sensor_data_task():
float temperature = 15.0 + (esp_random() % 300) / 10.0;  // 15-45°C
int humidity = 20 + (esp_random() % 70);                  // 20-90%
```

### Configurar como pure Router:
```c
// Para que no genere datos, comentar en app_main():
// xTaskCreate(sensor_data_task, "sensor_task", 8192, NULL, 5, NULL);
// Solo mantendrá funciones de routing
```

## 🔧 Troubleshooting

### Problema: No encuentra red Thread
```bash
# Verificar que Border Router esté funcionando
idf.py monitor | grep "Esperando conexión"
# Si se repite constantemente, verificar Border Router

# Verificar canales
idf.py monitor | grep "Canal:"
# Debe coincidir con el del Border Router
```

### Problema: No se promociona a Router
```bash
# Verificar configuración
idf.py monitor | grep "Rol:"
# Debe cambiar de "child" a "router" en ~30 segundos

# Si permanece "child", verificar:
otThreadSetRouterEligible(instance, true);  // en código
```

### Problema: No envía datos
```bash
# Verificar generación de datos
idf.py monitor | grep "Datos del sensor"
# Debe aparecer cada 10 segundos

# Verificar envío CoAP
idf.py monitor | grep "enviados al Border Router"
# O verificar errores CoAP
```

### Problema: Children no se conectan
```bash
# Verificar promoción a Router
idf.py monitor | grep "router"

# Verificar capacidad de children
# Router puede aceptar hasta 511 children por defecto
```

## 🎓 Conceptos educativos

### Thread Router Role:
- Los Routers forman la columna vertebral del mesh
- Máximo 32 Routers activos por red Thread
- Pueden aceptar hasta 511 End Devices como children
- Mantienen tablas de enrutamiento completas

### Mesh Routing:
- Cada Router conoce rutas a todos los destinos
- Usa algoritmo de menor costo (hop count + link quality)
- Re-enrutamiento automático si falla un enlace
- Balanceador de carga entre múltiples rutas

### CoAP for IoT:
- Protocolo RESTful optimizado para IoT
- Menor overhead que HTTP+TCP
- Soporte nativo para observabilidad
- Integración natural con Thread/IPv6

## 📋 Checklist de verificación

✅ **Después del flasheo:**
- [ ] Busca redes Thread automáticamente
- [ ] Se conecta al Border Router como child
- [ ] Se promociona a Router en ~30 segundos
- [ ] Genera datos simulados cada 10 segundos

✅ **Durante la operación:**
- [ ] Envía datos CoAP al Border Router
- [ ] Puede aceptar End Devices como children
- [ ] Enruta tráfico de sus children al Leader
- [ ] Reporta estado cada 30 segundos

✅ **En el dashboard:**
- [ ] Aparece como "router_sensor" 
- [ ] Muestra datos de temperatura/humedad/batería
- [ ] Se conecta directamente al Border Router
- [ ] Si tiene children, los muestra conectados

## 📞 Integración con otros dispositivos

### Con Border Router:
- Se conecta automáticamente como child
- Envía sus datos propios via CoAP
- Reenvía datos de sus children

### Con End Devices:  
- Actúa como padre para End Devices cercanos
- Recibe datos CoAP de children
- Los reenvía hacia el Border Router
- Mantiene información de conectividad

### Con PC Dashboard:
- Sus datos aparecen cada 10 segundos
- Se visualiza en topología como nodo azul (router)
- Se almacenan en CSV automáticamente
