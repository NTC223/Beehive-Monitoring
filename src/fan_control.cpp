#include "config.h"
#include "fan_control.h" 

void setupFan() {
    Serial.println("Initializing fan...");
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, FAN_OFF);
    fanData.initialized = true;
    fanData.fanOn = false;
    Serial.println("Success!");
}

void setFanState(bool on) {
    if (on != fanData.fanOn) {
        digitalWrite(RELAY_PIN, on ? FAN_ON : FAN_OFF);
        fanData.fanOn = on;
        Serial.printf("Fan turned %s\n", on ? "ON" : "OFF");

        if (firebaseConnected && !fanData.isManualMode) {
            Database.set(aClient, "/fan/fan_state", on ? "ON" : "OFF");
        }
    }
}

void handleAutoFanControl() {
    if (bmpData.error || dhtData.error) {
        return;
    }

    float temp = bmpData.temperature;
    float hum = dhtData.humidity;

    if (temp > TEMP_THRESHOLD_HIGH || hum > HUMIDITY_THRESHOLD_HIGH) {
        setFanState(true);
    } else if (temp < TEMP_THRESHOLD_LOW && hum < HUMIDITY_THRESHOLD_LOW) {
        setFanState(false);
    }
    return;
}