#include "config.h"
#include "sensor_dht11.h"  

void setupDHT11() {
    Serial.print("Initializing DHT11... ");
    dht.begin();
    delay(1000); 

    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    if (isnan(temp) || isnan(hum)) {
        Serial.println("Failed!");
        dhtData.error = true;
        return;
    }
    dhtData.initialized = true;
    Serial.println("Success!");
    return;
}

void readDHT11() {
    unsigned long currentTime = millis();
    
    if (currentTime - dhtData.lastRead < 10000) {
        return;
    }
    dhtData.lastRead = currentTime;

    if (!dhtData.initialized) {
        return;
    }

    dhtData.temperature = dht.readTemperature();
    dhtData.humidity = dht.readHumidity();
    
    if (isnan(dhtData.temperature) || isnan(dhtData.humidity)) {
        Serial.println("DHT11 reading error!");
        dhtData.error = true;
        return;
    }
    
    dhtData.error = false;
    return;
}