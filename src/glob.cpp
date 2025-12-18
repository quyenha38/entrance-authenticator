#include "glob.h"

// ===== WiFi AP config =====
const char* AP_SSID = "Entrance Authenticator ";
const char* AP_PASSWORD = "88888888";
const uint8_t AP_CHANNEL = 1;
const bool AP_HIDDEN = false;
const uint8_t AP_MAX_CONNECTIONS = 6;

// ===== Webserver =====
const uint8_t WEB_SERVER_PORT = 80;

// ===== Relay / Door =====
// ⚠️ Chọn 1 pin relay phù hợp với board của bạn
const uint8_t RELAY_PIN = 1;
// const uint8_t RELAY_PIN = 2;
// const uint8_t RELAY_PIN = 41;
// const uint8_t RELAY_PIN = 42;
// const uint8_t RELAY_PIN = 45;
// const uint8_t RELAY_PIN = 46;

const uint8_t RELAY_ON = HIGH;
const uint8_t RELAY_OFF = LOW;

// ===== Door timing =====
const uint32_t DOOR_OPEN_TIME = 5UL * 60 * 1000; // 5 minutes

// ===== User system =====
const char* USERS_FILE = "/users.json";
const uint8_t MAX_USERS = 100;
