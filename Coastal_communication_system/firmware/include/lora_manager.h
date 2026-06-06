#pragma once

#include <Arduino.h>
#include <RadioLib.h>
#include "config.h"

// ═══════════════════════════════════════════════════
//  LoRa Physical Layer Manager (SX1278)
//  Handles: Init, TX, RX, Listen-Before-Talk (LBT)
// ═══════════════════════════════════════════════════

struct LoRaPacket {
    uint8_t  type;
    uint16_t src;
    uint16_t dst;
    uint16_t msgId;
    uint8_t  payload[MAX_PAYLOAD_SIZE];
    uint8_t  payloadLen;
    float    rssi;
    float    snr;
};

class LoRaManager {
public:
    bool begin();
    
    // Transmit a raw packet (blocks until done, includes LBT)
    bool transmit(const LoRaPacket& pkt);
    
    // Check for incoming packet (non-blocking). Returns true if packet received.
    bool receive(LoRaPacket& pkt);
    
    // Get last RSSI reading
    float getLastRSSI();
    
private:
    // SX1278 uses: CS, DIO0, RST (no BUSY pin needed)
    // SX1278 uses: CS, DIO0, RST (no BUSY pin needed)
    SX1278* _radio = nullptr;
    
    // Listen-Before-Talk: returns true if channel is clear
    bool _channelClear();
    
    // Serialize packet struct into byte buffer
    void _serialize(const LoRaPacket& pkt, uint8_t* buf, uint8_t& len);
    
    // Deserialize byte buffer into packet struct
    bool _deserialize(const uint8_t* buf, uint8_t len, LoRaPacket& pkt);
};

extern LoRaManager loraManager;
