#pragma once

#include <Arduino.h>
#include "config.h"
#include "lora_manager.h"
#include "routing_manager.h"

// ═══════════════════════════════════════════════════
//  Message Scheduler & Transport Layer
//  Handles: DATA/ACK/ALT flow, Retry queue,
//           WebSocket bridge to UI
// ═══════════════════════════════════════════════════

// Delivery status (mirrors UI indicators)
enum DeliveryStatus {
    STATUS_QUEUED,      // 🔵 Queued
    STATUS_SENT,        // 🟡 Sent (Radio Txd)
    STATUS_ROUTING,     // 🟡 Routing (Hop forwarded)
    STATUS_DELIVERED,   // 🟢 Delivered (Peer ACK)
    STATUS_FAILED       // 🔴 Failed (Max retries)
};

struct OutboundMsg {
    uint16_t       msgId;
    uint16_t       dst;
    uint8_t        payload[MAX_PAYLOAD_SIZE];
    uint8_t        payloadLen;
    DeliveryStatus status;
    uint8_t        retries;
    uint32_t       lastAttemptMs;
    bool           active;
};

#define TX_QUEUE_SIZE 8

// Callback type for pushing events to WebSocket clients
typedef void (*WSEventCallback)(const char* jsonEvent);

class MessageScheduler {
public:
    void begin();
    
    // Set callback so scheduler can push events to websocket
    void setWSCallback(WSEventCallback cb);
    
    // Queue a new outbound DATA message
    bool queueMessage(uint16_t dst, const uint8_t* payload, uint8_t len);
    
    // Process an incoming raw LoRa packet (called from main loop)
    void handleIncoming(const LoRaPacket& pkt);
    
    // Run the scheduler tick (call every loop iteration)
    void tick();
    
    // Broadcast a HELLO beacon
    void sendHello();
    
    // Broadcast SOS emergency
    bool sendSOS(float lat, float lon);
    
    // Get next message ID
    uint16_t nextMsgId();

private:
    OutboundMsg _txQueue[TX_QUEUE_SIZE];
    uint16_t    _msgIdCounter = 0;
    uint32_t    _lastHelloMs = 0;
    
    WSEventCallback _wsCallback = nullptr;
    
    // Internal: send an ACK for a received message
    void _sendAck(uint16_t dst, uint16_t msgId);
    
    // Internal: send an ALT (alternate route request)
    void _sendAlt(uint16_t dst, uint16_t msgId);
    
    // Internal: notify UI via WebSocket JSON
    void _notifyUI(const char* type, uint16_t from, const char* payload, float rssi);
    void _notifyStatus(uint16_t msgId, DeliveryStatus status);
};

extern MessageScheduler messageScheduler;
