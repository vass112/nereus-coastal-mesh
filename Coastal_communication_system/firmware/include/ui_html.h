#pragma once

const char UI_HTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en" data-theme="dark">

<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
    <title>Nereus | Coastal Mesh</title>
    <style>
        :root[data-theme="dark"] {
            --bg-base: #020813;
            --surface-1: #0A1628;
            --surface-2: #122238;
            --text-primary: #F0F4F8;
            --text-secondary: #8A9CB0;
            --accent: #00E5FF;
            --accent-dim: rgba(0, 229, 255, 0.15);
            --danger: #FF3B30;
            --success: #32D74B;
            --border: rgba(255, 255, 255, 0.1);
        }

        :root[data-theme="light"] {
            --bg-base: #F0F4F8;
            --surface-1: #FFFFFF;
            --surface-2: #E2E8F0;
            --text-primary: #0F172A;
            --text-secondary: #475569;
            --accent: #0284C7;
            --accent-dim: rgba(2, 132, 199, 0.15);
            --danger: #DC2626;
            --success: #16A34A;
            --border: rgba(0, 0, 0, 0.15);
        }

        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
            -webkit-tap-highlight-color: transparent;
            touch-action: manipulation;
        }

        body {
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
            background: var(--bg-base);
            color: var(--text-primary);
            height: 100vh;
            display: flex;
            flex-direction: column;
            overflow: hidden;
            transition: background-color 0.3s, color 0.3s;
        }

        /* Header */
        header {
            background: var(--surface-1);
            border-bottom: 1px solid var(--border);
            padding: 12px 16px;
            display: flex;
            flex-direction: column;
            gap: 10px;
            z-index: 10;
        }

        .header-top {
            display: flex;
            justify-content: space-between;
            align-items: center;
        }

        .brand-node {
            font-size: 1.2rem;
            font-weight: 800;
            display: flex;
            align-items: center;
            gap: 8px;
        }

        .theme-toggle {
            background: var(--surface-2);
            border: 1px solid var(--border);
            color: var(--text-primary);
            padding: 8px 12px;
            border-radius: 8px;
            font-size: 0.85rem;
            font-weight: 700;
            cursor: pointer;
        }

        .hardware-metrics {
            display: flex;
            gap: 10px;
            background: var(--surface-2);
            padding: 10px;
            border-radius: 10px;
            justify-content: center;
        }

        .metric {
            display: flex;
            align-items: center;
            gap: 6px;
            font-size: 0.85rem;
            font-weight: 600;
        }

        /* Connection status indicator */
        .conn-dot {
            width: 10px;
            height: 10px;
            border-radius: 50%;
            display: inline-block;
        }

        .conn-dot.online {
            background: var(--success);
            box-shadow: 0 0 8px var(--success);
        }

        .conn-dot.offline {
            background: var(--danger);
            box-shadow: 0 0 8px var(--danger);
        }

        /* SOS Slider */
        .sos-container {
            position: relative;
            background: rgba(255, 59, 48, 0.1);
            border: 1px solid rgba(255, 59, 48, 0.3);
            border-radius: 30px;
            height: 54px;
            display: flex;
            align-items: center;
            justify-content: center;
            overflow: hidden;
        }

        .sos-text {
            color: var(--danger);
            font-weight: 800;
            letter-spacing: 2px;
            font-size: 0.95rem;
            pointer-events: none;
        }

        .sos-slider {
            position: absolute;
            left: 4px;
            top: 4px;
            height: 46px;
            width: 46px;
            border-radius: 23px;
            background: linear-gradient(135deg, #FF3B30, #D11107);
            display: flex;
            align-items: center;
            justify-content: center;
            cursor: grab;
            box-shadow: 0 2px 10px rgba(255, 59, 48, 0.5);
            transition: left 0.1s;
        }

        /* Tabs */
        .tab-bar {
            display: flex;
            background: var(--surface-1);
            border-bottom: 1px solid var(--border);
        }

        .tab {
            flex: 1;
            text-align: center;
            padding: 14px 0;
            color: var(--text-secondary);
            font-size: 0.85rem;
            font-weight: 700;
            cursor: pointer;
            border-bottom: 3px solid transparent;
        }

        .tab.active {
            color: var(--accent);
            border-bottom-color: var(--accent);
            background: var(--accent-dim);
        }

        /* Views */
        main {
            flex: 1;
            display: flex;
            flex-direction: column;
            overflow: hidden;
        }

        .view-panel {
            display: none;
            flex-direction: column;
            height: 100%;
            overflow-y: auto;
            padding: 16px;
        }

        .view-panel.active {
            display: flex;
        }

        /* Chat */
        .chat-history {
            flex: 1;
            display: flex;
            flex-direction: column;
            gap: 14px;
            overflow-y: auto;
            padding-bottom: 16px;
        }

        .msg-bubble {
            max-width: 85%;
            padding: 14px 16px;
            border-radius: 12px;
            font-size: 1rem;
            line-height: 1.4;
        }

        .msg-in {
            background: var(--surface-2);
            align-self: flex-start;
            border-top-left-radius: 2px;
        }

        .msg-out {
            background: var(--accent-dim);
            border: 1px solid rgba(0, 229, 255, 0.3);
            align-self: flex-end;
            border-top-right-radius: 2px;
        }

        .msg-sos {
            background: rgba(255, 59, 48, 0.15);
            border: 1px solid var(--danger);
            align-self: flex-start;
            border-top-left-radius: 2px;
        }

        .msg-header {
            display: flex;
            justify-content: space-between;
            margin-bottom: 6px;
            font-size: 0.8rem;
            font-weight: 700;
        }

        .msg-in .msg-header {
            color: var(--accent);
        }

        .msg-sos .msg-header {
            color: var(--danger);
        }

        .msg-out .msg-header {
            color: var(--text-secondary);
        }

        .msg-status {
            font-size: 0.75rem;
            text-align: right;
            margin-top: 8px;
            font-weight: 600;
        }

        .s-routing {
            color: #FFD60A;
        }

        .s-delivered {
            color: var(--success);
        }

        .s-failed {
            color: var(--danger);
        }

        /* Quick Taps */
        .quick-taps {
            display: flex;
            gap: 10px;
            overflow-x: auto;
            padding-bottom: 12px;
            scrollbar-width: none;
            margin-top: auto;
        }

        .quick-taps::-webkit-scrollbar {
            display: none;
        }

        .chip {
            background: var(--surface-2);
            border: 1px solid var(--border);
            padding: 10px 16px;
            border-radius: 20px;
            white-space: nowrap;
            font-size: 0.9rem;
            font-weight: 600;
            color: var(--text-primary);
            cursor: pointer;
        }

        .input-bar {
            display: flex;
            gap: 12px;
            background: var(--surface-1);
            padding: 12px;
            border-top: 1px solid var(--border);
        }

        .input-bar input {
            flex: 1;
            background: var(--surface-2);
            border: 1px solid var(--border);
            color: var(--text-primary);
            padding: 16px;
            border-radius: 24px;
            font-size: 1.1rem;
            outline: none;
        }

        .send-btn {
            background: var(--accent);
            color: var(--surface-1);
            border: none;
            width: 54px;
            height: 54px;
            border-radius: 27px;
            font-weight: bold;
            display: flex;
            align-items: center;
            justify-content: center;
            cursor: pointer;
        }

        /* Map */
        .weather-alert {
            background: rgba(255, 214, 10, 0.15);
            border-left: 4px solid #FFD60A;
            padding: 16px;
            border-radius: 8px;
            margin-bottom: 16px;
        }

        .weather-alert h4 {
            color: #FFD60A;
            margin-bottom: 4px;
        }

        .weather-alert p {
            font-size: 0.9rem;
            line-height: 1.4;
        }

        .map-mock {
            background: var(--surface-2);
            border-radius: 12px;
            height: 250px;
            border: 1px solid var(--border);
            display: flex;
            align-items: center;
            justify-content: center;
            position: relative;
            margin-bottom: 16px;
            background-image: linear-gradient(rgba(255, 255, 255, 0.05) 1px, transparent 1px), linear-gradient(90deg, rgba(255, 255, 255, 0.05) 1px, transparent 1px);
            background-size: 20px 20px;
        }

        .geofence {
            position: absolute;
            top: 20px;
            left: 20px;
            border: 2px dashed var(--danger);
            background: rgba(220, 38, 38, 0.1);
            padding: 10px;
            font-size: 0.75rem;
            color: var(--danger);
            font-weight: bold;
        }

        /* Logbook */
        .form-group {
            display: flex;
            flex-direction: column;
            gap: 8px;
            margin-bottom: 20px;
        }

        .form-group label {
            font-weight: 700;
            color: var(--text-secondary);
            font-size: 0.95rem;
            text-transform: uppercase;
        }

        .form-select,
        .form-input {
            background: var(--surface-2);
            border: 1px solid var(--border);
            color: var(--text-primary);
            padding: 18px 16px;
            border-radius: 12px;
            font-size: 1.1rem;
            width: 100%;
            outline: none;
            -webkit-appearance: none;
        }

        .btn-large {
            background: var(--accent);
            color: var(--surface-1);
            padding: 18px;
            border: none;
            border-radius: 12px;
            font-weight: 800;
            font-size: 1.1rem;
            text-transform: uppercase;
            width: 100%;
            margin-top: 10px;
            cursor: pointer;
        }

        /* Neighbor list */
        .neighbor-item {
            display: flex;
            justify-content: space-between;
            align-items: center;
            background: var(--surface-2);
            padding: 12px;
            border-radius: 8px;
            margin-bottom: 8px;
        }

        .neighbor-id {
            font-weight: 700;
            font-family: monospace;
            font-size: 1rem;
        }

        .neighbor-rssi {
            color: var(--accent);
            font-size: 0.85rem;
            font-weight: 600;
        }
    </style>
</head>

<body>

    <header>
        <div class="header-top">
            <div class="brand-node">
                <span class="conn-dot offline" id="connDot"></span>
                <span id="nodeLabel">NEREUS NODE</span>
            </div>
            <button class="theme-toggle" onclick="toggleTheme()">☀️ DAY</button>
        </div>
        <div class="hardware-metrics">
            <div class="metric"><span id="connStatus">⏳ Connecting...</span></div>
            <div class="metric">⛴️ <span id="neighborCount">0</span> Nodes</div>
        </div>
        <div class="sos-container" id="sos-container">
            <div class="sos-text" id="sos-label">SLIDE TO SOS ➔</div>
            <div class="sos-slider" id="sos-slider">!</div>
        </div>
    </header>

    <div class="tab-bar">
        <div class="tab active" onclick="switchTab('comms')">COMMS</div>
        <div class="tab" onclick="switchTab('map')">MAP</div>
        <div class="tab" onclick="switchTab('fleet')">FLEET</div>
        <div class="tab" onclick="switchTab('logbook')">LOG</div>
    </div>

    <main>
        <!-- COMMS -->
        <div id="view-comms" class="view-panel active">
            <div class="chat-history" id="chatWindow"></div>
            <div class="quick-taps">
                <div class="chip" onclick="fillInput('Need assistance')">Need assistance</div>
                <div class="chip" onclick="fillInput('Engine failure')">Engine failure</div>
                <div class="chip" onclick="fillInput('Heading to port')">Heading to port</div>
                <div class="chip" onclick="fillInput('Catch secured')">Catch secured</div>
            </div>
        </div>

        <!-- MAP -->
        <div id="view-map" class="view-panel">
            <div class="weather-alert">
                <h4>⚠️ Weather warnings will appear here</h4>
                <p>Alerts received from Shore Gateway via LoRa mesh are displayed in real-time.</p>
            </div>
            <div class="map-mock">
                <div class="geofence">⚠ INTL BORDER</div>
                <div
                    style="position:absolute;top:50%;left:50%;width:16px;height:16px;background:var(--accent);border-radius:50%;box-shadow:0 0 10px var(--accent);">
                </div>
            </div>
        </div>

        <!-- FLEET (Neighbor Table) -->
        <div id="view-fleet" class="view-panel">
            <h3 style="margin-bottom:16px;color:var(--accent);">Active Mesh Neighbors</h3>
            <div id="neighborList">
                <p style="color:var(--text-secondary);">Listening for HELLO beacons...</p>
            </div>
        </div>

        <!-- LOGBOOK -->
        <div id="view-logbook" class="view-panel">
            <h3 style="margin-bottom:20px;color:var(--accent);">E-Logbook (Offline)</h3>
            <div class="form-group">
                <label>Fish Species</label>
                <select class="form-select" id="logSpecies">
                    <option>Sardine</option>
                    <option>Mackerel</option>
                    <option>Tuna</option>
                    <option>Pomfret</option>
                    <option>Prawns</option>
                </select>
            </div>
            <div class="form-group">
                <label>Estimated Weight (KG)</label>
                <input type="number" class="form-input" id="logWeight" placeholder="e.g. 500" inputmode="numeric">
            </div>
            <button class="btn-large" id="logBtn" onclick="saveLog()">Save Catch Record</button>
        </div>
    </main>

    <div class="input-bar" id="inputBar">
        <input type="text" id="msgInput" placeholder="Message all nodes..." autocomplete="off">
        <button class="send-btn" onclick="sendMessage()">➔</button>
    </div>

    <script>
        // ═══════════════════════════════════════════════════
        //  NEREUS WebSocket Client — Real ESP32 Communication
        // ═══════════════════════════════════════════════════

        let ws = null;
        let myNodeId = 0;
        let msgTracker = {}; // Track outgoing message IDs for status updates

        // ── WebSocket Connection ──
        function connectWS() {
            // When served from ESP32, host is 192.168.4.1
            // When testing locally, fallback to current host
            const host = location.hostname || '192.168.4.1';
            const url = 'ws://' + host + '/ws';

            console.log('[WS] Connecting to ' + url);
            ws = new WebSocket(url);

            ws.onopen = function () {
                console.log('[WS] Connected!');
                document.getElementById('connDot').className = 'conn-dot online';
                document.getElementById('connStatus').innerText = '📶 Connected';
                // Request current status
                ws.send(JSON.stringify({ action: 'status' }));
            };

            ws.onclose = function () {
                console.log('[WS] Disconnected. Reconnecting in 3s...');
                document.getElementById('connDot').className = 'conn-dot offline';
                document.getElementById('connStatus').innerText = '⏳ Reconnecting...';
                setTimeout(connectWS, 3000);
            };

            ws.onerror = function () {
                console.log('[WS] Error');
                ws.close();
            };

            ws.onmessage = function (evt) {
                console.log('[WS] Received:', evt.data);
                try {
                    const data = JSON.parse(evt.data);
                    handleWSEvent(data);
                } catch (e) {
                    console.error('[WS] Parse error:', e);
                }
            };
        }

        // ── Handle incoming WebSocket events from ESP32 ──
        function handleWSEvent(data) {
            switch (data.event) {
                case 'init':
                    // Initial handshake from ESP32
                    myNodeId = data.nodeId;
                    document.getElementById('nodeLabel').innerText = 'NEREUS_' + myNodeId.toString(16).toUpperCase().padStart(4, '0');
                    document.getElementById('neighborCount').innerText = data.neighbors || 0;
                    break;

                case 'status':
                    // Status update
                    if (data.nodeId) myNodeId = data.nodeId;
                    if (data.neighbors !== undefined) {
                        document.getElementById('neighborCount').innerText = data.neighbors;
                    }
                    break;

                case 'message':
                    // Incoming message from another node via LoRa
                    addIncomingMessage(data.from, data.payload, data.rssi);
                    // Vibrate phone on new message
                    if (navigator.vibrate) navigator.vibrate(200);
                    break;

                case 'sos_received':
                    // Another boat sent SOS!
                    addSOSMessage(data.from, data.payload, data.rssi);
                    if (navigator.vibrate) navigator.vibrate([300, 100, 300, 100, 300]);
                    break;

                case 'msg_status':
                    // Delivery status update for our outgoing message
                    updateMsgStatus(data.msgId, data.status);
                    break;

                case 'neighbors':
                    // Neighbor table update
                    renderNeighborList(data.list);
                    break;
            }
        }

        // ── Chat Functions ──
        const chat = document.getElementById('chatWindow');
        const msgInput = document.getElementById('msgInput');

        function getTime() {
            return new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
        }

        function addIncomingMessage(fromId, text, rssi) {
            const fromHex = '0x' + fromId.toString(16).toUpperCase().padStart(4, '0');
            const rssiStr = rssi ? ' (RSSI: ' + rssi.toFixed(0) + ')' : '';

            // Check if it's an SOS message
            if (typeof text === 'string' && text.startsWith('SOS|')) {
                addSOSMessage(fromId, text, rssi);
                return;
            }

            chat.insertAdjacentHTML('beforeend',
                '<div class="msg-bubble msg-in">' +
                '<div class="msg-header"><span>NODE ' + fromHex + rssiStr + '</span><span>' + getTime() + '</span></div>' +
                escapeHtml(text) +
                '</div>'
            );
            chat.scrollTop = chat.scrollHeight;
            // Switch to comms tab if not already there
            switchTab('comms');
        }

        function addSOSMessage(fromId, text, rssi) {
            const fromHex = '0x' + fromId.toString(16).toUpperCase().padStart(4, '0');
            let coords = text;
            if (typeof text === 'string' && text.startsWith('SOS|')) {
                const parts = text.split('|');
                coords = 'LAT: ' + parts[1] + ' LON: ' + parts[2];
            }

            chat.insertAdjacentHTML('beforeend',
                '<div class="msg-bubble msg-sos">' +
                '<div class="msg-header"><span>🚨 SOS FROM NODE ' + fromHex + '</span><span>' + getTime() + '</span></div>' +
                '⚠️ EMERGENCY DISTRESS SIGNAL<br>' + escapeHtml(coords) +
                '</div>'
            );
            chat.scrollTop = chat.scrollHeight;
            if (navigator.vibrate) navigator.vibrate([300, 100, 300, 100, 300]);
            switchTab('comms');
        }

        function sendMessage() {
            const text = msgInput.value.trim();
            if (!text) return;
            if (!ws || ws.readyState !== WebSocket.OPEN) {
                alert('Not connected to ESP32 node!');
                return;
            }

            // Send over WebSocket to ESP32, which will LoRa broadcast it
            const payload = { action: 'send', dst: 65535, msg: text }; // 0xFFFF = broadcast
            ws.send(JSON.stringify(payload));

            // Add to UI immediately with "routing" status
            const msgDiv = document.createElement('div');
            msgDiv.className = 'msg-bubble msg-out';
            msgDiv.innerHTML =
                '<div class="msg-header"><span>ME</span><span>' + getTime() + '</span></div>' +
                escapeHtml(text) +
                '<div class="msg-status s-routing" id="status-pending">🟡 Sending via LoRa...</div>';
            chat.appendChild(msgDiv);
            chat.scrollTop = chat.scrollHeight;
            msgInput.value = '';
        }

        function updateMsgStatus(msgId, status) {
            // Update most recent pending message status
            const pending = document.querySelectorAll('.s-routing');
            if (pending.length > 0) {
                const el = pending[0];
                if (status === 'sent') {
                    el.innerHTML = '🟡 Sent (Radio Tx)';
                } else if (status === 'delivered') {
                    el.className = 'msg-status s-delivered';
                    el.innerHTML = '✔️ Delivered (ACK)';
                } else if (status === 'failed') {
                    el.className = 'msg-status s-failed';
                    el.innerHTML = '❌ Failed (No ACK)';
                }
            }
        }

        function fillInput(text) {
            msgInput.value = text;
            msgInput.focus();
        }

        function escapeHtml(str) {
            const d = document.createElement('div');
            d.innerText = str;
            return d.innerHTML;
        }

        // ── Fleet / Neighbor Table ──
        function renderNeighborList(list) {
            const container = document.getElementById('neighborList');
            if (!list || list.length === 0) {
                container.innerHTML = '<p style="color:var(--text-secondary)">No neighbors heard yet. HELLO beacons are sent every 15 seconds.</p>';
                return;
            }
            let html = '';
            list.forEach(function (n) {
                const hex = '0x' + n.nodeId.toString(16).toUpperCase().padStart(4, '0');
                html += '<div class="neighbor-item"><span class="neighbor-id">' + hex + '</span><span class="neighbor-rssi">RSSI: ' + n.rssi.toFixed(0) + ' dBm | ' + n.age + 's ago</span></div>';
            });
            container.innerHTML = html;
            document.getElementById('neighborCount').innerText = list.length;
        }

        // Poll neighbors periodically
        setInterval(function () {
            if (ws && ws.readyState === WebSocket.OPEN) {
                ws.send(JSON.stringify({ action: 'status' }));
            }
        }, 10000);

        // ── Tab Switching ──
        function switchTab(tabId) {
            document.querySelectorAll('.tab').forEach(function (t, i) {
                t.classList.remove('active');
                if ((tabId === 'comms' && i === 0) || (tabId === 'map' && i === 1) ||
                    (tabId === 'fleet' && i === 2) || (tabId === 'logbook' && i === 3)) {
                    t.classList.add('active');
                }
            });
            document.querySelectorAll('.view-panel').forEach(function (v) { v.classList.remove('active'); });
            document.getElementById('view-' + tabId).classList.add('active');
            document.getElementById('inputBar').style.display = (tabId === 'comms') ? 'flex' : 'none';
        }

        // ── Theme Toggle ──
        function toggleTheme() {
            const root = document.documentElement;
            const btn = document.querySelector('.theme-toggle');
            if (root.getAttribute('data-theme') === 'dark') {
                root.setAttribute('data-theme', 'light');
                btn.innerText = '🌙 NIGHT';
            } else {
                root.setAttribute('data-theme', 'dark');
                btn.innerText = '☀️ DAY';
            }
        }

        // ── Slide to SOS ──
        const slider = document.getElementById('sos-slider');
        const sosContainer = document.getElementById('sos-container');
        let isDragging = false, startX = 0, maxDrag = 0;

        slider.addEventListener('touchstart', dragStart, { passive: false });
        slider.addEventListener('mousedown', dragStart);
        function dragStart(e) {
            isDragging = true;
            startX = e.type.includes('mouse') ? e.pageX : e.touches[0].pageX;
            maxDrag = sosContainer.offsetWidth - slider.offsetWidth - 8;
            slider.style.transition = 'none';
        }
        window.addEventListener('touchmove', dragMove, { passive: false });
        window.addEventListener('mousemove', dragMove);
        function dragMove(e) {
            if (!isDragging) return;
            e.preventDefault();
            let cx = e.type.includes('mouse') ? e.pageX : e.touches[0].pageX;
            let dx = Math.max(0, Math.min(cx - startX, maxDrag));
            slider.style.left = (dx + 4) + 'px';
        }
        window.addEventListener('touchend', dragEnd);
        window.addEventListener('mouseup', dragEnd);
        function dragEnd() {
            if (!isDragging) return;
            isDragging = false;
            slider.style.transition = 'left 0.3s';
            if (parseInt(slider.style.left) > maxDrag * 0.85) {
                slider.style.left = (maxDrag + 4) + 'px';
                triggerSOS();
            } else {
                slider.style.left = '4px';
            }
        }

        function triggerSOS() {
            if (!ws || ws.readyState !== WebSocket.OPEN) {
                alert('Not connected! Cannot send SOS.');
                slider.style.left = '4px';
                return;
            }
            sosContainer.style.background = '#FF3B30';
            document.getElementById('sos-label').style.color = 'white';
            document.getElementById('sos-label').innerText = '🚨 SOS BROADCASTING...';

            // Send SOS with GPS coords (uses phone GPS if available)
            if (navigator.geolocation) {
                navigator.geolocation.getCurrentPosition(
                    function (pos) { sendSOSPacket(pos.coords.latitude, pos.coords.longitude); },
                    function () { sendSOSPacket(0, 0); } // No GPS access — send with zeros
                );
            } else {
                sendSOSPacket(0, 0);
            }
        }

        function sendSOSPacket(lat, lon) {
            ws.send(JSON.stringify({ action: 'sos', lat: lat, lon: lon }));
            // Show in own chat
            chat.insertAdjacentHTML('beforeend',
                '<div class="msg-bubble msg-sos">' +
                '<div class="msg-header" style="color:white"><span>🚨 MY SOS SENT</span><span>' + getTime() + '</span></div>' +
                'GPS: ' + lat.toFixed(6) + ', ' + lon.toFixed(6) +
                '<div class="msg-status s-routing">🟡 Broadcasting to mesh...</div>' +
                '</div>'
            );
            chat.scrollTop = chat.scrollHeight;
            switchTab('comms');

            // Reset SOS slider after 10 seconds
            setTimeout(function () {
                sosContainer.style.background = '';
                document.getElementById('sos-label').style.color = '';
                document.getElementById('sos-label').innerText = 'SLIDE TO SOS ➔';
                slider.style.left = '4px';
            }, 10000);
        }

        // ── E-Logbook (Saved to localStorage, syncs when gateway in range) ──
        function saveLog() {
            const species = document.getElementById('logSpecies').value;
            const weight = document.getElementById('logWeight').value;
            if (!weight) { alert('Enter weight'); return; }

            const entry = { species: species, weight_kg: parseFloat(weight), time: new Date().toISOString() };

            // Save to localStorage
            let logs = JSON.parse(localStorage.getItem('catch_logs') || '[]');
            logs.push(entry);
            localStorage.setItem('catch_logs', JSON.stringify(logs));

            const btn = document.getElementById('logBtn');
            btn.innerText = '✓ Saved (' + logs.length + ' records)';
            btn.style.background = 'var(--success)';
            document.getElementById('logWeight').value = '';

            setTimeout(function () {
                btn.innerText = 'Save Catch Record';
                btn.style.background = 'var(--accent)';
            }, 3000);
        }

        // Enter key sends message
        msgInput.addEventListener('keypress', function (e) {
            if (e.key === 'Enter') sendMessage();
        });

        // ── Boot: Connect WebSocket ──
        connectWS();
    </script>
</body>

</html>
)=====";
