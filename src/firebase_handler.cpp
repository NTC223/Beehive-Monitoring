#include "config.h"
#include "firebase_handler.h"
#include "system_handler.h"
#include "fan_control.h"

void setupFirebase(){
    initializeApp(aClient, app, getAuth(user_auth), processData, "🔐 authTask");
    app.getApp<RealtimeDatabase>(Database);
    Database.url(DATABASE_URL);
}

void uploadHealth(bool health){
    String path = ROOT;
    path += "/health";
    Database.set<bool>(aClient, path, health, processData, "update health");
}

void uploadBMP180DHT11Data() {
    if (!firebaseConnected || bmpData.error || dhtData.error) {
        Serial.println("Firebase not connected or sensor error. Skipping environment upload.");
        return;
    }

    FirebaseJson jsonPayload;
    String timestamp = getISOTimestamp();

    jsonPayload.set("temperature", bmpData.temperature);
    jsonPayload.set("humidity", dhtData.humidity);
    jsonPayload.set("pressure", bmpData.pressure);
    jsonPayload.set("timestamp", timestamp);

    object_t payloadObject(jsonPayload.raw());

    String currentPath = ROOT;
    currentPath += "/environment/current";
    Serial.printf("Setting current environment data at: %s\n", currentPath.c_str());
    Database.set<object_t>(aClient, currentPath, payloadObject, processData, "update current environment");

    char datePath[11];
    strftime(datePath, sizeof(datePath), "%Y-%m-%d", &systemState.timeinfo);

    String historyPath = ROOT;
    historyPath += "/environment/history/";
    historyPath += String(datePath);

    Serial.printf("Pushing new environment record to: %s\n", historyPath.c_str());
    Database.push<object_t>(aClient, historyPath, payloadObject, processData, "push environment history");
}

void uploadActivityCount() {
    if (!firebaseConnected) {
        return;
    }

    int activitySinceLast = irData.activityCount - irData.lastUploadedCount;

    String timestamp = getISOTimestamp();

    FirebaseJson currentJson;
    currentJson.set("total_count", irData.activityCount);
    currentJson.set("timestamp", timestamp);

    String currentPath = ROOT;
    currentPath += "/beeActivity/current";
    Database.set<object_t>(aClient, currentPath, object_t(currentJson.raw()), processData, "update current activity");

    FirebaseJson historyPayload;
    historyPayload.set("total_count", irData.activityCount);
    historyPayload.set("activity_in_period", activitySinceLast);
    historyPayload.set("timestamp", timestamp);

    char datePath[11];
    strftime(datePath, sizeof(datePath), "%Y-%m-%d", &systemState.timeinfo);

    String historyPath = ROOT;
    historyPath += "/beeActivity/history/";
    historyPath += String(datePath);

    Database.push<object_t>(aClient, historyPath, object_t(historyPayload.raw()), processData, "push activity history");

    irData.lastUploadedCount = irData.activityCount;
}

void uploadWeight() {
    if (!firebaseConnected || weightData.currentWeight <= 0) {
        Serial.println("Firebase not connected or invalid weight. Skipping upload.");
        return;
    }

    FirebaseJson jsonPayload;
    String timestamp = getISOTimestamp();

    jsonPayload.set("total_weight", weightData.currentWeight);
    jsonPayload.set("net_weight", weightData.currentWeight - EMPTY_HIVE_WEIGHT);
    jsonPayload.set("timestamp", timestamp);

    object_t payloadObject(jsonPayload.raw());


    String currentPath = ROOT;
    currentPath += "/weight/current";
    Serial.printf("Setting current weight at: %s\n", currentPath.c_str());
    Database.set<object_t>(aClient, currentPath, payloadObject, processData, "update current weight");


    char datePath[11];
    strftime(datePath, sizeof(datePath), "%Y-%m-%d", &systemState.timeinfo);

    String historyPath = ROOT;
    historyPath += "/weight/history/";
    historyPath += String(datePath);

    Serial.printf("Pushing new weight record to: %s\n", historyPath.c_str());
    Database.push<object_t>(aClient, historyPath, payloadObject, processData, "push weight history");
}

void updateSystemStatus() {
    if (!firebaseConnected) return;
    
    FirebaseJson statusJson;
    statusJson.set("last_update", getISOTimestamp());
    statusJson.set("uptime", systemState.uptimeSeconds);
    statusJson.set("wifi_strength", WiFi.RSSI());
    
    // Sensor status
    FirebaseJson sensorStatus;
    
    // Check BMP180
    sensorStatus.set("bmp180", !isnan(bmp.readTemperature()) ? "ok" : "error");

    // Check DHT11
    sensorStatus.set("dht11", !isnan(dht.readHumidity()) ? "ok" : "error");
    
    // Check HX711
    sensorStatus.set("loadcell", loadcell.wait_ready_timeout(100) ? "ok" : "error");

    // Check IR
    sensorStatus.set("irsensor", !irData.error ? "ok" : "error");

    // Check PIR
    sensorStatus.set("hc_sr501", !pirData.error ? "ok" : "error");
    
    statusJson.set("sensors", sensorStatus);
    
    // Update status
    String path = ROOT;
    path += "/system/status";
    Database.set<object_t>(aClient, path, object_t(statusJson.raw()), processData, "📊 statusUpdate");
}

void uploadFanData(){
    if (!firebaseConnected) return;
    FirebaseJson json;
    json.set("fan_mode", String("manual"));
    json.set("fan_state", String("OFF"));
    String path = ROOT;
    path += "/fan";
    Database.set<object_t>(aClient, path, object_t(json.raw()), processData, "initialized fan mode");
    return;
}

void startFanStream() {
    if (fanStreamStarted) return;
    Serial.println("Starting fan stream...");
    String path = ROOT;
    path += "/fan";
    Database.get(aClient, path, processFanData, true /*SSE*/, "fanStreamTask");
    fanStreamStarted = true;
    return;
}

void processData(AsyncResult &aResult){
  if (!aResult.isResult())
    return;

  if (aResult.isEvent())
    Firebase.printf("Event task: %s, msg: %s, code: %d\n", aResult.uid().c_str(), aResult.eventLog().message().c_str(), aResult.eventLog().code());

  if (aResult.isDebug())
    Firebase.printf("Debug task: %s, msg: %s\n", aResult.uid().c_str(), aResult.debug().c_str());

  if (aResult.isError())
    Firebase.printf("Error task: %s, msg: %s, code: %d\n", aResult.uid().c_str(), aResult.error().message().c_str(), aResult.error().code());

  if (aResult.available())
    Firebase.printf("task: %s, payload: %s\n", aResult.uid().c_str(), aResult.c_str());
}

void processFanData(AsyncResult &aResult) {
    if (!aResult.isResult()) {
        return;
    }

    if (aResult.available()) {
        RealtimeDatabaseResult &stream = aResult.to<RealtimeDatabaseResult>();
        
        // Chỉ xử lý nếu đây là một sự kiện stream
        if (stream.isStream()) {
            Serial.println("----------------------------");
            Firebase.printf("Fan Stream Event Received!\n");
            Firebase.printf("path: %s\n", stream.dataPath().c_str());
            Firebase.printf("Data: %s\n", stream.to<const char *>());

            bool isManual = fanData.isManualMode;
            bool manualStateOn = fanData.manualState;

            if (stream.dataPath() == "/") {
                FirebaseJson json;
                json.setJsonData(stream.to<String>());
                FirebaseJsonData data;

                if (json.get(data, "fan_mode")) {
                    isManual = (data.to<String>() == "manual");
                }
                if (json.get(data, "fan_state")) {
                    manualStateOn = (data.to<String>() == "ON");
                }
            } else if (stream.dataPath() == "/fan_state") {
                String state = stream.to<String>();
                manualStateOn = (state == "ON");
            } else if (stream.dataPath() == "/fan_mode") {
                String mode = stream.to<String>();
                isManual = (mode == "manual");
            }

            fanData.isManualMode = isManual;
            fanData.manualState = manualStateOn;

            if (fanData.isManualMode) {
                Serial.println("Mode is MANUAL. Applying state from Firebase.");
                setFanState(fanData.manualState);
            } else {
                Serial.println("Mode is AUTO. Control will be handled by sensors in the main loop.");
            }
        }
    }
}