#ifndef USERS_H
#define USERS_H

#include <Arduino.h>
#include <ArduinoJson.h>

// ===== FILE OPERATIONS =====
bool loadUsers(JsonDocument &doc);
bool saveUsers(JsonDocument &doc);

// ===== USER VALIDATION =====
bool userExists(const String &username);
bool checkPassword(const String &username, const String &password, String &role);

// ===== CRUD OPERATIONS =====

// Add user (2 versions for flexibility)
bool addUser(const String &username, const String &password, const String &role, String &errorMsg);
bool addUser(const String &username, const String &password, const String &role);

// Delete user
bool deleteUser(const String &username);

// Update operations
bool updateUserPassword(const String &username, const String &newPassword);
bool updateUserRole(const String &username, const String &newRole);

// ===== QUERY OPERATIONS =====

// Get users list as JSON string
String getUsersListJson();

// Get single user info
bool getUserInfo(const String &username, String &role, String &password);

// Count operations
int getUserCount();
int getUserCountByRole(const String &role);

// ===== INITIALIZATION =====
void initializeDefaultAdmin();

// ===== IMPORT USERS (REPLACE ALL) =====
bool importUsersReplaceAll(JsonArray importedUsers);

#endif // USERS_H