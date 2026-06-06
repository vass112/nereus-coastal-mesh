#pragma once

// ═══════════════════════════════════════════════════
//  NEREUS COASTAL MESH — System Configuration
// ═══════════════════════════════════════════════════

// ── Wi-Fi Access Point ──
#define AP_SSID_PREFIX    "NEREUS_2"     // AP name will be: NEREUS_XXXX (last 4 hex of MAC)
#define AP_PASSWORD       "mesh12345"   // Change for production
#define AP_CHANNEL        6
#define AP_MAX_CLIENTS    4

// ── Web Server ──
#define HTTP_PORT         80
#define WS_PATH           "/ws"         // WebSocket endpoint

// ── SPI Pin Mapping (Custom SPI for LoRa) ──
#define LORA_SCK_PIN      25
#define LORA_MISO_PIN     32
#define LORA_MOSI_PIN     33

// ── LoRa Radio (SX1278) Pin Mapping ──
#define LORA_CS_PIN       26            // NSS / Chip Select
#define LORA_DIO0_PIN     27            // DIO0 / IRQ (RX/TX done interrupt)
#define LORA_RST_PIN      14            // Reset

// ── LoRa Radio Parameters ──
#define LORA_FREQUENCY    433.0         // MHz — ISM band (India: 433 MHz)
#define LORA_BANDWIDTH    125.0         // kHz
#define LORA_SF           10            // Spreading Factor (7-12). Higher = more range, slower.
#define LORA_CR           7             // Coding Rate (5-8)
#define LORA_SYNC_WORD    0x34          // Private network sync word
#define LORA_TX_POWER     13            // dBm (Lowered from 17 to prevent power brownouts)
#define LORA_PREAMBLE     12            // Preamble length

// ── Mesh Protocol ──
#define HELLO_INTERVAL_MS     15000     // Beacon broadcast every 15s
#define NEIGHBOR_TIMEOUT_MS   45000     // Drop neighbor if no HELLO in 45s
#define MAX_NEIGHBORS         16        // Max tracked neighbors
#define MSG_ID_BUFFER_SIZE    64        // Rolling buffer for duplicate detection
#define MAX_RETRIES           3         // Retry count for unACKed DATA
#define RETRY_DELAY_MS        5000      // Wait before retry
#define LBT_LISTEN_MS         5         // Listen-Before-Talk window (ms)
#define LBT_RSSI_THRESHOLD   -90        // dBm — channel considered busy above this
#define LBT_MAX_BACKOFF_MS    500       // Max random backoff

// ── Packet Types ──
#define PKT_DATA    0x01
#define PKT_ACK     0x02
#define PKT_HELLO   0x03
#define PKT_ALT     0x04

// ── Packet Header (7 bytes) ──
// [0]     : Packet Type (1 byte)
// [1-2]   : Source Node ID (2 bytes, uint16_t)
// [3-4]   : Destination Node ID (2 bytes, uint16_t, 0xFFFF = broadcast)
// [5-6]   : Message ID (2 bytes, uint16_t)
#define HEADER_SIZE         7
#define BROADCAST_ADDR      0xFFFF
#define MAX_PAYLOAD_SIZE    200         // bytes after header
