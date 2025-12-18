#include "auth.h"
#include "users.h"

Session currentSession;

// ===== TOKEN =====
String generateToken()
{
    String token = "";
    for (int i = 0; i < 16; i++)
    {
        token += String(random(0, 16), HEX);
    }
    return token;
}

// ===== ROLE CHECK =====
bool isAdmin(const String &token)
{
    if (currentSession.token != token)
        return false;

    if (millis() > currentSession.expiration)
        return false;

    return currentSession.role == "admin";
}
