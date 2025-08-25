// Thread Network Monitor - JavaScript

// Variables globales
const socket = io();
const svg = d3.select("#network-graph");
const width = 600, height = 400;

// Configuración de la simulación D3.js
let simulation = d3.forceSimulation()
    .force("link", d3.forceLink().id(d => d.device_id).distance(120))
    .force("charge", d3.forceManyBody().strength(-400))
    .force("center", d3.forceCenter(width / 2, height / 2))
    .force("collision", d3.forceCollide().radius(30));

/**
 * Actualiza la topología completa con nuevos datos
 * @param {Object} data - Datos de topología del servidor
 */
function updateTopology(data) {
    // Actualizar indicadores de estado
    document.getElementById('connection-status').textContent = '🟢';
    document.getElementById('connection-status').style.color = '#2ed573';
    document.getElementById('device-count').textContent = data.devices ? data.devices.length : 0;
    document.getElementById('last-update').textContent = new Date().toLocaleTimeString();
    
    // Actualizar información de red
    const networkInfo = data.network_info || {};
    document.getElementById('net-name').textContent = networkInfo.network_name || 'N/A';
    document.getElementById('net-channel').textContent = networkInfo.channel || 'N/A';
    document.getElementById('net-panid').textContent = networkInfo.panid ? 
        '0x' + networkInfo.panid.toString(16).toUpperCase() : 'N/A';
    
    // Actualizar lista de dispositivos
    updateDeviceList(data.devices || []);
    
    // Actualizar visualización D3
    updateD3Topology(data);
    
    // Actualizar contador CSV
    updateCSVCounter();
}

/**
 * Actualiza la lista de dispositivos en el panel lateral
 * @param {Array} devices - Array de dispositivos
 */
function updateDeviceList(devices) {
    const deviceList = document.getElementById('device-list');
    deviceList.innerHTML = '';
    
    devices.forEach(device => {
        const isOnline = (Date.now()/1000 - device.last_seen) < 120;
        const card = document.createElement('div');
        card.className = `device-card ${isOnline ? '' : 'offline'}`;
        
        let deviceInfo = `
            <div style="display: flex; justify-content: space-between; align-items: center;">
                <strong>${device.device_id.replace('_', ' ')}</strong>
                <span style="background: ${getRoleColor(device.role)}; color: white; padding: 2px 8px; border-radius: 12px; font-size: 0.8em;">
                    ${device.role}
                </span>
            </div>
            <small style="color: #666;">RLOC: ${device.rloc16 || 'N/A'}</small><br>
        `;
        
        // Agregar datos de sensores específicos
        if (device.temperature !== undefined) {
            deviceInfo += `🌡️ ${device.temperature.toFixed(1)}°C &nbsp;`;
        }
        if (device.humidity !== undefined) {
            deviceInfo += `💧 ${device.humidity}% &nbsp;`;
        }
        if (device.battery_level !== undefined) {
            const batteryIcon = device.battery_level > 50 ? '🔋' : '🪫';
            deviceInfo += `${batteryIcon} ${device.battery_level}% &nbsp;`;
        }
        if (device.motion_detected !== undefined) {
            deviceInfo += `🚶 ${device.motion_detected ? 'Movimiento' : 'Quieto'} &nbsp;`;
        }
        if (device.light_level !== undefined) {
            deviceInfo += `💡 ${device.light_level}% &nbsp;`;
        }
        if (device.led_status !== undefined) {
            deviceInfo += `💡 LED ${device.led_status ? 'ON' : 'OFF'} &nbsp;`;
        }
        
        card.innerHTML = deviceInfo;
        deviceList.appendChild(card);
    });
}

/**
 * Obtiene el color según el rol del dispositivo
 * @param {string} role - Rol del dispositivo
 * @returns {string} Color hexadecimal
 */
function getRoleColor(role) {
    switch(role) {
        case 'leader': return '#ff4757';
        case 'router': return '#3742fa';
        case 'end_device': return '#2ed573';
        default: return '#666';
    }
}

/**
 * Actualiza la visualización D3.js de la topología
 * @param {Object} data - Datos de topología
 */
function updateD3Topology(data) {
    const nodes = data.devices || [];
    const links = data.connections || [];
    
    // Limpiar SVG
    svg.selectAll("*").remove();
    
    // Crear enlaces
    const linkElements = svg.selectAll(".link")
        .data(links)
        .enter()
        .append("line")
        .attr("class", "link");
    
    // Crear nodos
    const nodeElements = svg.selectAll(".node")
        .data(nodes)
        .enter()
        .append("circle")
        .attr("class", d => `node ${d.role}`)
        .attr("r", d => d.role === "leader" ? 25 : d.role === "router" ? 20 : 15)
        .call(d3.drag()
            .on("start", dragstarted)
            .on("drag", dragged)
            .on("end", dragended))
        .on("mouseover", showTooltip)
        .on("mouseout", hideTooltip);
    
    // Etiquetas
    const textElements = svg.selectAll(".label")
        .data(nodes)
        .enter()
        .append("text")
        .attr("class", "label")
        .attr("text-anchor", "middle")
        .attr("dy", 4)
        .style("font-size", "10px")
        .style("font-weight", "bold")
        .style("fill", "white")
        .style("pointer-events", "none")
        .text(d => d.device_id.replace('_', ' ').substr(0, 10));
    
    // Actualizar simulación
    simulation.nodes(nodes);
    simulation.force("link").links(links);
    simulation.alpha(0.3).restart();
    
    // Configurar tick de la simulación
    simulation.on("tick", () => {
        linkElements
            .attr("x1", d => {
                const source = nodes.find(n => n.device_id === d.source);
                return source ? source.x : 0;
            })
            .attr("y1", d => {
                const source = nodes.find(n => n.device_id === d.source);
                return source ? source.y : 0;
            })
            .attr("x2", d => {
                const target = nodes.find(n => n.device_id === d.target);
                return target ? target.x : 0;
            })
            .attr("y2", d => {
                const target = nodes.find(n => n.device_id === d.target);
                return target ? target.y : 0;
            });
        
        nodeElements
            .attr("cx", d => d.x)
            .attr("cy", d => d.y);
        
        textElements
            .attr("x", d => d.x)
            .attr("y", d => d.y);
    });
}

/**
 * Actualiza el contador de registros CSV
 */
function updateCSVCounter() {
    fetch('/api/csv_data')
        .then(response => response.json())
        .then(csvData => {
            document.getElementById('csv-records').textContent = csvData.total_records || 0;
        })
        .catch(err => console.error('Error fetching CSV data:', err));
}

/**
 * Muestra tooltip para un nodo
 */
function showTooltip(event, d) {
    const tooltip = d3.select("body").append("div")
        .attr("class", "node-tooltip")
        .style("opacity", 0);
    
    let tooltipContent = `<strong>${d.device_id}</strong><br/>`;
    tooltipContent += `Rol: ${d.role}<br/>`;
    tooltipContent += `RLOC16: ${d.rloc16 || 'N/A'}<br/>`;
    
    if (d.temperature !== undefined) {
        tooltipContent += `Temperatura: ${d.temperature.toFixed(1)}°C<br/>`;
    }
    if (d.battery_level !== undefined) {
        tooltipContent += `Batería: ${d.battery_level}%<br/>`;
    }
    
    tooltip.html(tooltipContent)
        .style("left", (event.pageX + 10) + "px")
        .style("top", (event.pageY - 10) + "px")
        .transition()
        .duration(200)
        .style("opacity", 1);
}

/**
 * Oculta tooltip
 */
function hideTooltip() {
    d3.selectAll(".node-tooltip").remove();
}

// Funciones de drag para D3.js
function dragstarted(event, d) {
    if (!event.active) simulation.alphaTarget(0.3).restart();
    d.fx = d.x;
    d.fy = d.y;
}

function dragged(event, d) {
    d.fx = event.x;
    d.fy = event.y;
}

function dragended(event, d) {
    if (!event.active) simulation.alphaTarget(0);
    d.fx = null;
    d.fy = null;
}

/**
 * Inicializa el dashboard
 */
function initDashboard() {
    console.log('Dashboard Thread Network inicializado');
    
    // Solicitar estado inicial
    setTimeout(() => {
        fetch('/api/topology')
            .then(response => response.json())
            .then(data => {
                if (Object.keys(data).length > 0) {
                    updateTopology(data);
                }
            })
            .catch(err => console.error('Error cargando datos iniciales:', err));
    }, 1000);
}

// Event listeners para WebSocket
socket.on('topology_update', updateTopology);

socket.on('connect', () => {
    console.log('Conectado al servidor WebSocket');
    document.getElementById('connection-status').textContent = '🟢';
    document.getElementById('connection-status').style.color = '#2ed573';
});

socket.on('disconnect', () => {
    console.log('Desconectado del servidor WebSocket');
    document.getElementById('connection-status').textContent = '🔴';
    document.getElementById('connection-status').style.color = '#ff4757';
});

socket.on('error', (error) => {
    console.error('Error WebSocket:', error);
    document.getElementById('connection-status').textContent = '⚠️';
    document.getElementById('connection-status').style.color = '#ffa726';
});

// Inicializar cuando el DOM esté listo
document.addEventListener('DOMContentLoaded', initDashboard);
