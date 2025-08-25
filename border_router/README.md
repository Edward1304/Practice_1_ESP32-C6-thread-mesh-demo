# ESP32-C6 Border Router - Thread Network Leader

**Autor:** Edward Fabian Goyeneche Velandia  
**Universidad:** Universidad Nacional de Colombia - Sede Manizales  
**Grupo:** Percepción de Control Inteligente  
**Asignatura:** Desarrollo de Sistemas IoT  
**Período:** 2025-II  


**Proyecto 1 de 3: Border Router que actúa como Leader de la red Thread y gateway hacia Internet**

##  Función del dispositivo

El Border Router es el **corazón de la red Thread mesh**:
- **Leader de la red**: Coordina toda la topología Thread
- **Gateway WiFi**: Conecta la red Thread a Internet
- **Servidor CoAP**: Recibe datos de todos los dispositivos Thread
- **Interfaz PC**: Envía datos consolidados al dashboard via USB Serial

##  Características técnicas

### Radios activos:
- **WiFi 6 (2.4GHz)**: Conexión a Internet via router doméstico
- **IEEE 802.15.4 (2.4GHz)**: Comunicación Thread mesh en canal 15
- **USB Serial**: Comunicación con PC dashboard (115200 baud)

### Roles Thread:
- **Rol primario**: Leader (RLOC16: 0x0000)
- **Capacidades**: Router eligible, acepta children, enrutamiento mesh
- **Servicios**: Border Router services, CoAP server

##  Configuración requerida

### 1. Credenciales WiFi (OBLIGATORIO)
```c
// Archivo: main/main.c - Líneas 25-26
#define WIFI_SSID "TU_WIFI_SSID"        // ← Cambiar por tu red WiFi
#define WIFI_PASSWORD "TU_WIFI_PASSWORD" // ← Cambiar por tu contraseña
```


### 2. Configuración Thread (automática)
```c
// Parámetros generados automáticamente al crear la red:
Network Name: "OpenThread-xxxx"    // 4 dígitos aleatorios
PAN ID: 0x____                    // ID aleatorio de 16 bits
Channel: 11-26                    // Canal seleccionado automáticamente
Extended PAN ID: [64-bit random]  // Identificador único de red
Network Key: [128-bit AES key]    // Clave de cifrado automática
Mesh-Local Prefix: fd__:____::/64 // Prefijo IPv6 local
```

##  Datos procesados

### Recepción CoAP:
El Border Router escucha en el puerto **5683** mensajes CoAP POST en el endpoint `/sensor_data` con formato JSON:

```json
// De Router Sensor (ESP32 #2):
{
  "device_id": "router_sensor",
  "temperature": 25.7,
  "humidity": 65,
  "battery_level": 87,
  "led_status": true,
  "timestamp": 1692889234
}

// De End Device (ESP32 #3):
{
  "device_id": "end_device_motion", 
  "motion_detected": true,
  "light_level": 42,
  "battery_level": 73,
  "temperature": 22.1,
  "timestamp": 1692889245
}
```

### Salida Serial USB:
Cada 5 segundos envía JSON consolidado al PC:

```json
{
  "timestamp": 1692889250,
  "network_info": {
    "network_name": "OpenThread-a1b2",
    "role": "leader", 
    "channel": 15,
    "panid": 4660
  },
  "devices": [
    {
      "device_id": "border_router",
      "role": "leader",
      "rloc16": "0x0000",
      "last_seen": 1692889250
    },
    {
      "device_id": "router_sensor",
      "role": "end_device", 
      "rloc16": "0x1000",
      "temperature": 25.7,
      "humidity": 65,
      "battery_level": 87,
      "led_status": true,
      "last_seen": 1692889248
    },
    {
      "device_id": "end_device_motion",
      "role": "end_device",
      "rloc16": "0x1001", 
      "motion_detected": true,
      "light_level": 42,
      "battery_level": 73,
      "temperature": 22.1,
      "last_seen": 1692889245
    }
  ],
  "connections": [
    {
      "source": "border_router",
      "target": "router_sensor", 
      "type": "mesh_link"
    },
    {
      "source": "border_router",
      "target": "end_device_motion",
      "type": "mesh_link" 
    }
  ]
}
```

## 🔄 Flujo de operación

```mermaid
sequenceDiagram
    participant WiFi as Router WiFi
    participant BR as ESP32 #1<br/>Border Router
    participant R as ESP32 #2<br/>Router
    participant ED as ESP32 #3<br/>End Device
    participant PC as PC Dashboard
    
    Note over BR: 1. Inicialización
    BR->>WiFi: Conectar WiFi
    WiFi->>BR: IP asignada
    BR->>BR: Crear red Thread
    BR->>BR: Convertirse en Leader
    
    Note over R,ED: 2. Dispositivos se conectan
    R->>BR: Solicitar attachment
    BR->>R: Asignar RLOC16: 0x1000
    ED->>R: Solicitar attachment 
    R->>ED: Asignar RLOC16: 0x1001
    
    Note over R,ED: 3. Flujo de datos
    R->>BR: CoAP POST /sensor_data
    ED->>R: CoAP POST /sensor_data  
    R->>BR: Reenviar datos de ED
    
    Note over BR: 4. Consolidación
    BR->>BR: Procesar todos los datos
    BR->>BR: Crear topología JSON
    BR->>PC: Enviar via USB Serial
```

##  Compilación y flasheo

### Prerrequisitos:
```bash
# ESP-IDF configurado para ESP32-C6
. $HOME/esp-idf/export.sh
```

### Pasos:
```bash
cd border_router

# 1. Configurar target
idf.py set-target esp32c6

# 2. OBLIGATORIO: Editar credenciales WiFi
nano main/main.c  # Líneas 25-26

# 3. Configuración adicional (opcional)
idf.py menuconfig
# → Component config → WiFi → verificar habilitado
# → Component config → OpenThread → verificar habilitado

# 4. Compilar
idf.py build

# 5. Conectar ESP32 #1 por USB y flashear
idf.py flash

# 6. Monitorear funcionamiento
idf.py monitor
```

### Salida esperada en monitor:
```
I (1234) BORDER_ROUTER: === ESP32-C6 Border Router Iniciando ===
I (1245) BORDER_ROUTER: Inicializando WiFi...
I (3456) BORDER_ROUTER: WiFi configurado. Conectando a TU_WIFI_SSID...
I (5678) BORDER_ROUTER: Red Thread creada. Border Router iniciado como Leader
I (5689) BORDER_ROUTER: Servidor CoAP iniciado en puerto 5683
I (10000) BORDER_ROUTER: Datos recibidos de RLOC16 0x1000: {"device_id":"router_sensor",...}
TOPOLOGY_DATA:{"timestamp":1692889250,"network_info":{...},"devices":[...],"connections":[...]}
```

## 🔧 Funciones principales del código

### `wifi_init()`
Configura y conecta el ESP32 a la red WiFi doméstica usando las credenciales definidas.

### `setup_coap_server()`  
Inicializa servidor CoAP en puerto 5683 y registra el endpoint `/sensor_data` para recibir datos de sensores.

### `coap_sensor_handler()`
Callback que procesa mensajes CoAP entrantes, parsea JSON y almacena datos de dispositivos en tabla interna.

### `print_network_topology_task()`
Tarea que cada 5 segundos:
1. Consolida datos de todos los dispositivos
2. Obtiene topología actual de la red Thread  
3. Genera JSON completo con dispositivos y conexiones
4. Envía por USB Serial al PC con prefijo `TOPOLOGY_DATA:`

##  Configuración de red

### Parámetros automáticos generados:
```c
otOperationalDataset dataset;
otDatasetCreateNewNetwork(instance, &dataset);
// Esto genera automáticamente:
// - Network Name único
// - PAN ID aleatorio
// - Canal óptimo
// - Claves de seguridad
// - Prefijos IPv6
```

### Direcciones IP asignadas:
```
WiFi Interface:
  - IPv4: 192.168.1.XXX (asignada por DHCP)
  - Gateway: 192.168.1.1 (router doméstico)

Thread Interface:  
  - Mesh-Local: fd12:3456::1 (ejemplo)
  - Link-Local: fe80::xxxx
  - RLOC16: 0x0000 (Leader siempre es 0000)
```

##  Métricas monitoreadas

### Estado de red:
- **Rol**: Leader (siempre)
- **RLOC16**: 0x0000 (fijo para Leader)
- **Canal Thread**: 11-26 (automático)
- **PAN ID**: ID único de la red
- **Partition ID**: ID de partición Thread

### Dispositivos conectados:
- **Número de routers**: Máximo 32
- **Número de children**: Depende de cada router
- **Calidad de enlace**: RSSI de cada conexión  
- **Última actividad**: Timestamp de último mensaje

### Rendimiento:
- **Mensajes CoAP/segundo**: Tasa de datos recibidos
- **Latencia Thread**: Tiempo de enrutamiento mesh
- **Throughput WiFi**: Velocidad conexión Internet


----


- [Documentación ESP Thread](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/api-guides/openthread.html)
- [Thread Specification](https://www.threadgroup.org/support#specifications)
- [CoAP RFC 7252](https://tools.ietf.org/html/rfc7252)
