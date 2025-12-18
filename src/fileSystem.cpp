#include "fileSystem.h"

#include <Arduino.h>
#include <LittleFS.h>

void setupFileSystem() {
    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS mount failed");
        return;
    }

    Serial.println("LittleFS mount successfully");

    File root = LittleFS.open("/");
    File file = root.openNextFile();

    Serial.println("Files in LittleFS:");
    while (file) {
        Serial.printf(" /%s (%d bytes)\n", file.name(), file.size());
        file = root.openNextFile();
    }
}
