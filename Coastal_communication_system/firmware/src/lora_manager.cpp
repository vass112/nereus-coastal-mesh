#include "lora_manager.h"
#include <SPI.h>

// ═══════════════════════════════════════════════════
//  LoRa Physical Layer — SX1278 Implementation
//  Custom SPI pins: SCK=25, MISO=32, MOSI=33
// ═══════════════════════════════════════════════════

LoRaManager loraManager;

// Custom SPI instance for the LoRa module
SPIClass loraSPI(VSPI);

bool LoRaManager::begin() {
    Serial.print("[LoRa] Initializing SX1278... ");

    // Start custom SPI on user-defined pins
    loraSPI.begin(LORA_SCK_PIN, LORA_MISO_PIN, LORA_MOSI_PIN, LORA_CS_PIN);
    
    // In RadioLib 6, we pass the custom SPI to the Module constructor
    _radio = new SX1278(new Module(LORA_CS_PIN, LORA_DIO0_PIN, LORA_RST_PIN, RADIOLIB_NC, loraSPI));

    int state = _radio->begin(
        LORA_FREQUENCY,
        LORA_BANDWIDTH,
        LORA_SF,
        LORA_CR,
        LORA_SYNC_WORD,
        LORA_TX_POWER,
        LORA_PREAMBLE
    );

    if (state != RADIOLIB_ERR_NONE) {
        Serial.printf("FAILED (err %d)\n", state);
        return false;
    }

    // Enable CRC for data integrity on noisy marine channels
    _radio->setCRC(true);

    // Put radio into continuous receive mode by default
    _radio->startReceive();

    Serial.println("OK");
    Serial.printf("[LoRa] Freq: %.1f MHz | SF%d | BW: %.0f kHz | Power: %d dBm\n",
                  LORA_FREQUENCY, LORA_SF, LORA_BANDWIDTH, LORA_TX_POWER);
    Serial.printf("[LoRa] Pins: NSS=%d SCK=%d MOSI=%d MISO=%d DIO0=%d RST=%d\n",
                  LORA_CS_PIN, LORA_SCK_PIN, LORA_MOSI_PIN, LORA_MISO_PIN, LORA_DIO0_PIN, LORA_RST_PIN);
    return true;
}

bool LoRaManager::transmit(const LoRaPacket& pkt) {
    if (!_radio) return false;

    // ── Listen-Before-Talk ──
    int attempts = 0;
    while (!_channelClear()) {
        attempts++;
        if (attempts > 5) {
            Serial.println("[LoRa] LBT: Channel busy, giving up after 5 attempts");
            return false;
        }
        uint32_t backoff = random(50, LBT_MAX_BACKOFF_MS);
        Serial.printf("[LoRa] LBT: Channel busy, backing off %d ms (attempt %d)\n", backoff, attempts);
        delay(backoff);
    }

    // Serialize the packet
    uint8_t buf[HEADER_SIZE + MAX_PAYLOAD_SIZE];
    uint8_t len = 0;
    _serialize(pkt, buf, len);

    // Transmit (blocking)
    int state = _radio->transmit(buf, len);

    // Return to receive mode immediately after TX
    _radio->startReceive();

    if (state == RADIOLIB_ERR_NONE) {
        Serial.printf("[LoRa] TX OK (%d bytes) type=0x%02X src=0x%04X dst=0x%04X msgId=0x%04X\n",
                      len, pkt.type, pkt.src, pkt.dst, pkt.msgId);
        return true;
    } else {
        Serial.printf("[LoRa] TX FAIL (err %d)\n", state);
        return false;
    }
}

bool LoRaManager::receive(LoRaPacket& pkt) {
    if (!_radio) return false;

    // Check if data is available (non-blocking)
    int state = _radio->readData(nullptr, 0);

    if (state == RADIOLIB_ERR_NONE) {
        size_t len = _radio->getPacketLength();
        if (len == 0 || len > HEADER_SIZE + MAX_PAYLOAD_SIZE) {
            _radio->startReceive();
            return false;
        }

        uint8_t buf[HEADER_SIZE + MAX_PAYLOAD_SIZE];
        state = _radio->readData(buf, len);

        if (state != RADIOLIB_ERR_NONE) {
            _radio->startReceive();
            return false;
        }

        // Deserialize
        if (!_deserialize(buf, len, pkt)) {
            _radio->startReceive();
            return false;
        }

        pkt.rssi = _radio->getRSSI();
        pkt.snr  = _radio->getSNR();

        Serial.printf("[LoRa] RX (%d bytes) type=0x%02X src=0x%04X dst=0x%04X RSSI=%.1f SNR=%.1f\n",
                      len, pkt.type, pkt.src, pkt.dst, pkt.rssi, pkt.snr);

        _radio->startReceive();
        return true;
    }

    return false;
}

float LoRaManager::getLastRSSI() {
    if (!_radio) return -999.0;
    return _radio->getRSSI();
}

// ── Private Methods ──

bool LoRaManager::_channelClear() {
    if (!_radio) return true;

    // For SX1278: use RSSI reading to detect channel activity
    float rssi = _radio->getRSSI();
    delay(LBT_LISTEN_MS);

    if (rssi < LBT_RSSI_THRESHOLD) {
        return true;  // Channel clear
    }
    Serial.printf("[LoRa] LBT: RSSI=%.1f > threshold %d, channel BUSY\n", rssi, LBT_RSSI_THRESHOLD);
    return false;
}

void LoRaManager::_serialize(const LoRaPacket& pkt, uint8_t* buf, uint8_t& len) {
    // 7-byte header
    buf[0] = pkt.type;
    buf[1] = (pkt.src >> 8) & 0xFF;
    buf[2] = pkt.src & 0xFF;
    buf[3] = (pkt.dst >> 8) & 0xFF;
    buf[4] = pkt.dst & 0xFF;
    buf[5] = (pkt.msgId >> 8) & 0xFF;
    buf[6] = pkt.msgId & 0xFF;

    // Payload
    memcpy(&buf[HEADER_SIZE], pkt.payload, pkt.payloadLen);
    len = HEADER_SIZE + pkt.payloadLen;
}

bool LoRaManager::_deserialize(const uint8_t* buf, uint8_t len, LoRaPacket& pkt) {
    if (len < HEADER_SIZE) return false;

    pkt.type  = buf[0];
    pkt.src   = (buf[1] << 8) | buf[2];
    pkt.dst   = (buf[3] << 8) | buf[4];
    pkt.msgId = (buf[5] << 8) | buf[6];

    pkt.payloadLen = len - HEADER_SIZE;
    if (pkt.payloadLen > 0) {
        memcpy(pkt.payload, &buf[HEADER_SIZE], pkt.payloadLen);
    }

    // Validate packet type
    if (pkt.type != PKT_DATA && pkt.type != PKT_ACK &&
        pkt.type != PKT_HELLO && pkt.type != PKT_ALT) {
        return false;
    }

    return true;
}
