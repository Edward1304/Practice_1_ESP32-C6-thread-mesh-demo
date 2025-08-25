# Thread Mesh Demo - ESP32-C6

**Autor:** Edward Fabian Goyeneche Velandia  
**Universidad:** Universidad Nacional de Colombia - Sede Manizales  
**Grupo:** Percepción de Control Inteligente  
**Asignatura:** Desarrollo de Sistemas IoT  
**Período:** 2025-II  


**Práctica Demo para entender el funcionamiento de red Thread mesh con ESP32-C6**

##  Objetivos de la práctica

- Entender la formación automática de redes Thread mesh
- Visualizar topología de red en tiempo real
- Observar el flujo de datos de sensores IoT
- Demostrar auto-reparación de redes mesh
- Comprender roles de dispositivos Thread (Leader, Router, End Device)

##  Arquitectura del sistema

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   ESP32-C6 #1   │    │   ESP32-C6 #2   │    │   ESP32-C6 #3   │
│ (Border Router) │    │ (Router Sensor) │    │  (End Device)   │
│                 │    │                 │    │                 │
│  WiFi + Thread  │◄──►│  Thread Only    │◄──►│  Thread Only    │
│  Conectado USB  │    │  Datos simulados│    │  Datos simulados│
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                       │                       │
         │ USB Serial            │ Thread Mesh           │ Thread Mesh
         ▼                       ▼                       ▼
┌──────────────────────────────────────────────────────────────────┐
│                        PC Dashboard                              │
│  ┌─────────────────────────────────────────────────────────────┐ │
│  │  Dashboard Web (Flask + WebSocket)                          │ │ 
│  │  - Visualización topología en tiempo real                   │ │
│  │  - Datos de sensores simulados                              │ │
│  │  - Almacenamiento CSV automático                            │ │
│  └─────────────────────────────────────────────────────────────┘ │
└──────────────────────────────────────────────────────────────────┘
```



##  Hardware requerido

- **3x ESP32-C6** (con soporte Thread nativo)
- **3x Cables USB** (para programación inicial)
- **1x PC/Laptop** con puerto USB (Linux/Windows/Mac)
- **1x Router WiFi** con acceso a Internet
- **1x Hub USB** (opcional, si PC tiene pocos puertos)

##  Variables de configuración

###  Configuración WiFi (Border Router)
```c
// En border_router/main/main.c - Líneas 25-26
#define WIFI_SSID "WIFI_SSID"        // ← Cambiar por la red WiFi
#define WIFI_PASSWORD "WIFI_PASSWORD" // ← Cambiar por la contraseña
```

###  Configuración Thread (Automática)
```c
// Parámetros generados automáticamente:
Network Name: "OpenThread-xxxx"    // Generado aleatoriamente
PAN ID: 0x1234                    // Generado aleatoriamente  
Channel: 11-26                    // Seleccionado automáticamente
Network Key: [128-bit random]     // Clave de seguridad automática
```

###  Configuración de datos simulados
```c
// Router Sensor (ESP32 #2):
temperatura: 20.0-40.0°C          // Cada 10 segundos
humedad: 30-80%                   // Simulación ambiente
batería: 60-100%                  // Simulación router con buena alimentación
LED: ON/OFF aleatorio             // Estado simulado

// End Device (ESP32 #3):  
temperatura: 18.0-33.0°C          // Cada 15 segundos
movimiento: YES/NO aleatorio      // Sensor PIR simulado
nivel_luz: 0-100%                 // Sensor LDR simulado  
batería: 40-90%                   // Menor que router (batería)
```

##  Guía de ejecución completa

### 1. Preparación del entorno
```bash
# Configurar ESP-IDF (solo primera vez)
cd ~
git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32c6
. ./export.sh

# Navegar al proyecto
cd /ruta/a/thread_mesh_demo
```

### 2. Compilación y flasheo (una sola vez)

#### Border Router (ESP32 #1):
```bash
cd border_router

# Configurar target
idf.py set-target esp32c6

# IMPORTANTE: Configurar tu WiFi
nano main/main.c  # Editar líneas 25-26 con tu SSID/password

# Compilar
idf.py build

# Conectar ESP32 #1 por USB y flashear
idf.py flash

# Verificar funcionamiento (opcional)
idf.py monitor  # Ctrl+] para salir
```

#### Router Sensor (ESP32 #2):
```bash
cd ../router_sensor

# Configurar y compilar
idf.py set-target esp32c6
idf.py build

# Conectar ESP32 #2 por USB y flashear  
idf.py flash

# Verificar (opcional)
idf.py monitor  # Ctrl+] para salir
```

#### End Device (ESP32 #3):
```bash
cd ../end_device

# Configurar y compilar
idf.py set-target esp32c6
idf.py build

# Conectar ESP32 #3 por USB y flashear
idf.py flash

# Verificar (opcional)
idf.py monitor  # Ctrl+] para salir
```

### 3. Ejecución de la demostración

```bash
# Volver al directorio principal
cd ..

# Ejecutar script automatizado
./start_demo.sh

# O manualmente:
cd pc_dashboard
pip install -r requirements.txt
python dashboard.py
```

### 4. Orden de encendido para la demo

1. **Conectar Border Router** (ESP32 #1) al PC por USB
2. **Encender Router** (ESP32 #2) - puede ser con cualquier alimentación USB
3. **Encender End Device** (ESP32 #3) - puede ser con cualquier alimentación USB  
4. **Abrir dashboard** → http://localhost:5000

##  Flujo de datos y comunicación

```mermaid
sequenceDiagram
    participant E3 as ESP32 #3<br/>(End Device)
    participant E2 as ESP32 #2<br/>(Router)  
    participant E1 as ESP32 #1<br/>(Border Router)
    participant PC as PC Dashboard
    participant WEB as Navegador Web
    
    Note over E3: Cada 15s
    E3->>E2: CoAP POST<br/>datos simulados
    E2->>E1: Thread routing<br/>hacia Leader
    
    Note over E2: Cada 10s
    E2->>E1: CoAP POST<br/>datos simulados
    
    Note over E1: Cada 5s  
    E1->>E1: Consolidar topología<br/>+ datos dispositivos
    E1->>PC: USB Serial<br/>JSON completo
    
    PC->>PC: Guardar CSV
    PC->>WEB: WebSocket<br/>actualización
    WEB->>WEB: Actualizar<br/>visualización
```

##  Diagrama de bloques detallado

```
                    THREAD MESH NETWORK (Canal 15, 2.4GHz)
    ┌─────────────────────────────────────────────────────────────────┐
    │                                                                 │
    │  ┌─────────────────┐    Thread     ┌─────────────────┐          │
    │  │   ESP32-C6 #2   │◄─────────────►│   ESP32-C6 #3   │          │
    │  │ (Router Sensor) │    Mesh       │  (End Device)   │          │
    │  │                 │    Link       │                 │          │
    │  │ RLOC: 0x1000    │               │ RLOC: 0x1001    │          │
    │  │ Role: Router    │               │ Role: Child     │          │
    │  │                 │               │ Parent: 0x1000  │          │
    │  │ Datos cada 10s: │               │                 │          │
    │  │ • Temp: 20-40°C │               │ Datos cada 15s: │          │
    │  │ • Humedad: 30-80%│              │ • Temp: 18-33°C │          │
    │  │ • Batería: 60-100%│             │ • Movimiento    │          │
    │  │ • LED: ON/OFF   │               │ • Luz: 0-100%   │          │
    │  └─────────────────┘               │ • Batería:40-90%│          │
    │           │                        └─────────────────┘          │
    │           │ Thread Mesh                     │                   │
    │           ▼                                 ▼                   │
    │  ┌─────────────────────────────────────────────────────────┐    │
    │  │              ESP32-C6 #1 (Border Router)                │    │
    │  │                                                         │    │
    │  │  RLOC: 0x0000 (Leader)    Role: Leader                  │    │
    │  │                                                         │    │
    │  │  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐      │    │
    │  │  │Thread Radio │  │WiFi Radio   │  │CoAP Server  │      │    │
    │  │  │(802.15.4)   │  │(2.4GHz)     │  │Port 5683    │      │    │
    │  │  │Canal 15     │  │SSID: tu_red │  │/sensor_data │      │    │
    │  │  └─────────────┘  └─────────────┘  └─────────────┘      │    │
    │  └─────────────────────────────────────────────────────────┘    │
    └─────────────────────────┬───────────────────────────────────────┘
                              │ USB Serial (115200 baud)
                              ▼
    ┌─────────────────────────────────────────────────────────────────┐
    │                      PC DASHBOARD                               │
    │                                                                 │
    │  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐  │
    │  │ Serial Monitor  │  │ Flask Server    │  │ CSV Storage     │  │
    │  │                 │  │                 │  │                 │  │
    │  │ • Lee JSON      │  │ • WebSocket     │  │ • Auto save     │  │
    │  │ • Parsea datos  │  │ • Tiempo real   │  │ • Timestamp     │  │
    │  │ • Detecta topo  │  │ • Puerto 5000   │  │ • Todos datos   │  │
    │  └─────────────────┘  └─────────────────┘  └─────────────────┘  │
    │           │                     │                     │         │
    │           └─────────────────────┼─────────────────────┘         │
    │                                 ▼                               │
    └─────────────────────────────────┬───────────────────────────────┘
                                      │ HTTP + WebSocket
                                      ▼
    ┌─────────────────────────────────────────────────────────────────┐
    │                    NAVEGADOR WEB                                │
    │                 http://localhost:5000                           │
    │                                                                 │
    │  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐  │
    │  │ Topología Red   │  │ Datos Tiempo    │  │ Información     │  │
    │  │                 │  │ Real            │  │ Red Thread      │  │
    │  │ • Nodos D3.js   │  │ • Temperatura   │  │ • Canal: 15     │  │
    │  │ • Enlaces mesh  │  │ • Humedad       │  │ • PAN ID        │  │
    │  │ • Roles colores │  │ • Batería       │  │ • Dispositivos  │  │
    │  │ • Interactivo   │  │ • Movimiento    │  │ • Estado        │  │
    │  └─────────────────┘  └─────────────────┘  └─────────────────┘  │
    └─────────────────────────────────────────────────────────────────┘
```



## 📈 Datos generados

### Archivo CSV automático:
- **Nombre**: `sensor_data_YYYYMMDD_HHMMSS.csv`
- **Ubicación**: `pc_dashboard/`
- **Contenido**: timestamp, device_id, role, temperature, humidity, battery_level, motion_detected, light_level, led_status, rloc16

### Dashboard web en tiempo real:
- **URL**: http://localhost:5000
- **Actualización**: Cada 5 segundos
- **Características**: Topología interactiva, datos en vivo, estado de red


