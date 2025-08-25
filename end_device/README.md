# ESP32-C6 End Device - Thread Child Node

**Proyecto 3 de 3: End Device Thread con sensores simulados de movimiento y luz**

## 🎯 Función del dispositivo

El End Device representa un **nodo hoja de la red Thread**:
- **Child Node**: Se conecta como child a un Router
- **Sensor Node**: Genera datos simulados de sensores de movimiento y luz
- **Low Power**: Optimizado para bajo consumo (sin routing)
- **Data Source**: Envía datos al Border Router via su Router padre

## 🔧 Características técnicas

### Radio activo:
- **IEEE 802.15.4 (2.4GHz)**: Comunicación Thread mesh únicamente
- **No WiFi**: Solo Thread, sin conectividad directa a Internet

### Roles Thread:
- **Rol primario**: Child/End Device (RLOC16: 0x1001)
- **Capacidades**: NO router eligible, no acepta children
- **Parent Selection**: Se conecta al Router con mejor RSSI
- **Sleep Capable**: Puede entrar en modo sleep (no implementado en esta demo)

## 📊 Datos simulados generados

### Sensores IoT simulados:
```c
// Generación cada 15 segundos:
movimiento: true/false         // Simulación sensor PIR
nivel_luz: 0 - 100%           // Simulación sensor LDR/fotoresistor
nivel_batería: 40 - 90%       // Simulación dispositivo a batería
temperatura: 18.0 - 33.0°C    // Rango más amplio que router
```

### Formato JSON enviado:
```json
{
  "device_id": "end_device_motion",
  "motion_detected": true,       // boolean - sensor PIR
  "light_level": 42,            // int 0-100% - sensor LDR
  "battery_level": 73,          // int 40-90% - batería 
  "temperature": 22.1,          // float 18-33°C - sensor temp
  "timestamp": 1692889245       // tiempo UNIX
}
```

## 🔄 Flujo de operación

```mermaid
sequenceDiagram
    participant BR as ESP32 #1<br/>Border Router
    participant RS as ESP32 #2<br/>Router Sensor
    participant ED as ESP32 #3<br/>End Device
    
    Note over ED: 1. Inicialización
    ED->>ED: Inicializar Thread
    ED->>ED: Configurar NO router eligible
    ED->>ED: Escanear redes Thread
    
    Note over ED: 2. Parent Selection
    ED->>BR: Evaluar RSSI Leader (-50 dBm)
    ED->>RS: Evaluar RSSI Router (-30 dBm)
    ED->>ED: Seleccionar Router (mejor RSSI)
    
    Note over ED: 3. Attachment Process
    ED->>RS: MLE Parent Request
    RS->>ED: MLE Parent Response (acepta)
    ED->>RS: MLE Child ID Request
    RS->>ED: MLE Child ID Response (RLOC16: 0x1001)
    
    Note over ED: 4. Data Flow
    ED->>ED: Generar datos simulados (cada 15s)
    ED->>RS: CoAP POST /sensor_data
    RS->>BR: Reenviar datos del child
    BR->>RS: CoAP ACK
    RS->>ED: CoAP ACK
    
    Note over ED: 5. Keep Alive
    ED->>RS: MLE Child Update (periódico)
    RS->>ED: MLE Child Update Response
```

## 🚀 Compilación y flasheo

### Prerrequisitos:
```bash
# ESP-IDF configurado para ESP32-C6
. $HOME/esp-idf/export.sh
```

### Pasos:
```bash
cd end_device

# 1. Configurar target
idf.py set-target esp32c6

# 2. Configuración (opcional)
idf.py menuconfig
# → Component config → OpenThread → verificar habilitado
# → Component config → IEEE 802.15.4 → verificar habilitado

# 3. Compilar
idf.py build

# 4. Conectar ESP32 #3 por USB y flashear
idf.py flash

# 5. Monitorear funcionamiento
idf.py monitor
```

### Salida esperada en monitor:
```
I (1234) END_DEVICE: === ESP32-C6 End Device Iniciando ===
I (2345) END_DEVICE: End Device iniciado. Buscando red Thread...
I (5678) END_DEVICE: Esperando conexión como child...
I (8901) END_DEVICE: End Device conectado como child
I (15000) END_DEVICE: Datos: Motion=YES, Light=42%, BAT=73%, T=22.1°C
I (15100) END_DEVICE: Datos enviados al Border Router
I (30000) END_DEVICE: === Estado del End Device ===
I (30001) END_DEVICE: Rol: child
I (30002) END_DEVICE: RLOC16: 0x1001
I (30003) END_DEVICE: Conectado a padre RLOC16: 0x1000
I (30004) END_DEVICE: RSSI del padre: -35 dBm
```

## 🔧 Funciones principales del código

### `sensor_data_task()`
Tarea principal que:
1. Espera conexión Thread como child (`OT_DEVICE_ROLE_CHILD`)
2. Genera datos simulados cada 15 segundos (menos frecuente que router)
3. Crea diferentes tipos de datos (movimiento, luz) vs router (temp, humedad)
4. Envía datos via CoAP al Border Router (el routing lo maneja automáticamente Thread)

### `network_status_task()`
Tarea de monitoreo que cada 30 segundos:
1. Verifica estado como child
2. Muestra RLOC16 asignado
3. Reporta información del padre (Router o Leader)
4. Muestra calidad de señal (RSSI) hacia el padre

### Thread Child Configuration:
```c
// Configuración específica para End Device:
otThreadSetRouterEligible(instance, false);  // NO puede ser Router
// Thread automáticamente:
// 1. Busca el mejor padre disponible (por RSSI)
// 2. Se conecta como child
// 3. No acepta children propios
// 4. No participa en routing (solo consume)
```

## 📡 Parent Selection Algorithm

### Proceso automático de selección:
```c
// Thread evalúa automáticamente:
// 1. RSSI de dispositivos disponibles
// 2. Capacidad de children del padre potencial
// 3. Carga actual del padre
// 4. Conectividad del padre hacia el Leader

// Ejemplo de selección:
// Border Router (Leader): RSSI -50 dBm, 1 child actual
// Router Sensor:         RSSI -30 dBm, 0 children
// → Selecciona Router Sensor (mejor RSSI)
```

### Re-attachment automático:
```c
// Si el padre falla o se desconecta:
// 1. Thread detecta pérdida de conectividad
// 2. Busca automáticamente nuevo padre
// 3. Se re-conecta al mejor disponible
// 4. Mantiene el mismo RLOC16 si es posible
```

## 🌐 Comunicación indirecta

### Routing transparente:
```c
// End Device envía al Leader, pero Thread maneja el routing:
otIp6Address leaderAddr;
otThreadGetLeaderRloc(instance, &leaderAddr);  // fd12:3456::1

// Ruta real del paquete:
// End Device → Router Padre → Border Router
// El End Device no conoce la ruta, Thread la maneja automáticamente
```

### Direccionamiento IPv6:
```
End Device direcciones:
  - Mesh-Local: fd12:3456::1001    // Basada en RLOC16
  - Link-Local: fe80::xxxx         // Local al enlace Thread
  - RLOC16: 0x1001                 // Identificador de routing Thread
```

## 📊 Datos simulados específicos

### Diferencias vs Router Sensor:
```c
// End Device simula sensores diferentes:
bool motion_detected = (esp_random() % 2) == 1;        // PIR sensor
int light_level = esp_random() % 100;                  // 0-100% LDR
int battery_level = 40 + (esp_random() % 50);          // 40-90% (menor rango)
float temperature = 18.0 + (esp_random() % 150) / 10.0; // 18-33°C (más amplio)

// vs Router que simula:
// temperature: 20-40°C, humidity: 30-80%, battery: 60-100%, led: ON/OFF
```

### Frecuencia diferente:
- **Router**: Envía cada 10 segundos (más frecuente)
- **End Device**: Envía cada 15 segundos (menos frecuente, simula ahorro energía)

## 🔋 Características de bajo consumo

### Optimizaciones implementadas:
```c
// Configuración para End Device:
otThreadSetRouterEligible(instance, false);  // No routing = menos CPU
// Menor frecuencia de datos = menos transmisiones
vTaskDelay(pdMS_TO_TICKS(15000));  // vs 10000 del router

// Thread automáticamente optimiza:
// - Menos MLE messages
// - No routing table maintenance  
// - Puede usar Sleepy End Device mode (no implementado en demo)
```

### Sleepy End Device (para referencia):
```c
// Para implementar modo sleep (no incluido en demo):
// otThreadSetLinkMode(instance, {.mRxOnWhenIdle = false});
// otSetPollPeriod(instance, 30000);  // Poll cada 30s
// Device puede dormir entre polls
```

## 🔄 Estados Thread específicos

```mermaid
stateDiagram-v2
    [*] --> Disabled: Encendido
    Disabled --> Detached: Inicializar Thread
    Detached --> Child: Attachment exitoso
    Child --> Child: Operación normal
    Child --> Detached: Padre desconectado
    
    note right of Detached
        • Escanea padres disponibles
        • Evalúa RSSI y capacidad
        • NO busca ser Router
    end note
    
    note right of Child
        • Conectado a Router padre
        • Envía datos cada 15s
        • No acepta children
        • No hace routing
    end note
```

## 🔧 Troubleshooting

### Problema: No encuentra padres
```bash
# Verificar que Router Sensor esté funcionando
idf.py monitor | grep "Esperando conexión"

# Verificar que Router se haya promocionado
# En monitor del Router debe aparecer: "Rol: router"
```

### Problema: Se conecta al Leader en lugar del Router
```bash
# Normal si Router aún no está promocionado
# O si Router tiene mala señal vs Leader
idf.py monitor | grep "Conectado a padre"
# RLOC16: 0x0000 = Leader, 0x1000 = Router
```

### Problema: No envía datos
```bash
# Verificar estado child
idf.py monitor | grep "Rol: child"

# Verificar generación datos
idf.py monitor | grep "Motion=\|Light="

# Verificar envío CoAP
idf.py monitor | grep "enviados al Border Router"
```

### Problema: Datos no llegan al dashboard
```bash
# Los datos van: End Device → Router → Border Router → PC
# Verificar en monitor del Router:
idf.py monitor | grep "Datos recibidos"  # En Router
# Verificar en monitor del Border Router:
# Debe recibir datos del End Device via Router
```

## 📈 Métricas y monitoreo

### Parent Information:
```c
// Información del padre cada 30 segundos:
otRouterInfo parentInfo;
otThreadGetParentInfo(instance, &parentInfo);

ESP_LOGI(TAG, "Padre RLOC16: 0x%04x", parentInfo.mRloc16);
ESP_LOGI(TAG, "RSSI del padre: %d dBm", parentInfo.mRssi);
// Ejemplo: "Padre RLOC16: 0x1000, RSSI: -35 dBm"
```

### Network Quality:
```c
// Métricas de conectividad:
uint16_t rloc16 = otThreadGetRloc16(instance);           // 0x1001
uint8_t channel = otLinkGetChannel(instance);            // 15
otDeviceRole role = otThreadGetDeviceRole(instance);     // child

// Link quality con padre:
otLinkInfo linkInfo;
otThreadGetParentInfo(instance, &parentInfo);
// parentInfo.mRssi = calidad señal (-30 a -80 dBm típico)
```

## 🎓 Conceptos educativos

### Thread End Device:
- Nodos hoja que no participan en routing
- Dependen de Router padre para conectividad
- Optimizados para bajo consumo energético
- Pueden ser Sleepy (poll-based) o Non-sleepy

### Parent-Child Relationship:
- Child depende del Router padre para comunicación
- Router mantiene información de conectividad del child
- Router reenvía tráfico del child hacia otros nodos
- Child puede cambiar de padre automáticamente

### Mesh Network Benefits:
- Si Router padre falla, child busca nuevo padre automáticamente
- Múltiples rutas disponibles aumentan confiabilidad
- Self-healing network sin intervención manual
- Balanceamiento automático de carga entre Routers

## 📋 Checklist de verificación

✅ **Después del flasheo:**
- [ ] Busca redes Thread automáticamente
- [ ] Selecciona mejor padre por RSSI
- [ ] Se conecta como child exitosamente
- [ ] NO se promociona a Router (correcto)

✅ **Durante la operación:**
- [ ] Genera datos diferentes al Router (movimiento, luz)
- [ ] Envía datos cada 15 segundos (menos frecuente)
- [ ] Mantiene conexión con padre
- [ ] Reporta calidad de señal del padre

✅ **En el dashboard:**
- [ ] Aparece como "end_device_motion"
- [ ] Muestra datos de movimiento/luz/batería/temperatura
- [ ] Se conecta al Router (no directamente al Leader)
- [ ] Color verde en topología (end device)

## 📞 Integración con la red

### Con Router Sensor (Padre típico):
- Se conecta automáticamente como child
- Envía datos cada 15 segundos
- Router reenvía sus datos al Border Router
- Puede re-conectarse si Router falla

### Con Border Router (Padre alternativo):
- Si Router no disponible, se conecta directo al Leader
- Funcionamiento idéntico pero sin nodo intermedio
- Útil para demostrar flexibilidad del mesh

### Con PC Dashboard:
- Datos aparecen cada 15 segundos en dashboard
- Se visualiza como nodo verde (end device)
- Datos únicos: movimiento, nivel de luz
- Se almacenan en CSV con timestamp

## 🔄 Demostración de auto-reparación

### Escenario 1: Falla del Router padre
1. Desconectar ESP32 #2 (Router)
2. End Device detecta pérdida de padre
3. Se reconecta automáticamente al Border Router
4. Datos siguen fluyendo (path directo)

### Escenario 2: Reconexión del Router
1. Reconectar ESP32 #2 (Router)
2. End Device evalúa nuevamente padres disponibles
3. Puede cambiar al Router si tiene mejor RSSI
4. Red se re-optimiza automáticamente

Esta funcionalidad demuestra perfectamente la **auto-reparación** de redes Thread mesh a los estudiantes.
