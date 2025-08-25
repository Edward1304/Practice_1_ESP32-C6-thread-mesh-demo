import serial
import json
import csv
import time
from datetime import datetime
from flask import Flask, render_template, jsonify
from flask_socketio import SocketIO, emit
import threading
import os

app = Flask(__name__)
socketio = SocketIO(app, cors_allowed_origins="*")

class ThreadNetworkMonitor:
    def __init__(self, serial_port="/dev/ttyUSB0"):
        self.serial_port = serial_port
        self.latest_topology = {}
        self.csv_file = f"sensor_data_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
        self.init_csv()
        
    def init_csv(self):
        """Inicializar archivo CSV"""
        with open(self.csv_file, 'w', newline='') as file:
            writer = csv.writer(file)
            writer.writerow([
                'timestamp', 'device_id', 'role', 'temperature', 
                'humidity', 'battery_level', 'motion_detected', 
                'light_level', 'led_status', 'rloc16'
            ])
    
    def save_to_csv(self, device_data):
        """Guardar datos del dispositivo en CSV"""
        with open(self.csv_file, 'a', newline='') as file:
            writer = csv.writer(file)
            writer.writerow([
                datetime.now().isoformat(),
                device_data.get('device_id', ''),
                device_data.get('role', ''),
                device_data.get('temperature', ''),
                device_data.get('humidity', ''),
                device_data.get('battery_level', ''),
                device_data.get('motion_detected', ''),
                device_data.get('light_level', ''),
                device_data.get('led_status', ''),
                device_data.get('rloc16', '')
            ])
    
    def monitor_serial(self):
        """Monitorear puerto serie del Border Router"""
        try:
            # Detectar puerto automáticamente si no se especifica
            if not os.path.exists(self.serial_port):
                print(f"Puerto {self.serial_port} no encontrado. Buscando automáticamente...")
                for port in ["/dev/ttyUSB0", "/dev/ttyUSB1", "/dev/ttyACM0", "COM3", "COM4", "COM5"]:
                    if os.path.exists(port):
                        self.serial_port = port
                        break
                        
            ser = serial.Serial(self.serial_port, 115200, timeout=1)
            print(f"Conectado a {self.serial_port}")
            
            while True:
                if ser.in_waiting:
                    line = ser.readline().decode('utf-8').strip()
                    
                    if line.startswith("TOPOLOGY_DATA:"):
                        json_data = line.replace("TOPOLOGY_DATA:", "")
                        try:
                            topology = json.loads(json_data)
                            self.latest_topology = topology
                            
                            # Guardar datos de dispositivos en CSV
                            for device in topology.get('devices', []):
                                if device.get('role') != 'leader':  # No guardar border router
                                    self.save_to_csv(device)
                            
                            # Emitir a clientes web
                            socketio.emit('topology_update', topology)
                            
                            print(f"Topología actualizada: {len(topology.get('devices', []))} dispositivos")
                            
                        except json.JSONDecodeError as e:
                            print(f"Error parseando JSON: {e}")
                
                time.sleep(0.1)
                
        except Exception as e:
            print(f"Error en monitor serial: {e}")
            print("Verifique que el Border Router esté conectado por USB")
    
    def start_monitoring(self):
        """Iniciar monitoreo en hilo separado"""
        thread = threading.Thread(target=self.monitor_serial)
        thread.daemon = True
        thread.start()
        return thread

# Instancia global del monitor
monitor = ThreadNetworkMonitor()

@app.route('/')
def index():
    return render_template('dashboard.html')

@app.route('/api/topology')
def get_topology():
    return jsonify(monitor.latest_topology)

@app.route('/api/csv_data')
def get_csv_data():
    """Obtener últimos datos del CSV"""
    try:
        with open(monitor.csv_file, 'r') as file:
            lines = file.readlines()
            return jsonify({
                'total_records': len(lines) - 1,  # -1 por header
                'latest_records': [line.strip().split(',') for line in lines[-10:]]  # Últimos 10
            })
    except Exception as e:
        return jsonify({'error': str(e)})

@socketio.on('connect')
def handle_connect():
    print('Cliente conectado al dashboard')
    emit('topology_update', monitor.latest_topology)

if __name__ == '__main__':
    # Crear directorio de templates si no existe
    if not os.path.exists('templates'):
        os.makedirs('templates')
    
    # Iniciar monitoreo
    monitor.start_monitoring()
    
    print(f"Dashboard iniciado. Datos guardándose en: {monitor.csv_file}")
    print("Acceder a: http://localhost:5000")
    print("Presiona Ctrl+C para detener")
    
    # Iniciar servidor web
    try:
        socketio.run(app, host='0.0.0.0', port=5000, debug=False)
    except KeyboardInterrupt:
        print("\nDashboard detenido.")
