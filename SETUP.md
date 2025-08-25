# Guía de Compilación y Configuración
**Autor:** Edward Fabian Goyeneche Velandia  
**Universidad:** Universidad Nacional de Colombia - Sede Manizales  
**Grupo:** Percepción de Control Inteligente  
**Asignatura:** Desarrollo de Sistemas IoT  
**Período:** 2025-II  


## Preparación del entorno

### 1. Configurar ESP-IDF (si no está configurado):
```bash
cd ~
git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32c6
. ./export.sh
```

### 2. Agregar a ~/.bashrc (opcional):
```bash
echo 'alias get_idf=". $HOME/esp-idf/export.sh"' >> ~/.bashrc
source ~/.bashrc
```

## Compilación de proyectos

### Proyecto 1: Border Router (ESP32 #1)

```bash
cd border_router

# Configurar target
idf.py set-target esp32c6

# IMPORTANTE: Configurar WiFi
idf.py menuconfig
# Ir a: main -> Edit WiFi SSID and Password
# O editar directamente en main/main.c las líneas:
# #define WIFI_SSID "WIFI_SSID"  
# #define WIFI_PASSWORD "TWIFI_PASSWORD"

# Compilar
idf.py build

# Flashear (conectar ESP32 #1 por USB)
idf.py flash

# Monitorear (opcional)
idf.py monitor
```

### Proyecto 2: Router Sensor (ESP32 #2)

```bash
cd ../router_sensor

# Configurar target
idf.py set-target esp32c6

# Compilar
idf.py build

# Flashear (conectar ESP32 #2 por USB)
idf.py flash

# Monitorear (opcional)  
idf.py monitor
```

### Proyecto 3: End Device (ESP32 #3)

```bash
cd ../end_device

# Configurar target
idf.py set-target esp32c6

# Compilar
idf.py build

# Flashear (conectar ESP32 #3 por USB)
idf.py flash

# Monitorear (opcional)
idf.py monitor
```

## Configuración de menuconfig

Para cada proyecto, ejecutar `idf.py menuconfig` y verificar:

### Thread Configuration:
- Component config → OpenThread → ✓ Enable OpenThread
- Component config → IEEE 802.15.4 → ✓ Enable IEEE 802.15.4

### WiFi Configuration (solo Border Router):
- Component config → Wi-Fi → ✓ Enable WiFi

### Partition Table:
- Partition Table → Partition table type → Custom partition table CSV
- O usar: Single factory app, no OTA

## Troubleshooting

### Error de compilación:
```bash
# Limpiar build
idf.py fullclean
idf.py build
```

### Error de puerto:
```bash
# Verificar puerto
ls /dev/ttyUSB* /dev/ttyACM*

# Cambiar puerto si es necesario
idf.py -p /dev/ttyUSB1 flash
```

### Error de permisos:
```bash
# Agregar usuario al grupo dialout
sudo usermod -a -G dialout $USER
# Logout y login nuevamente
```

## Orden de operación

1. **Flashear todos los ESP32** (pueden estar desconectados)
2. **Encender Border Router** (ESP32 #1) - debe conectarse a WiFi
3. **Encender Router** (ESP32 #2) - se conecta a Thread network
4. **Encender End Device** (ESP32 #3) - se conecta como child
5. **Iniciar Dashboard** en PC:
   ```bash
   ./start_demo.sh
   ```

## Notas importantes

- Solo el **Border Router** necesita estar conectado al PC por USB durante la demo
- Los otros ESP32 pueden alimentarse con cualquier fuente USB
- La red Thread se forma automáticamente
- Los datos aparecen en el dashboard web en ~30 segundos
- El archivo CSV se crea automáticamente
