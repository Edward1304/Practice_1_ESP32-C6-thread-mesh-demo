# PC Dashboard - Thread Network Monitor

**🌐 Sistema de monitoreo y visualización modular para la red Thread mesh ESP32-C6**

##  Función del dashboard

El Dashboard PC es el **centro de control y visualización** de la práctica Thread mesh:
- **Monitor Serial**: Lee datos del Border Router via USB
- **Servidor Web**: Proporciona interfaz web en tiempo real  
- **Almacenamiento**: Guarda datos automáticamente en CSV
- **Visualización**: Topología interactiva y métricas en vivo
- **Arquitectura Modular**: Separación clara entre HTML, CSS y JavaScript




##  Arquitectura del sistema

```
┌─────────────────────────────────────────────────────────────────┐
│                      PC DASHBOARD                               │
│                                                                 │
│  ┌─────────────────┐   ┌─────────────────┐   ┌─────────────────┐│
│  │ Serial Monitor  │   │ Flask Server    │   │ Static Files    ││
│  │ (dashboard.py)  │   │ (dashboard.py)  │   │ (css/js/html)   ││
│  │                 │   │                 │   │                 ││
│  │ • Puerto USB    │◄─►│ • WebSocket     │◄─►│ • Modular       ││
│  │ • JSON Parser   │   │ • Templates     │   │ • Responsive    ││
│  │ • CSV Writer    │   │ • API REST      │   │ • Maintainable  ││
│  └─────────────────┘   └─────────────────┘   └─────────────────┘│
│           ▲                       │                             │
│           │                       ▼                             │
│  ┌─────────────────────────────────────────────────────────────┐ │
│  │ ESP32 Border Router → USB Serial → JSON Data Stream        │ │
│  └─────────────────────────────────────────────────────────────┘ │
│                                   │                             │
└───────────────────────────────────┼─────────────────────────────┘
                                    │ HTTP + WebSocket + Static
                                    ▼
┌─────────────────────────────────────────────────────────────────┐
│               NAVEGADOR WEB (Front)                  │
│                 http://localhost:5000                           │
│                                                                 │
│  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐ │
│  │ dashboard.html  │  │ styles.css      │  │ dashboard.js    │ │
│  │ (Estructura)    │  │ (Estilos)       │  │ (Funcionalidad) │ │
│  │                 │  │                 │  │                 │ │
│  │ • HTML5         │  │ • CSS Grid      │  │ • D3.js         │ │
│  │ • Semántico     │  │ • Flexbox       │  │ • Socket.IO     │ │
│  │ • Accessibility │  │ • Responsive    │  │ • ES6 Modules   │ │
│  │ • Clean markup  │  │ • Modern UI     │  │ • Event handling│ │
│  └─────────────────┘  └─────────────────┘  └─────────────────┘ │
└─────────────────────────────────────────────────────────────────┘
```

##  Instalación y configuración

### Prerrequisitos:
```bash
# Python 3.7+ required
python3 --version

# Acceso a puerto serial (Linux)
sudo usermod -a -G dialout $USER
# Logout y login para aplicar cambios
```

### Instalación automática:
```bash
cd pc_dashboard

# Método 1: Script automatizado (recomendado)
cd ..
./start_demo.sh  # Configura todo automáticamente

# Método 2: Manual
python3 -m venv venv
source venv/bin/activate
pip install -r requirements.txt
python dashboard.py
```

### Configuración de puerto:
```python
# En dashboard.py, línea 12:
def __init__(self, serial_port="/dev/ttyUSB0"):  # ← Cambiar si necesario
# Linux: /dev/ttyUSB0, /dev/ttyUSB1, /dev/ttyACM0
# Windows: COM3, COM4, COM5

```


##  Componentes técnicos

### 1. Backend Flask (dashboard.py)
```python
# Configuración estática automática
app = Flask(__name__)
# Flask sirve automáticamente:
# static/css/*.css   → /static/css/
# static/js/*.js     → /static/js/  
# templates/*.html   → render_template()

# Endpoints principales:
@app.route('/')                    # Renderiza dashboard.html
@app.route('/api/topology')        # API REST para datos actuales  
@app.route('/api/csv_data')        # API REST para estadísticas CSV

# WebSocket tiempo real:
@socketio.on('connect')            # Cliente se conecta
socketio.emit('topology_update')  # Envía datos a clientes
```

### 2. Manejo de archivos estáticos
```python
# Flask automáticamente sirve:
# {{ url_for('static', filename='css/styles.css') }}
# → http://localhost:5000/static/css/styles.css

# {{ url_for('static', filename='js/dashboard.js') }}
# → http://localhost:5000/static/js/dashboard.js

# Caching automático en producción
app.config['SEND_FILE_MAX_AGE_DEFAULT'] = 300  # 5 minutos
```

### 3. Responsive Design System
```css
/* Sistema de breakpoints */
/* Mobile First approach */
.container { 
    /* Base: Mobile layout */ 
}

@media (min-width: 768px) { 
    /* Tablet layout */ 
}

@media (min-width: 1024px) { 
    /* Desktop layout */ 
}

@media (min-width: 1440px) { 
    /* Large desktop layout */ 
}
```

##  Datos procesados

### Entrada (del Border Router):
```json
TOPOLOGY_DATA:{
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
      "role": "router", 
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
    {"source": "border_router", "target": "router_sensor"},
    {"source": "border_router", "target": "end_device_motion"}
  ]
}
```

### Salida CSV automática:
```csv
timestamp,device_id,role,temperature,humidity,battery_level,motion_detected,light_level,led_status,rloc16
2025-08-24T10:30:45,router_sensor,router,25.7,65,87,,42,true,0x1000
2025-08-24T10:30:50,end_device_motion,end_device,22.1,,73,true,42,,0x1001
2025-08-24T10:31:00,router_sensor,router,26.2,68,85,,45,false,0x1000
```



##  Flujo de datos en tiempo real

```mermaid
sequenceDiagram
    participant ESP as ESP32 Border Router
    participant PY as Python Flask  
    participant STATIC as Static Files
    participant WS as WebSocket
    participant WEB as Browser
    participant CSV as CSV Storage
    
    Note over ESP: Cada 5 segundos
    ESP->>PY: USB Serial<br/>TOPOLOGY_DATA:{...json...}
    
    PY->>PY: Parse JSON data
    PY->>CSV: Save to timestamped CSV
    PY->>WS: Emit 'topology_update'
    
    WS->>WEB: Real-time data push
    
    Note over WEB: Frontend processing
    WEB->>STATIC: Load dashboard.js functions
    WEB->>WEB: updateTopology(data)
    WEB->>WEB: updateD3Topology() 
    WEB->>WEB: updateDeviceList()
    
    Note over WEB: Visual updates
    WEB->>WEB: Re-render D3.js graph
    WEB->>STATIC: Apply styles.css animations
    WEB->>WEB: Update device cards
    
    Note over WEB: User sees changes instantly
```


**Documentación adicional:**
- [Flask Static Files](https://flask.palletsprojects.com/en/2.0.x/tutorial/static/)
- [D3.js Documentation](https://d3js.org/)
- [Socket.IO Client API](https://socket.io/docs/v4/client-api/)
- [CSS Grid Layout](https://developer.mozilla.org/en-US/docs/Web/CSS/CSS_Grid_Layout)
