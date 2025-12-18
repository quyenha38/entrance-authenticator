#ifndef AUTH_H
#define AUTH_H

#include <Arduino.h>

struct Session {
    String token;
    String username;
    String role;
    unsigned long expiration;
};

extern Session currentSession;

// ===== AUTH / SESSION =====
String generateToken();
bool isAdmin(const String &token);

// ===== AUTH sử dụng USERS (chỉ khai báo dùng) =====
bool userExists(const String &username);
bool checkPassword(const String &username,
                   const String &password,
                   String &role);

#endif // AUTH_H