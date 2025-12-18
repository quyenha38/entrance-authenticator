#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>

#include "glob.h" 
#include "auth.h" 
#include "users.h" 
#include "door.h"
#include "fileSystem.h"
#include "webserver.h"



//====== NETWORK =========

void startWiFiAP() {
    Serial.println("\n[WiFi] Starting Access Point...");

    // Reset WiFi hoàn toàn
    WiFi.disconnect(true);
    delay(200);

    WiFi.mode(WIFI_OFF);
    delay(200);

    // Bật AP mode
    WiFi.mode(WIFI_AP);
    delay(200);

    Serial.println("[WiFi] Mode set to WIFI_AP");

    // Start AP
    bool ok = WiFi.softAP(
        AP_SSID,
        AP_PASSWORD,
        AP_CHANNEL,
        AP_HIDDEN,
        AP_MAX_CONNECTIONS
    );

    if (!ok) {
        Serial.println("❌ [WiFi] softAP() FAILED");
        return;
    }

    Serial.println("✅ [WiFi] softAP() OK");

    // Debug chi tiết
    Serial.print("[WiFi] SSID        : ");
    Serial.println(AP_SSID);

    Serial.print("[WiFi] Password    : ");
    Serial.println(AP_PASSWORD);

    Serial.print("[WiFi] Channel     : ");
    Serial.println(AP_CHANNEL);

    Serial.print("[WiFi] Hidden      : ");
    Serial.println(AP_HIDDEN ? "YES" : "NO");

    Serial.print("[WiFi] Max clients : ");
    Serial.println(AP_MAX_CONNECTIONS);

    IPAddress ip = WiFi.softAPIP();
    Serial.print("[WiFi] AP IP       : ");
    Serial.println(ip);

    if (ip == IPAddress(0,0,0,0)) {
        Serial.println("⚠️ [WiFi] AP IP is 0.0.0.0 → AP not ready");
    }

    Serial.println("[WiFi] Access Point STARTED\n");
}





//======== WEBSERVER =========

void setup() {
    Serial.begin(115200);
    Serial.println("\n\nESP32 Door Control System Start!");

    setupFileSystem();
    initializeDefaultAdmin();

    setupRelay();
    Serial.println("Relay initialized");

startWiFiAP(); 
    setupWebserver();


    
}

void loop() {
    

Serial.println("\nSystem ready!");
    Serial.println("Please connect to WiFi: " + String(AP_SSID));
    Serial.println("Password: " + String(AP_PASSWORD));
    Serial.print("AP IP address: ");
    Serial.println(WiFi.softAPIP());
    Serial.println("Open browser and go to http://" + WiFi.softAPIP().toString());
    updateDoor();  // Kiểm tra và tắt relay khi hết thời gian
    delay(4000);
}