#pragma once

#include <Arduino.h>
#include "config.h"
#include "lora_manager.h"

// ═══════════════════════════════════════════════════
//  Routing & Neighbor Table Manager
//  Handles: Dynamic Node ID, Neighbor Discovery,
//           Duplicate Detection, Self-Healing Routes
// ═══════════════════════════════════════════════════

struct Neighbor {
    uint16_t nodeId;
    float    rssi;           // Signal quality
    uint32_t lastSeenMs;     // millis() timestamp
    bool     active;
};

class RoutingManager {
public:
    // Generate unique 16-bit Node ID by folding ESP32 MAC
    void begin();
    
    uint16_t getMyNodeId() const;
    
    // Process an incoming HELLO beacon
    void processHello(uint16_t srcId, float rssi);
    
    // Check if a message ID has already been seen (anti-loop)
    bool isDuplicate(uint16_t msgId);
    
    // Register a message ID as seen
    void markSeen(uint16_t msgId);
    
    // Prune stale neighbors (call periodically)
    void pruneNeighbors();
    
    // Get active neighbor count
    uint8_t getActiveNeighborCount();
    
    // Get best next-hop neighbor (highest RSSI)
    bool getBestNeighbor(uint16_t& neighborId);
    
    // Get neighbor list for UI
    const Neighbor* getNeighborTable() const;

private:
    uint16_t _myNodeId = 0;
    
    Neighbor _neighbors[MAX_NEIGHBORS];
    
    // Rolling buffer of seen message IDs
    uint16_t _seenMsgIds[MSG_ID_BUFFER_SIZE];
    uint8_t  _seenIdx = 0;
};

extern RoutingManager routingManager;
