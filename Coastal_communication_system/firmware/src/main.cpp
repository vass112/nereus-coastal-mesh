// ═══════════════════════════════════════════════════════════════
//  NEREUS COASTAL MESH — Main Firmware
//  ESP32 + SX1278 LoRa
//
//  Wires together:
//   1. Wi-Fi Access Point (Captive Portal)
//   2. ESPAsyncWebServer (serves PWA UI from PROGMEM)
//   3. WebSocket server (real-time bridge: UI ↔ LoRa mesh)
//   4. LoRa Radio + Mesh Protocol loop
// ═══════════════════════════════════════════════════════════════

#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

#include "config.h"
#include "ui_html.h"
#include "lora_manager.h"
#include "routing_manager.h"
#include "message_scheduler.h"

// ── Globals ──
AsyncWebServer  server(HTTP_PORT);
AsyncWebSocket  ws(WS_PATH);
DNSServer       dnsServer;
char apSSID[32];

// ══════════════════════════════════════════════════
//  WebSocket → UI push helpers
// ══════════════════════════════════════════════════

// Broadcast a JSON string to all connected phone clients
void wsBroadcast(const char* json) {
    ws.textAll(json);
}

// Send node status (called on connect + periodically)
void sendStatusToClient(AsyncWebSocketClient* client) {
    JsonDocument doc;
    doc["event"]     = "init";
    doc["nodeId"]    = routingManager.getMyNodeId();
    doc["neighbors"] = routingManager.getActiveNeighborCount();
    doc["uptime"]    = millis() / 1000;

    char buf[256];
    serializeJson(doc, buf, sizeof(buf));
    if (client) {
        client->text(buf);
    } else {
        ws.textAll(buf);
    }
}

// Send neighbor list to all clients
void sendNeighborList() {
    JsonDocument doc;
    doc["event"] = "neighbors";
    JsonArray list = doc["list"].to<JsonArray>();

    const Neighbor* table = routingManager.getNeighborTable();
    for (int i = 0; i < MAX_NEIGHBORS; i++) {
        if (table[i].active) {
            JsonObject n = list.add<JsonObject>();
            n["nodeId"] = table[i].nodeId;
            n["rssi"]   = table[i].rssi;
            n["age"]    = (millis() - table[i].lastSeenMs) / 1000;
        }
    }

    char buf[512];
    serializeJson(doc, buf, sizeof(buf));
    ws.textAll(buf);
}

// ══════════════════════════════════════════════════
//  Message Scheduler → WebSocket callback
//  This is called by message_scheduler when:
//   - A new message arrives from LoRa
//   - A delivery status changes (sent/delivered/failed)
// ══════════════════════════════════════════════════
void onMeshEvent(const char* jsonEvent) {
    // Parse to check if it's an SOS
    JsonDocument doc;
    if (deserializeJson(doc, jsonEvent) == DeserializationError::Ok) {
        const char* evt = doc["event"];
        const char* payload = doc["payload"];

        // If incoming message starts with "SOS|", re-tag as sos_received
        if (evt && strcmp(evt, "message") == 0 && payload && strncmp(payload, "SOS|", 4) == 0) {
            doc["event"] = "sos_received";
            char buf[512];
            serializeJson(doc, buf, sizeof(buf));
            ws.textAll(buf);
            return;
        }

        // Map "status" events to "msg_status" for the UI
        if (evt && strcmp(evt, "status") == 0) {
            doc["event"] = "msg_status";
            char buf[256];
            serializeJson(doc, buf, sizeof(buf));
            ws.textAll(buf);
            return;
        }
    }

    // Default: forward as-is
    ws.textAll(jsonEvent);
}

// ══════════════════════════════════════════════════
//  WebSocket Event Handler
//  Receives JSON commands from the phone browser
// ══════════════════════════════════════════════════
void onWebSocketEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                      AwsEventType type, void* arg, uint8_t* data, size_t len) {
    switch (type) {
        case WS_EVT_CONNECT:
            Serial.printf("[WS] Client #%u connected\n", client->id());
            sendStatusToClient(client);
            break;

        case WS_EVT_DISCONNECT:
            Serial.printf("[WS] Client #%u disconnected\n", client->id());
            break;

        case WS_EVT_DATA: {
            AwsFrameInfo* info = (AwsFrameInfo*)arg;
            if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
                char jsonBuf[512];
                size_t copyLen = min(len, sizeof(jsonBuf) - 1);
                memcpy(jsonBuf, data, copyLen);
                jsonBuf[copyLen] = '\0';

                Serial.printf("[WS] CMD: %s\n", jsonBuf);

                JsonDocument doc;
                if (deserializeJson(doc, jsonBuf)) return;

                const char* action = doc["action"];
                if (!action) return;

                // ── "send" : Queue a message for LoRa broadcast ──
                if (strcmp(action, "send") == 0) {
                    uint16_t dst = doc["dst"] | (int)BROADCAST_ADDR;
                    const char* msg = doc["msg"];
                    if (msg) {
                        messageScheduler.queueMessage(dst, (const uint8_t*)msg, strlen(msg));
                    }
                }
                // ── "sos" : Emergency broadcast with GPS ──
                else if (strcmp(action, "sos") == 0) {
                    float lat = doc["lat"] | 0.0f;
                    float lon = doc["lon"] | 0.0f;
                    messageScheduler.sendSOS(lat, lon);
                }
                // ── "status" : Return current node info + neighbor list ──
                else if (strcmp(action, "status") == 0) {
                    sendStatusToClient(client);
                    sendNeighborList();
                }
            }
            break;
        }

        default:
            break;
    }
}

// ══════════════════════════════════════════════════
//  Setup
// ══════════════════════════════════════════════════
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n══════════════════════════════════════");
    Serial.println("  NEREUS COASTAL MESH — Booting...");
    Serial.println("══════════════════════════════════════");

    // 1. Dynamic AP name from MAC
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(apSSID, sizeof(apSSID), "%s%02X%02X", AP_SSID_PREFIX, mac[4], mac[5]);

    // 2. Start Wi-Fi AP
    WiFi.mode(WIFI_AP);
    WiFi.softAP(apSSID, AP_PASSWORD, AP_CHANNEL, 0, AP_MAX_CLIENTS);
    delay(100);
    IPAddress apIP = WiFi.softAPIP();
    Serial.printf("[WiFi] AP: %s | IP: %s\n", apSSID, apIP.toString().c_str());

    // 3. Captive Portal DNS — redirect all domains to ESP32
    dnsServer.start(53, "*", apIP);
    Serial.println("[DNS]  Captive portal active");

    // 4. Init Mesh Layers
    routingManager.begin();
    if (!loraManager.begin()) {
        Serial.println("[WARN] LoRa init failed — UI-only mode");
    }
    messageScheduler.begin();
    messageScheduler.setWSCallback(onMeshEvent);

    // 5. Web Server Routes
    // Serve main UI
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
        req->send(200, "text/html", UI_HTML);
    });

    // Captive portal redirect endpoints (Android/iOS/Windows)
    server.on("/generate_204",      HTTP_GET, [](AsyncWebServerRequest *r){ r->redirect("/"); });
    server.on("/fwlink",             HTTP_GET, [](AsyncWebServerRequest *r){ r->redirect("/"); });
    server.on("/hotspot-detect.html",HTTP_GET, [](AsyncWebServerRequest *r){ r->redirect("/"); });
    server.on("/connecttest.txt",    HTTP_GET, [](AsyncWebServerRequest *r){ r->redirect("/"); });
    server.on("/ncsi.txt",           HTTP_GET, [](AsyncWebServerRequest *r){ r->redirect("/"); });

    // REST API
    server.on("/api/info", HTTP_GET, [](AsyncWebServerRequest *req) {
        JsonDocument doc;
        doc["nodeId"]    = routingManager.getMyNodeId();
        doc["ssid"]      = apSSID;
        doc["neighbors"] = routingManager.getActiveNeighborCount();
        doc["uptime"]    = millis() / 1000;
        char buf[256];
        serializeJson(doc, buf, sizeof(buf));
        req->send(200, "application/json", buf);
    });

    // WebSocket
    ws.onEvent(onWebSocketEvent);
    server.addHandler(&ws);

    // Catch-all redirect (captive portal)
    server.onNotFound([](AsyncWebServerRequest *r){ r->redirect("/"); });

    server.begin();

    Serial.println("\n══════════════════════════════════════");
    Serial.printf("  NODE 0x%04X READY\n", routingManager.getMyNodeId());
    Serial.printf("  Wi-Fi: %s | Pass: %s\n", apSSID, AP_PASSWORD);
    Serial.printf("  Open: http://%s\n", apIP.toString().c_str());
    Serial.println("══════════════════════════════════════\n");
}

// ══════════════════════════════════════════════════
//  Main Loop
// ══════════════════════════════════════════════════
void loop() {
    // Captive portal DNS
    dnsServer.processNextRequest();

    // Cleanup dead WS connections
    ws.cleanupClients();

    // Check for incoming LoRa packets
    LoRaPacket rxPkt;
    if (loraManager.receive(rxPkt)) {
        uint16_t myId = routingManager.getMyNodeId();
        if (rxPkt.dst == myId || rxPkt.dst == BROADCAST_ADDR || rxPkt.type == PKT_HELLO) {
            messageScheduler.handleIncoming(rxPkt);
        }
    }

    // Run scheduler (HELLO beacons, retries, pruning)
    messageScheduler.tick();

    yield();
}
