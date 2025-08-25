#!/bin/bash

echo "=========================================="
echo "  Thread Mesh Demo - ESP32-C6"
echo "=========================================="
echo ""

# Colores para output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}Verificando puertos USB...${NC}"

# Verificar puertos USB comunes
BORDER_ROUTER_PORT=""
for port in /dev/ttyUSB0 /dev/ttyUSB1 /dev/ttyUSB2 /dev/ttyACM0 /dev/ttyACM1; do
    if [ -e "$port" ]; then
        echo -e "${GREEN}✓ Puerto encontrado: $port${NC}"
        if [ -z "$BORDER_ROUTER_PORT" ]; then
            BORDER_ROUTER_PORT=$port
        fi
    fi
done

if [ -z "$BORDER_ROUTER_PORT" ]; then
    echo -e "${RED}✗ No se encontraron puertos USB. Verifique que el Border Router esté conectado.${NC}"
    echo "Puertos esperados: /dev/ttyUSB0, /dev/ttyACM0, etc."
    exit 1
fi

echo -e "${GREEN}✓ Usando puerto: $BORDER_ROUTER_PORT${NC}"
echo ""

# Verificar dependencias Python
echo -e "${BLUE}Verificando dependencias Python...${NC}"
cd pc_dashboard

if [ ! -d "venv" ]; then
    echo -e "${YELLOW}Creando entorno virtual...${NC}"
    python3 -m venv venv
fi

source venv/bin/activate

if [ ! -f "venv/lib/python*/site-packages/flask/__init__.py" ]; then
    echo -e "${YELLOW}Instalando dependencias...${NC}"
    pip install -r requirements.txt
fi

echo -e "${GREEN}✓ Dependencias listas${NC}"
echo ""

# Mostrar instrucciones
echo -e "${YELLOW}=========================================="
echo "  INSTRUCCIONES DE USO"
echo "==========================================${NC}"
echo ""
echo -e "${BLUE}1. Orden de encendido de ESP32:${NC}"
echo "   a) ESP32 #1 (Border Router) - ya conectado por USB"
echo "   b) ESP32 #2 (Router Sensor) - se conectará automáticamente"  
echo "   c) ESP32 #3 (End Device) - se conectará automáticamente"
echo ""
echo -e "${BLUE}2. Dashboard web:${NC}"
echo "   - Se abrirá automáticamente en: http://localhost:5000"
echo ""
echo -e "${BLUE}3. Datos CSV:${NC}"
echo "   - Se guardan automáticamente en: sensor_data_YYYYMMDD_HHMMSS.csv"
echo ""
echo -e "${BLUE}4. Para detener:${NC}"
echo "   - Presiona Ctrl+C"
echo ""

read -p "Presiona Enter para iniciar el dashboard..."

# Actualizar puerto en dashboard.py
sed -i "s|/dev/ttyUSB0|$BORDER_ROUTER_PORT|g" dashboard.py

echo ""
echo -e "${GREEN}🚀 Iniciando dashboard...${NC}"
echo -e "${YELLOW}Esperando datos del Border Router...${NC}"
echo ""

# Iniciar dashboard
python3 dashboard.py &
DASHBOARD_PID=$!

# Esperar un poco y abrir navegador
sleep 3
if command -v xdg-open > /dev/null; then
    xdg-open http://localhost:5000
elif command -v open > /dev/null; then
    open http://localhost:5000
else
    echo -e "${YELLOW}Abrir manualmente: http://localhost:5000${NC}"
fi

echo ""
echo -e "${GREEN}✓ Dashboard iniciado correctamente${NC}"
echo -e "${BLUE}Acceso web: http://localhost:5000${NC}"
echo ""
echo -e "${YELLOW}Presiona Ctrl+C para detener...${NC}"

# Esperar señal de interrupción
trap "echo -e '\n${RED}Deteniendo dashboard...${NC}'; kill $DASHBOARD_PID 2>/dev/null; exit 0" INT

wait $DASHBOARD_PID
