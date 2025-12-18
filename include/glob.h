#ifndef GLOB_H
#define GLOB_H

#include <Arduino.h>

// ===== WiFi AP config =====
extern const char* AP_SSID;
extern const char* AP_PASSWORD;
extern const uint8_t AP_CHANNEL;
extern const bool AP_HIDDEN;
extern const uint8_t AP_MAX_CONNECTIONS;

// ===== Webserver =====
extern const uint8_t WEB_SERVER_PORT;

// ===== Relay / Door =====
extern const uint8_t RELAY_PIN;
extern const uint8_t RELAY_ON;
extern const uint8_t RELAY_OFF;

extern const uint32_t DOOR_OPEN_TIME;

// ===== User system =====
extern const char* USERS_FILE;
extern const uint8_t MAX_USERS;

#endif // GLOB_H
