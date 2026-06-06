#include "message_scheduler.h"
#include <ArduinoJson.h>

// ═══════════════════════════════════════════════════
//  Message Scheduler — 4-Packet Protocol Engine
// ═══════════════════════════════════════════════════

MessageScheduler messageScheduler;

void MessageScheduler::begin() {
    memset(_txQueue, 0, sizeof(_txQueue));
    _msgIdCounter = random(1, 0xFFF0); // Random start to avoid collisions on boot
    _lastHelloMs = 0;
}

void MessageScheduler::setWSCallback(WSEventCallback cb) {
    _wsCallback = cb;
}

uint16_t MessageScheduler::nextMsgId() {
    _msgIdCounter++;
    if (_msgIdCounter == 0) _msgIdCounter = 1; // Skip 0
    return _msgIdCounter;
}

// ── Queue a new outbound DATA message ──
bool MessageScheduler::queueMessage(uint16_t dst, const uint8_t* payload, uint8_t len) {
    // Find an empty slot
    for (int i = 0; i < TX_QUEUE_SIZE; i++) {
        if (!_txQueue[i].active) {
            _txQueue[i].msgId       = nextMsgId();
            _txQueue[i].dst         = dst;
            _txQueue[i].payloadLen  = min(len, (uint8_t)MAX_PAYLOAD_SIZE);
            memcpy(_txQueue[i].payload, payload, _txQueue[i].payloadLen);
            _txQueue[i].status      = STATUS_QUEUED;
            _txQueue[i].retries     = 0;
            _txQueue[i].lastAttemptMs = 0;
            _txQueue[i].active      = true;

            Serial.printf("[Sched] Queued msg 0x%04X -> 0x%04X (%d bytes)\n",
                          _txQueue[i].msgId, dst, len);

            _notifyStatus(_txQueue[i].msgId, STATUS_QUEUED);
            return true;
        }
    }

    Serial.println("[Sched] TX queue FULL, message dropped!");
    return false;
}

// ── Process incoming LoRa packets ──
void MessageScheduler::handleIncoming(const LoRaPacket& pkt) {
    uint16_t myId = routingManager.getMyNodeId();

    switch (pkt.type) {

        case PKT_HELLO:
            // Update neighbor table with the sender
            routingManager.processHello(pkt.src, pkt.rssi);
            break;

        case PKT_DATA: {
            // Check for duplicate (anti-loop)
            if (routingManager.isDuplicate(pkt.msgId)) {
                Serial.printf("[Sched] Dropping duplicate msg 0x%04X from 0x%04X\n", pkt.msgId, pkt.src);
                // Send ALT to tell sender to use different route
                _sendAlt(pkt.src, pkt.msgId);
                return;
            }
            routingManager.markSeen(pkt.msgId);

            // Send Hop-by-Hop ACK back to the sender
            _sendAck(pkt.src, pkt.msgId);

            if (pkt.dst == myId || pkt.dst == BROADCAST_ADDR) {
                // This message is for us — deliver to UI
                // Null-terminate the payload for safe string handling
                char textBuf[MAX_PAYLOAD_SIZE + 1];
                memcpy(textBuf, pkt.payload, pkt.payloadLen);
                textBuf[pkt.payloadLen] = '\0';

                Serial.printf("[Sched] MSG RECEIVED from 0x%04X: %s\n", pkt.src, textBuf);
                _notifyUI("message", pkt.src, textBuf, pkt.rssi);
            } else {
                // Not for us — forward (relay) the packet
                Serial.printf("[Sched] Relaying msg 0x%04X from 0x%04X -> 0x%04X\n",
                              pkt.msgId, pkt.src, pkt.dst);

                LoRaPacket fwd = pkt; // Copy and retransmit
                loraManager.transmit(fwd);
            }
            break;
        }

        case PKT_ACK: {
            // An ACK was received — find the message in our TX queue and mark delivered
            for (int i = 0; i < TX_QUEUE_SIZE; i++) {
                if (_txQueue[i].active && _txQueue[i].msgId == pkt.msgId) {
                    _txQueue[i].status = STATUS_DELIVERED;
                    _txQueue[i].active = false;
                    Serial.printf("[Sched] ACK received for msg 0x%04X from 0x%04X\n",
                                  pkt.msgId, pkt.src);
                    _notifyStatus(pkt.msgId, STATUS_DELIVERED);
                    break;
                }
            }
            break;
        }

        case PKT_ALT: {
            // A node detected a duplicate — we need to use a different route
            Serial.printf("[Sched] ALT received for msg 0x%04X — need alternate route\n", pkt.msgId);
            // For now, re-queue with broadcast to find another path
            for (int i = 0; i < TX_QUEUE_SIZE; i++) {
                if (_txQueue[i].active && _txQueue[i].msgId == pkt.msgId) {
                    _txQueue[i].lastAttemptMs = 0; // Force immediate retry
                    break;
                }
            }
            break;
        }
    }
}

// ── Main scheduler tick — call every loop() ──
void MessageScheduler::tick() {
    uint32_t now = millis();

    // ── Periodic HELLO beacon ──
    if (now - _lastHelloMs > HELLO_INTERVAL_MS) {
        sendHello();
        _lastHelloMs = now;
    }

    // ── Prune stale neighbors ──
    routingManager.pruneNeighbors();

    // ── Process TX queue: retry unACKed messages ──
    for (int i = 0; i < TX_QUEUE_SIZE; i++) {
        if (!_txQueue[i].active) continue;
        if (_txQueue[i].status == STATUS_DELIVERED) continue;

        // Check retry timing
        if (now - _txQueue[i].lastAttemptMs < RETRY_DELAY_MS && _txQueue[i].lastAttemptMs != 0) {
            continue; // Not time yet
        }

        // Check max retries
        if (_txQueue[i].retries >= MAX_RETRIES) {
            Serial.printf("[Sched] Msg 0x%04X FAILED after %d retries\n",
                          _txQueue[i].msgId, MAX_RETRIES);
            _txQueue[i].status = STATUS_FAILED;
            _txQueue[i].active = false;
            _notifyStatus(_txQueue[i].msgId, STATUS_FAILED);
            continue;
        }

        // Build and transmit the DATA packet
        LoRaPacket pkt;
        pkt.type  = PKT_DATA;
        pkt.src   = routingManager.getMyNodeId();
        pkt.dst   = _txQueue[i].dst;
        pkt.msgId = _txQueue[i].msgId;
        pkt.payloadLen = _txQueue[i].payloadLen;
        memcpy(pkt.payload, _txQueue[i].payload, pkt.payloadLen);

        if (loraManager.transmit(pkt)) {
            _txQueue[i].status = STATUS_SENT;
            _notifyStatus(_txQueue[i].msgId, STATUS_SENT);
        }

        _txQueue[i].retries++;
        _txQueue[i].lastAttemptMs = now;
    }
}

// ── Broadcast HELLO beacon ──
void MessageScheduler::sendHello() {
    LoRaPacket pkt;
    pkt.type  = PKT_HELLO;
    pkt.src   = routingManager.getMyNodeId();
    pkt.dst   = BROADCAST_ADDR;
    pkt.msgId = nextMsgId();
    pkt.payloadLen = 0;

    loraManager.transmit(pkt);
    Serial.printf("[Sched] HELLO beacon sent (neighbors: %d)\n",
                  routingManager.getActiveNeighborCount());
}

// ── Broadcast SOS emergency with GPS coordinates ──
bool MessageScheduler::sendSOS(float lat, float lon) {
    char sosBuf[64];
    snprintf(sosBuf, sizeof(sosBuf), "SOS|%.6f|%.6f", lat, lon);

    Serial.printf("[Sched] *** SOS BROADCAST *** at %.6f, %.6f\n", lat, lon);
    return queueMessage(BROADCAST_ADDR, (const uint8_t*)sosBuf, strlen(sosBuf));
}

// ── Internal: Send ACK ──
void MessageScheduler::_sendAck(uint16_t dst, uint16_t msgId) {
    LoRaPacket ack;
    ack.type  = PKT_ACK;
    ack.src   = routingManager.getMyNodeId();
    ack.dst   = dst;
    ack.msgId = msgId;
    ack.payloadLen = 0;

    loraManager.transmit(ack);
    Serial.printf("[Sched] ACK sent to 0x%04X for msg 0x%04X\n", dst, msgId);
}

// ── Internal: Send ALT (duplicate detected) ──
void MessageScheduler::_sendAlt(uint16_t dst, uint16_t msgId) {
    LoRaPacket alt;
    alt.type  = PKT_ALT;
    alt.src   = routingManager.getMyNodeId();
    alt.dst   = dst;
    alt.msgId = msgId;
    alt.payloadLen = 0;

    loraManager.transmit(alt);
    Serial.printf("[Sched] ALT sent to 0x%04X for msg 0x%04X\n", dst, msgId);
}

// ── Internal: Push incoming message to UI via WebSocket ──
void MessageScheduler::_notifyUI(const char* type, uint16_t from, const char* payload, float rssi) {
    if (!_wsCallback) return;

    JsonDocument doc;
    doc["event"]   = type;
    doc["from"]    = from;
    doc["payload"] = payload;
    doc["rssi"]    = rssi;

    char jsonBuf[512];
    serializeJson(doc, jsonBuf, sizeof(jsonBuf));
    _wsCallback(jsonBuf);
}

// ── Internal: Push delivery status update to UI ──
void MessageScheduler::_notifyStatus(uint16_t msgId, DeliveryStatus status) {
    if (!_wsCallback) return;

    const char* statusStr;
    switch (status) {
        case STATUS_QUEUED:    statusStr = "queued";    break;
        case STATUS_SENT:      statusStr = "sent";      break;
        case STATUS_ROUTING:   statusStr = "routing";   break;
        case STATUS_DELIVERED: statusStr = "delivered"; break;
        case STATUS_FAILED:    statusStr = "failed";    break;
        default:               statusStr = "unknown";   break;
    }

    JsonDocument doc;
    doc["event"]  = "status";
    doc["msgId"]  = msgId;
    doc["status"] = statusStr;

    char jsonBuf[256];
    serializeJson(doc, jsonBuf, sizeof(jsonBuf));
    _wsCallback(jsonBuf);
}
