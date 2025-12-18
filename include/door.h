#ifndef DOOR_H
#define DOOR_H

#include <Arduino.h>

void setupRelay();
void openDoor();
void updateDoor();

extern bool checkDoor;

#endif // DOOR_H
