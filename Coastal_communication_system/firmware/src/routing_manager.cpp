#include "routing_manager.h"
#include <WiFi.h>

// ═══════════════════════════════════════════════════
//  Routing & Neighbor Table — Implementation
// ═══════════════════════════════════════════════════

RoutingManager routingManager;

void RoutingManager::begin() {
    // ── Dynamic Node ID from MAC Address ──
    // Fold the 6-byte MAC into a unique 16-bit ID.
    // XOR upper 3 bytes with lower 3 bytes, then fold to 16 bits.
    uint8_t mac[6];
    WiFi.macAddress(mac);

    uint16_t fold = 0;
    fold = ((uint16_t)mac[0] << 8 | mac[1]) ^
           ((uint16_t)mac[2] << 8 | mac[3]) ^
           ((uint16_t)mac[4] << 8 | mac[5]);

    // Avoid reserved addresses
    if (fold == 0x0000) fold = 0x0001;
    if (fold == BROADCAST_ADDR) fold = 0xFFFE;

    _myNodeId = fold;

    // Clear neighbor table
    memset(_neighbors, 0, sizeof(_neighbors));
    memset(_seenMsgIds, 0, sizeof(_seenMsgIds));

    Serial.printf("[Route] Node ID: 0x%04X (from MAC %02X:%02X:%02X:%02X:%02X:%02X)\n",
                  _myNodeId, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

uint16_t RoutingManager::getMyNodeId() const {
    return _myNodeId;
}

void RoutingManager::processHello(uint16_t srcId, float rssi) {
    // Check if this neighbor already exists
    for (int i = 0; i < MAX_NEIGHBORS; i++) {
        if (_neighbors[i].active && _neighbors[i].nodeId == srcId) {
            // Update existing entry
            _neighbors[i].rssi = rssi;
            _neighbors[i].lastSeenMs = millis();
            Serial.printf("[Route] Neighbor 0x%04X updated (RSSI: %.1f)\n", srcId, rssi);
            return;
        }
    }

    // Find an empty slot for a new neighbor
    for (int i = 0; i < MAX_NEIGHBORS; i++) {
        if (!_neighbors[i].active) {
            _neighbors[i].nodeId     = srcId;
            _neighbors[i].rssi       = rssi;
            _neighbors[i].lastSeenMs = millis();
            _neighbors[i].active     = true;
            Serial.printf("[Route] NEW neighbor 0x%04X added (RSSI: %.1f)\n", srcId, rssi);
            return;
        }
    }

    // Table full — replace the weakest signal neighbor
    int weakest = 0;
    for (int i = 1; i < MAX_NEIGHBORS; i++) {
        if (_neighbors[i].rssi < _neighbors[weakest].rssi) {
            weakest = i;
        }
    }

    if (rssi > _neighbors[weakest].rssi) {
        Serial.printf("[Route] Replacing weak neighbor 0x%04X with 0x%04X\n",
                      _neighbors[weakest].nodeId, srcId);
        _neighbors[weakest].nodeId     = srcId;
        _neighbors[weakest].rssi       = rssi;
        _neighbors[weakest].lastSeenMs = millis();
        _neighbors[weakest].active     = true;
    }
}

bool RoutingManager::isDuplicate(uint16_t msgId) {
    for (int i = 0; i < MSG_ID_BUFFER_SIZE; i++) {
        if (_seenMsgIds[i] == msgId) {
            return true;
        }
    }
    return false;
}

void RoutingManager::markSeen(uint16_t msgId) {
    _seenMsgIds[_seenIdx] = msgId;
    _seenIdx = (_seenIdx + 1) % MSG_ID_BUFFER_SIZE;
}

void RoutingManager::pruneNeighbors() {
    uint32_t now = millis();
    for (int i = 0; i < MAX_NEIGHBORS; i++) {
        if (_neighbors[i].active &&
            (now - _neighbors[i].lastSeenMs) > NEIGHBOR_TIMEOUT_MS) {
            Serial.printf("[Route] Neighbor 0x%04X TIMED OUT (not heard in %d ms)\n",
                          _neighbors[i].nodeId, NEIGHBOR_TIMEOUT_MS);
            _neighbors[i].active = false;
        }
    }
}

uint8_t RoutingManager::getActiveNeighborCount() {
    uint8_t count = 0;
    for (int i = 0; i < MAX_NEIGHBORS; i++) {
        if (_neighbors[i].active) count++;
    }
    return count;
}

bool RoutingManager::getBestNeighbor(uint16_t& neighborId) {
    int best = -1;
    float bestRssi = -999.0;

    for (int i = 0; i < MAX_NEIGHBORS; i++) {
        if (_neighbors[i].active && _neighbors[i].rssi > bestRssi) {
            best = i;
            bestRssi = _neighbors[i].rssi;
        }
    }

    if (best >= 0) {
        neighborId = _neighbors[best].nodeId;
        return true;
    }
    return false;
}

const Neighbor* RoutingManager::getNeighborTable() const {
    return _neighbors;
}
