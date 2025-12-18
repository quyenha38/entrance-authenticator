#include "door.h"
#include "glob.h" 

// ===== DOOR STATE =====
unsigned long doorOpenTime = 0;
bool checkDoor = false;

// ===== HARDWARE FUNCTION =====
void setupRelay()
{
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, RELAY_OFF);
}

void openDoor()
{
    digitalWrite(RELAY_PIN, RELAY_ON);
    doorOpenTime = millis();
    checkDoor = true;
}

void updateDoor()
{
    if (checkDoor && (millis() - doorOpenTime >= DOOR_OPEN_TIME))
    {
        digitalWrite(RELAY_PIN, RELAY_OFF);
        checkDoor = false;
    }
}
