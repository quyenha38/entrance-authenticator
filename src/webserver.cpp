#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>

#include "glob.h" 
#include "webserver.h"
#include "auth.h"
#include "users.h"
#include "door.h"

AsyncWebServer server(WEB_SERVER_PORT);

void setupWebserver() {

    // ===== STATIC FILES =====
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/login.html", "text/html");
    });

    server.on("/control", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/handler.html", "text/html");
    });

    server.on("/admin", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/admin.html", "text/html");
    });

    server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/style.css", "text/css");
    });

    server.on("/logo.png", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/logo.png", "image/png");
    });

    // ===== AUTH API =====
    server.on("/login", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t, size_t){

        String body;
        for(size_t i = 0; i < len; i++) body += (char)data[i];

        JsonDocument doc;
        if(deserializeJson(doc, body)) {
            request->send(400, "application/json",
                "{\"success\":false,\"error\":\"Invalid JSON\"}");
            return;
        }

        String username = doc["username"];
        String password = doc["password"];

        if(username.isEmpty() || password.isEmpty()) {
            request->send(400, "application/json",
                "{\"success\":false,\"error\":\"Empty username or password\"}");
            return;
        }

        if(!userExists(username)) {
            request->send(200, "application/json",
                "{\"success\":false,\"error\":\"User not found\"}");
            return;
        }

        String role;
        if(!checkPassword(username, password, role)) {
            request->send(200, "application/json",
                "{\"success\":false,\"error\":\"Incorrect password\"}");
            return;
        }

        currentSession.token = generateToken();
        currentSession.username = username;
        currentSession.role = role;
        currentSession.expiration = millis() + 3600000;

        String response =
            "{\"success\":true,\"token\":\"" + currentSession.token +
            "\",\"role\":\"" + role + "\"}";

        request->send(200, "application/json", response);
    });

    // ===== DOOR API =====
    server.on("/door/status", HTTP_GET, [](AsyncWebServerRequest *request){
        if(!request->hasHeader("Authorization")){
            request->send(401, "application/json", "{\"error\":\"No token\"}");
            return;
        }

        String token = request->header("Authorization");
        if(token == currentSession.token && millis() < currentSession.expiration){
            request->send(200, "application/json",
                String("{\"success\":true,\"isOpen\":") + (checkDoor ? "true}" : "false}"));
        } else {
            request->send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        }
    });

    server.on("/open", HTTP_POST, [](AsyncWebServerRequest *request){
        if(!request->hasHeader("Authorization")){
            request->send(401, "application/json", "{\"error\":\"No token\"}");
            return;
        }

        if(request->header("Authorization") == currentSession.token &&
           millis() < currentSession.expiration){
            openDoor();
            request->send(200, "application/json", "{\"success\":true}");
        } else {
            request->send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        }
    });

    server.on("/close", HTTP_POST, [](AsyncWebServerRequest *request){
        if(!request->hasHeader("Authorization")){
            request->send(401, "application/json", "{\"error\":\"No token\"}");
            return;
        }

        if(request->header("Authorization") == currentSession.token &&
           millis() < currentSession.expiration){
            digitalWrite(RELAY_PIN, RELAY_OFF);
            checkDoor = false;
            request->send(200, "application/json", "{\"success\":true}");
        } else {
            request->send(401, "application/json", "{\"error\":\"Unauthorized\"}");
        }
    });

    // ===== USER MANAGEMENT API (ADMIN ONLY) =====
    
    // GET /api/users - List all users
    server.on("/api/users", HTTP_GET, [](AsyncWebServerRequest *request){
        if(!request->hasHeader("Authorization") || 
           !isAdmin(request->header("Authorization"))){
            request->send(403, "application/json", "{\"error\":\"Admin only\"}");
            return;
        }
        request->send(200, "application/json", getUsersListJson());
    });

    // POST /api/users - Add new user
    server.on("/api/users", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t, size_t){
        
        if(!request->hasHeader("Authorization") || 
           !isAdmin(request->header("Authorization"))){
            request->send(403, "application/json", "{\"error\":\"Admin only\"}");
            return;
        }

        String body;
        for(size_t i = 0; i < len; i++) body += (char)data[i];

        JsonDocument doc;
        if(deserializeJson(doc, body)) {
            request->send(400, "application/json",
                "{\"success\":false,\"error\":\"Invalid JSON\"}");
            return;
        }

        String username = doc["username"];
        String password = doc["password"];
        String role = doc["role"];

        if(username.isEmpty() || password.isEmpty()) {
            request->send(400, "application/json",
                "{\"success\":false,\"error\":\"Username and password required\"}");
            return;
        }

        if(userExists(username)) {
            request->send(200, "application/json",
                "{\"success\":false,\"error\":\"User already exists\"}");
            return;
        }

        if(role != "admin" && role != "user") {
            role = "user"; // Default to user if invalid
        }

        if(addUser(username, password, role)) {
            request->send(200, "application/json",
                "{\"success\":true,\"message\":\"User added successfully\"}");
        } else {
            request->send(500, "application/json",
                "{\"success\":false,\"error\":\"Failed to add user\"}");
        }
    });

    // DELETE /api/users?username=xxx - Delete user
    server.on("/api/users/delete", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t, size_t){
        
        if(!request->hasHeader("Authorization") || 
           !isAdmin(request->header("Authorization"))){
            request->send(403, "application/json", "{\"error\":\"Admin only\"}");
            return;
        }

        String body;
        for(size_t i = 0; i < len; i++) body += (char)data[i];

        JsonDocument doc;
        if(deserializeJson(doc, body)) {
            request->send(400, "application/json",
                "{\"success\":false,\"error\":\"Invalid JSON\"}");
            return;
        }

        String username = doc["username"];

        if(username.isEmpty()) {
            request->send(400, "application/json",
                "{\"success\":false,\"error\":\"Username required\"}");
            return;
        }

        if(username == "admin") {
            request->send(403, "application/json",
                "{\"success\":false,\"error\":\"Cannot delete admin user\"}");
            return;
        }

        if(!userExists(username)) {
            request->send(404, "application/json",
                "{\"success\":false,\"error\":\"User not found\"}");
            return;
        }

        if(deleteUser(username)) {
            request->send(200, "application/json",
                "{\"success\":true,\"message\":\"User deleted successfully\"}");
        } else {
            request->send(500, "application/json",
                "{\"success\":false,\"error\":\"Failed to delete user\"}");
        }
    });

    // PUT /api/users/update - Update user password
    server.on("/api/users/update", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t, size_t){
        
        if(!request->hasHeader("Authorization") || 
           !isAdmin(request->header("Authorization"))){
            request->send(403, "application/json", "{\"error\":\"Admin only\"}");
            return;
        }

        String body;
        for(size_t i = 0; i < len; i++) body += (char)data[i];

        JsonDocument doc;
        if(deserializeJson(doc, body)) {
            request->send(400, "application/json",
                "{\"success\":false,\"error\":\"Invalid JSON\"}");
            return;
        }

        String username = doc["username"];
        String newPassword = doc["password"];

        if(username.isEmpty() || newPassword.isEmpty()) {
            request->send(400, "application/json",
                "{\"success\":false,\"error\":\"Username and password required\"}");
            return;
        }

        if(!userExists(username)) {
            request->send(404, "application/json",
                "{\"success\":false,\"error\":\"User not found\"}");
            return;
        }

        if(updateUserPassword(username, newPassword)) {
            request->send(200, "application/json",
                "{\"success\":true,\"message\":\"Password updated successfully\"}");
        } else {
            request->send(500, "application/json",
                "{\"success\":false,\"error\":\"Failed to update password\"}");
        }
    });

    server.begin();
    Serial.println("Web server started");
}